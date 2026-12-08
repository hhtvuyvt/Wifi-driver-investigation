---
tags:
  - kernel
  - stack
  - kpcr
  - kthread
  - irql
  - x64
  - ntoskrnl
aliases:
  - KeQueryCurrentStackInformationEx
  - Clasificador de pilas del kernel
  - Kernel Stack Information
status: complete
confidence: high
---
# KeQueryCurrentStackInformationEx

Rutina interna del núcleo de Windows x64 (`ntoskrnl.exe!0x14028A1E0`) que
identifica a cuál de los **11 tipos de pila del kernel (`0` a `10`)** pertenece
una dirección `TargetRsp` dada, inspeccionando el estado de BugCheck, el nivel
de interrupción actual (`CR8` / IRQL), las estructuras del procesador (`_KPCR` /
`_KPRCB` / `KTSS64`) y los límites del hilo actual (`_KTHREAD`).

> **Estructura del análisis:**
> - Este documento cubre `KeQueryCurrentStackInformationEx` (`0x14028A1E0`) y su tabla de clasificación de pilas del núcleo.
> - Es invocada directamente por `[[KeCheckStackAndTargetAddress]]` durante la validación de integridad de pila en `[[__C_specific_handler]]` y `RtlRestoreContext`.

---

## 1. Firma y Convención

```c
bool __cdecl KeQueryCurrentStackInformationEx(
    ULONG64  TargetRsp,     // rcx
    int     *StackType,     // rdx → out (código 0..10)
    ULONG64 *StackBase,     // r8  → out (límite inferior / dirección baja)
    ULONG64 *StackLimit     // r9  → out (límite superior / dirección alta)
);
```

Convención estándar de Microsoft x64 (`__fastcall` en el ABI de 64 bits). Retorna `true` (`AL = 1`) si `TargetRsp` cae dentro de una pila válida del procesador o del hilo actual; retorna `false` (`AL = 0`) si está fuera de rango.

| Parámetro | Registro | Dirección | Rol |
| :--- | :--- | :--- | :--- |
| `TargetRsp` | `RCX` | Entrada | Puntero de pila (`RSP`) a verificar y clasificar |
| `StackType` | `RDX` | Salida | Código numérico (`0` a `10`) que identifica el tipo de pila |
| `StackBase` | `R8` | Salida | Dirección base (límite inferior en memoria) de la pila detectada |
| `StackLimit` | `R9` | Salida | Dirección límite (límite superior en memoria) de la pila detectada |

---

## 2. Mapa de Control de Flujo

```mermaid
flowchart TD
    Start(["<b>KeQueryCurrentStackInformationEx</b><br/>TargetRsp, &StackType, &StackBase, &StackLimit"])
    Start --> BugCheck{"KiRecoveryInProgress == 0 &&<br/>(KiBugCheckActive & 3) != 0?"}
    BugCheck -->|"SÍ (BSOD activo)"| Ret0(["StackType = 0 (Crashdump)<br/>[0xFFFF800000000000 .. -1]<br/>return true"])

    BugCheck -->|"NO"| IrqlCheck1{"CurrentIrql (CR8) < 2?"}
    IrqlCheck1 -->|"SÍ (PASSIVE / APC)"| IntEnabled{"KeAreInterruptsEnabled()?"}
    IntEnabled -->|"SÍ"| ThreadCheck
    IntEnabled -->|"NO (CLI activo)"| ExcStackOnly

    IrqlCheck1 -->|"NO (CR8 >= 2: DISPATCH / DIRQL)"| IsrCheck{"TargetRsp en<br/>[Prcb_IsrStack - Size, Prcb_IsrStack)?"}
    IsrCheck -->|"SÍ"| Ret6(["StackType = 6 (IsrStack)<br/>return true"])
    IsrCheck -->|"NO"| ExcStackOnly{"TargetRsp en<br/>Prcb_ExceptionStack (+0x50)?"}
    ExcStackOnly -->|"SÍ"| Ret10(["StackType = 10 (ExceptionStack)<br/>return true"])
    ExcStackOnly -->|"NO"| ThreadCheck

    ThreadCheck["CurrentThread = KPRCB.CurrentThread"] --> IdleCheck{"CurrentThread->InitialStack<br/>!= KPRCB.RspBase?"}
    IdleCheck -->|"SÍ"| Ret5(["StackType = 5 (Special/Idle Context)<br/>return true"])

    IdleCheck -->|"NO"| IrqlCheck2{"CurrentIrql (CR8) > 1?"}
    IrqlCheck2 -->|"SÍ"| DpcCheck{"TargetRsp en<br/>Prcb_DpcStack (+0x50)?"}
    DpcCheck -->|"SÍ"| Ret1(["StackType = 1 (DpcStack)<br/><i>Rutinas DPC (ej. NDIS)</i><br/>return true"])
    DpcCheck -->|"NO"| DbgCheck{"KPCR.CurrentPrcb ==<br/>KiDebuggerOwner?"}
    DbgCheck -->|"SÍ"| Ret7(["StackType = 7 (DebuggerStack)<br/>return true"])
    DbgCheck -->|"NO"| IstGate

    IrqlCheck2 -->|"NO"| IstGate{"!InterruptsEnabled ||<br/>CurrentIrql > 14 (0xE)?"}
    IstGate -->|"SÍ"| Ist3Check{"TargetRsp en TssBase->Ist[3]<br/><i>(con soporte KiKvaShadow)</i>?"}
    Ist3Check -->|"SÍ"| Ret8(["StackType = 8 (Ist[3] DoubleFault/MCE)<br/>return true"])
    Ist3Check -->|"NO"| Ist2Check{"KiRspInIstStack(2, TargetRsp)?"}
    Ist2Check -->|"SÍ"| Ret9(["StackType = 9 (Ist[2] NMI)<br/>return true"])
    Ist2Check -->|"NO"| KThreadBounds

    IstGate -->|"NO"| KThreadBounds["Evaluar Flags de CurrentThread:<br/>TransientFlags & 1 == 0?<br/>CallbackNestingLevel != 0?"]
    KThreadBounds --> Type234["StackType = 2 (Normal)<br/>o 3 (Expanded) / 4 (Win32k)"]
    Type234 --> RangeCheck["StackBase = CurrentThread->StackLimit<br/>StackLimit = CurrentThread->StackBase<br/>return (StackBase <= TargetRsp < StackLimit)"]

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style Ret1 fill:#fff9c4,stroke:#f9a825,stroke-width:2px,color:#000
    style Ret0 fill:#ffcdd2,stroke:#c62828,stroke-width:2px,color:#000
    style Ret6 fill:#f3e5f5,stroke:#6a1b9a,color:#000
    style Ret8 fill:#f3e5f5,stroke:#6a1b9a,color:#000
    style Ret9 fill:#f3e5f5,stroke:#6a1b9a,color:#000
    style Ret10 fill:#f3e5f5,stroke:#6a1b9a,color:#000
    style RangeCheck fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
```

---

## 3. Tabla de Clasificación de Pilas del Kernel (`*StackType`)

> **[HECHO]** La función asigna exactamente 11 valores distintos (`0` a `10`) según el contexto de ejecución del procesador y del hilo:

| Código | Nombre Técnico | Origen en Hardware / Kernel | Cuándo se utiliza |
| :--- | :--- | :--- | :--- |
| **`0`** | `CrashdumpStack` | Rango completo kernel (`0xFFFF8000...` – `-1`) | Durante un *BugCheck* (BSOD) activo (`KiBugCheckActive & 3 != 0`) |
| **`1`** | `DpcStack` | `_KPRCB` (`+0x3A20`, tamaño `KeKernelStackSize`) | Ejecución de *Deferred Procedure Calls* (`IRQL >= DISPATCH_LEVEL`), como rutinas de red NDIS |
| **`2`** | `NormalKernelStack` | `_KTHREAD->StackLimit` .. `StackBase` | Pila estándar de un hilo en modo kernel (`SameThreadTransientFlags & 1 != 0`) |
| **`3`** | `ExpandedKernelStack` | `_KTHREAD->StackLimit` .. `StackBase` | Pila de kernel expandida dinámicamente (`CallbackNestingLevel == 0`) |
| **`4`** | `Win32kStack` | `_KTHREAD->StackLimit` .. `StackBase` | Hilo con llamadas gráficas/GUI o *User-Mode Callbacks* activos (`CallbackNestingLevel != 0`) |
| **`5`** | `SpecialContextStack` | Rango completo kernel (`0xFFFF8000...` – `-1`) | Cuando `CurrentThread->InitialStack != KPRCB.RspBase` (transiciones de pila del procesador) |
| **`6`** | `IsrStack` | `_KPRCB` (`+0x9158`, tamaño `KeIsrStackSize`) | Rutinas de servicio de interrupción de hardware (`DIRQL`, `CR8 >= 2`) |
| **`7`** | `DebuggerStack` | Rango completo kernel (`0xFFFF8000...` – `-1`) | Cuando el depurador del kernel (WinDbg) posee el procesador (`CurrentPrcb == KiDebuggerOwner`) |
| **`8`** | `IstStack_3` | `KPCR.TssBase->Ist[3]` (`KTSS64`) | Interrupciones críticas de hardware en IST 3 (*Double Fault* / *Machine Check*), con ajuste para KPTI (`KiKvaShadow`) |
| **`9`** | `IstStack_2` | `KPCR.TssBase->Ist[2]` (`KiRspInIstStack(2)`) | Interrupción no enmascarable (*NMI*, `IRQL > 14`) |
| **`10`** | `ExceptionStack` | `_KPRCB` (`+0x88E8`, tamaño `KeExceptionStackSize`) | Manejo de excepciones de hardware en anillo 0 |

---

## 4. Acceso a Estructuras del Procesador (`GS` -> `_KPCR` / `_KPRCB`)

> **[HECHO]** En modo kernel x64, el registro de segmento `GS` (`0xff00000000` en Ghidra) apunta al bloque `_KPCR` del procesador lógico actual, seguido inmediatamente en `+0x180` por `_KPRCB`:

| Desplazamiento desde `GS` | Estructura / Campo | Uso en `KeQueryCurrentStackInformationEx` |
| :--- | :--- | :--- |
| `GS:[0x08]` | `KPCR.TssBase` (`KTSS64 *`) | Acceso a la tabla de pilas de interrupción de hardware (`TssBase->Ist[3]`) |
| `GS:[0x20]` | `KPCR.CurrentPrcb` (`_KPRCB *`) | Comparado contra `KiDebuggerOwner` para detectar sesión de depuración (`StackType = 7`) |
| `GS:[0x188]` | `KPRCB.CurrentThread` (`_KTHREAD *`) | Puntero al hilo actual (`+0x08` dentro de `_KPRCB` en `0xff00000180`) |
| `GS:[0x1A8]` | `KPRCB.RspBase` / `IdleThread` | Comparado contra `CurrentThread->InitialStack` (`StackType = 5`) |
| `GS:[0x3A20]` | `Prcb_DpcStack` (privado) | Puntero base de la pila DPC (`+0x50` de margen superior) |
| `GS:[0x88E8]` | `Prcb_ExceptionStack` (privado) | Puntero base de la pila de excepciones (`+0x50` de margen superior) |
| `GS:[0x9158]` | `Prcb_IsrStack` (privado) | Puntero base de la pila de interrupciones ISR |

---

## 5. Pseudocódigo Consolidado

```c
bool __cdecl KeQueryCurrentStackInformationEx(
    ULONG64  TargetRsp,
    int     *StackType,
    ULONG64 *StackBase,
    ULONG64 *StackLimit)
{
    BYTE CurrentIrql = (BYTE)__readcr8(); // Registro CR8

    // 1. BugCheck activo: permitir todo el rango kernel para crashdump
    if ((KiRecoveryInProgress == 0) && ((KiBugCheckActive & 3) != 0)) {
        *StackType  = 0;
        *StackLimit = 0xFFFFFFFFFFFFFFFFULL;
        *StackBase  = 0xFFFF800000000000ULL;
        return true;
    }

    // 2. Pilas ISR y Exception cuando IRQL >= DISPATCH_LEVEL (2) o CLI activo
    if (CurrentIrql < 2) {
        if (KeAreInterruptsEnabled())
            goto CheckThreadAndDpcStacks;
    }
    else {
        ULONG64 IsrBase = Prcb_IsrStack - KeIsrStackSize;
        if (IsrBase <= TargetRsp && TargetRsp < Prcb_IsrStack) {
            *StackType  = 6;
            *StackLimit = Prcb_IsrStack;
            *StackBase  = IsrBase;
            return true;
        }
    }

    ULONG64 ExcLimit = Prcb_ExceptionStack + 0x50;
    ULONG64 ExcBase  = ExcLimit - KeExceptionStackSize;
    if (ExcBase <= TargetRsp && TargetRsp < ExcLimit) {
        *StackType  = 10;
        *StackLimit = ExcLimit;
        *StackBase  = ExcBase;
        return true;
    }

CheckThreadAndDpcStacks:
    _KTHREAD *CurrentThread = KPCR_Prcb.CurrentThread;

    // 3. Contexto de pila especial del procesador
    if (CurrentThread->InitialStack != (void *)KPCR_Prcb.RspBase) {
        *StackType  = 5;
        *StackLimit = 0xFFFFFFFFFFFFFFFFULL;
        *StackBase  = 0xFFFF800000000000ULL;
````

Usa el código con precaución.
```c
return true;  
}

// 4. Pila DPC (IRQL >= DISPATCH_LEVEL) y pila del depurador  
if (CurrentIrql > 1) {  
ULONG64 DpcLimit = Prcb_DpcStack + 0x50;  
ULONG64 DpcBase = DpcLimit - KeKernelStackSize;  
if (DpcBase <= TargetRsp && TargetRsp < DpcLimit) {  
*StackType = 1;  
*StackLimit = DpcLimit;  
*StackBase = DpcBase;  
return true;  
}  
if (KPCR.CurrentPrcb == KiDebuggerOwner) {  
*StackType = 7;  
*StackLimit = 0xFFFFFFFFFFFFFFFFULL;  
*StackBase = 0xFFFF800000000000ULL;  
return true;  
}  
}

// 5. Pilas IST (Interrupt Stack Table) en KTSS64 cuando CLI activo o IRQL > 14  
if (!KeAreInterruptsEnabled() || CurrentIrql > 0x0E) {  
ULONG64 Ist3Top = KPCR.TssBase->Ist[3];  
ULONG64 Ist3Size = (KiKvaShadow != 0) ? 0x1D0 : KeIstStackSize;

if ((TargetRsp <= Ist3Top && (Ist3Top - Ist3Size) <= TargetRsp) ||  
(KiKvaShadow != 0 &&  
TargetRsp <= *(ULONG64 _)(Ist3Top + 8) &&  
(_(ULONG64 *)(Ist3Top + 8) - (KeIstStackSize - 0x20)) <= TargetRsp))  
{  
*StackType = 8;  
*StackLimit = 0xFFFFFFFFFFFFFFFFULL;  
*StackBase = 0xFFFF800000000000ULL;  
return true;  
}

if (KiRspInIstStack(2, TargetRsp)) {  
*StackType = 9;  
*StackLimit = 0xFFFFFFFFFFFFFFFFULL;  
*StackBase = 0xFFFF800000000000ULL;  
return true;  
}  
}

// 6. Pilas normales del hilo actual (_KTHREAD)  
if ((CurrentThread->SameThreadTransientFlags & 1) == 0) {  
*StackType = (CurrentThread->CallbackNestingLevel != 0) ? 4 : 3;  
} else {  
*StackType = 2;  
}

ULONG64 ThreadLow = (ULONG64)CurrentThread->StackLimit; // dirección baja  
ULONG64 ThreadHigh = (ULONG64)CurrentThread->StackBase; // dirección alta

*StackBase = ThreadLow;  
*StackLimit = ThreadHigh;

return (ThreadLow <= TargetRsp) && (TargetRsp < ThreadHigh);  
}  
```

---

6. Hallazgos

|#|Hallazgo|Tipo|Detalle|
|---|---|---|---|
|1|Lectura directa de `CR8` (`in_CR8`)|**Hardware x64**|En arquitectura x64, Windows mapea el **IRQL** directamente en el registro de control `CR8` del procesador para evitar accesos a memoria|
|2|Soporte explícito para `KiKvaShadow` (KPTI)|**Mitigación Meltdown**|Cuando _Kernel Page-Table Isolation_ está activo, ajusta el tamaño de `Ist[3]` a `0x1D0` (trampolín de entrada/salida de interrupción) y valida la pila secundaria en `Ist3Top + 8`|
|3|Convención inversa de `StackBase` / `StackLimit`|**Detalle de arquitectura**|En `_KTHREAD`, `StackBase` es la dirección **alta** y `StackLimit` la **baja** (la pila crece hacia abajo), pero `KeQueryCurrentStackInformationEx` invierte ambos al escribir en los parámetros de salida `*StackBase` (baja) y `*StackLimit` (alta)|
|4|PDB público truncado en `_KPRCB` (`0x700` bytes)|**Símbolos Windows**|Los símbolos públicos de Microsoft solo documentan los primeros `0x700` bytes de `_KPRCB` (`CurrentThread` en `+0x08`); los punteros `Prcb_DpcStack`, `Prcb_ExceptionStack` y `Prcb_IsrStack` quedan más allá de `0x880`|

---

7. Contexto de Ejecución

|Propiedad|Valor|
|---|---|
|Módulo origen|`ntoskrnl.exe` (`0x14028A1E0`)|
|IRQL|Cualquier IRQL (`0` = `PASSIVE_LEVEL` hasta `15` = `HIGH_LEVEL`)|
|Registros de sistema|Lee `CR8` (IRQL) y segmento `GS` (`_KPCR` / `_KPRCB`)|
|Seguridad|Libre de efectos secundarios; solo lectura de estructuras del núcleo|

---

8. Funciones Vinculadas

Llamada por (Caller directo)

|Función|Dirección|Relación|Documentada en|
|---|---|---|---|
|[[KeCheckStackAndTargetAddress]]|`0x14042A3A3`|Consulta los límites `[StackBase, StackLimit)` para validar `ContextRecord->Rsp`|[[KeCheckStackAndTargetAddress]]|

Llama a (Callees directos en `ntoskrnl.exe`)

|Función|Dirección|Relación|Documentada en|
|---|---|---|---|
|`KeAreInterruptsEnabled`|Export kernel|Comprueba la bandera `IF` del registro `RFLAGS`|(externa, kernel)|
|`KiRspInIstStack`|Interna kernel|Verifica si `TargetRsp` pertenece a la entrada `IST[2]` (NMI) de `KTSS64`|(interna, kernel)|

---

_Última actualización: análisis completo basado en desensamblado binario x64 (`ntoskrnl.exe` con símbolos PDB y estructuras `_KPCR`/`_KPRCB` aplicadas en Ghidra 12.1.4). Todas las afirmaciones marcadas `[HECHO]` están verificadas contra el código máquina._
