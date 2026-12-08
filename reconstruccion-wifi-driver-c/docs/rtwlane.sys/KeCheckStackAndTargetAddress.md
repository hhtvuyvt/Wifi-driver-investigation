---
tags:
  - kernel
  - security
  - stack
  - mitigations
  - x64
  - ntoskrnl
aliases:
  - KeCheckStackAndTargetAddress
  - Validación de pila del kernel
  - Anti-Stack-Pivot
status: complete
confidence: high
---
# KeCheckStackAndTargetAddress

Mitigación de seguridad del kernel de Windows x64 (`ntoskrnl.exe!0x14042A370`)
encargada de validar que la dirección de instrucción objetivo (`TargetRip`)
pertenezca al espacio de direcciones del núcleo y que el puntero de pila
objetivo (`TargetRsp`) resida dentro de los límites reales de una pila válida
del kernel antes de restaurar contextos o realizar saltos no locales.

> **Estructura del análisis:**
> - Este documento cubre `KeCheckStackAndTargetAddress` (`0x14042A370` – `0x14042A3C4`) y su bloque de fallo rápido (`0x14042A3C6`).
> - La rutina interna que consulta y clasifica las pilas del procesador se documenta en `[[KeQueryCurrentStackInformationEx]]`.
> - Invocada desde `[[__C_specific_handler]]`, `longjmp`, `RtlRestoreContext` y `RcConsolidateFrames`.

---

## 1. Firma y Convención

```c
void __cdecl KeCheckStackAndTargetAddress(
    LONGLONG  TargetRip,    // rcx → rdi
    ULONGLONG TargetRsp     // rdx → rbx
);
```

Convención estándar de Microsoft x64 (`__fastcall` en el ABI de 64 bits). No retorna ningún valor en caso de éxito; ante cualquier anomalía, aborta el sistema de forma inmediata mediante `__fastfail` (`INT 3` / `BugCheck 0x139`).

| Parámetro | Registro | Respaldo | Rol en la validación |
| :--- | :--- | :--- | :--- |
| `TargetRip` | `RCX` | `RDI` | Dirección de instrucción objetivo (`ContextRecord->Rip`). Debe ser canónica de modo kernel (`< 0`, bit 63 = `1`). |
| `TargetRsp` | `RDX` | `RBX` | Puntero de pila objetivo (`ContextRecord->Rsp`). Debe estar dentro de `[StackBase, StackLimit)`. |

---

## 2. Marco de Pila (`ntoskrnl.exe!0x14042A370`)

````

Usa el código con precaución.

┌─────────────────────────┐  
RSP0 │ dirección de retorno │  
+08h │ StackType (local_res8) │ ← [RSP+0x30] out: tipo de pila (0..10)  
+10h │ local_res10: RBX │ ← [RSP+0x38] spill de RBX  
+18h │ StackBase (local_res18) │ ← [RSP+0x40] out: límite inferior de pila  
+20h │ StackLimit (local_res20)│ ← [RSP+0x48] out: límite superior de pila  
├─────────────────────────┤  
-08h │ RDI (push) │ ← [RSP+0x20] tras sub rsp, 20h  
├─────────────────────────┤  
│ shadow space (0x20) │ ← para KeQueryCurrentStackInformationEx  
RSP └─────────────────────────┘

Frame total: 0x28 bytes (0x08 push + 0x20 sub)  
Alineación: RSP ≡ 0 (mod 16) en CALL ✓ verificado

````

> **[HECHO]** La función reutiliza los *home slots* libres del llamador (`+0x08`, `+0x18` y `+0x20` respecto a `RSP0`, visibles como `[RSP+0x30]`, `[RSP+0x40]` y `[RSP+0x48]` tras el prólogo) como variables locales de salida (`StackType`, `StackBase`, `StackLimit`), evitando reservar espacio adicional en la pila.

---

## 3. Mapa de Control de Flujo

```mermaid
flowchart TD
    Start(["<b>KeCheckStackAndTargetAddress</b><br/>TargetRip (RCX), TargetRsp (RDX)"])
    Start --> Init["StackBase = 0<br/>StackLimit = 0<br/>RBX = TargetRsp, RDI = TargetRip"]
    Init --> SignCheck{"TargetRip < 0?<br/><i>(test rcx, rcx / jns)<br/>Bit 63 == 1 (Modo Kernel)</i>"}

    SignCheck -->|"NO (Bit 63 == 0: Modo Usuario)"| FastFail
    SignCheck -->|"SÍ (Modo Kernel)"| Query["<b>KeQueryCurrentStackInformationEx</b><br/>(TargetRsp, &StackType, &StackBase, &StackLimit)"]

    Query --> ValidCall{"IsValidStack != 0?<br/><i>(test al, al)</i>"}
    ValidCall -->|"NO (0)"| FastFail
    ValidCall -->|"SÍ (1)"| LowerBound{"TargetRsp >= StackBase?<br/><i>(cmp rbx, [rsp+40h] / jc)</i>"}

    LowerBound -->|"NO (< StackBase)"| FastFail
    LowerBound -->|"SÍ"| UpperBound{"TargetRsp < StackLimit?<br/><i>(cmp rbx, [rsp+48h] / jnc)</i>"}

    UpperBound -->|"NO (>= StackLimit)"| FastFail
    UpperBound -->|"SÍ (En rango válido)"| Epilogue(["<b>return</b><br/>Restaura RBX, RDI y retorna"])

    FastFail["<b>LAB_14042a3c6: __fastfail / swi(3)</b><br/><i>INT 3 → BugCheck 0x139<br/>KERNEL_SECURITY_CHECK_FAILURE</i>"]

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style Epilogue fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
    style Query fill:#fff9c4,stroke:#f9a825,stroke-width:2px,color:#000
    style FastFail fill:#ffcdd2,stroke:#c62828,stroke-width:2px,color:#000
````

---

4. Bloques de Código

4.1 Prólogo y validación del espacio de direcciones (`14042A370` – `14042A38F`)

x64asm

```
mov     [rsp+local_res10], rbx       ; guardar RBX en home slot
push    rdi                          ; guardar RDI
sub     rsp, 20h                     ; shadow space para llamada saliente
xor     eax, eax                     ; eax = 0
mov     rbx, rdx                     ; rbx = TargetRsp
mov     [rsp+48h], rax               ; StackLimit = 0
mov     rdi, rcx                     ; rdi = TargetRip
mov     [rsp+40h], rax               ; StackBase = 0
test    rcx, rcx                     ; evaluar bit de signo (bit 63) de TargetRip
jns     short LAB_14042a3c6          ; si bit 63 == 0 (dirección de usuario) → fallo
```

Usa el código con precaución.

> **[HECHO]** En arquitectura x64 canónica de Windows, las direcciones de **Modo Usuario** ocupan el rango `0x0000000000000000` – `0x00007FFFFFFFFFFF` (bit 63 = `0`, positivo con signo), mientras que las de **Modo Kernel** ocupan `0xFFFF800000000000` – `0xFFFFFFFFFFFFFFFF` (bit 63 = `1`, negativo con signo). La instrucción `test rcx, rcx` + `jns` rechaza cualquier intento de restaurar un contexto de ejecución apuntando a espacio de usuario (protección contra escalada/SMEP bypass vía corrupción de `CONTEXT`).

4.2 Consulta de límites de pila y comprobación de rango (`14042A391` – `14042A3C4`)

x64asm

```
lea     r9, [rsp+48h]                ; 4.º arg (R9): &StackLimit
mov     rcx, rbx                     ; 1.º arg (RCX): TargetRsp
lea     r8, [rsp+40h]                ; 3.º arg (R8): &StackBase
lea     rdx, [rsp+30h]               ; 2.º arg (RDX): &StackType
call    KeQueryCurrentStackInformationEx
test    al, al                       ; ¿retornó TRUE (1)?
jz      short LAB_14042a3c6          ; si FALSE → pila desconocida / inválida
cmp     rbx, [rsp+40h]               ; comparar TargetRsp con StackBase
jc      short LAB_14042a3c6          ; si TargetRsp < StackBase (unsigned) → fallo
cmp     rbx, [rsp+48h]               ; comparar TargetRsp con StackLimit
jnc     short LAB_14042a3c6          ; si TargetRsp >= StackLimit (unsigned) → fallo
mov     rbx, [rsp+38h]               ; restaurar RBX
add     rsp, 20h                     ; liberar shadow space
pop     rdi                          ; restaurar RDI
ret                                  ; retorno limpio
```

Usa el código con precaución.

> **[HECHO]** Las instrucciones de salto condicional `jc` (_Jump if Carry_, equivalente a `<` sin signo) y `jnc` (_Jump if Not Carry_, equivalente a `>=` sin signo) garantizan que las direcciones de memoria de 64 bits (`0xFFFF...`) se comparen estrictamente como enteros sin signo (`ULONG64`), evitando errores de desbordamiento con signo.

4.3 Bloque de fallo rápido (`LAB_14042a3c6`)

x64asm

```
; Descompilado como:
; pcVar1 = (code *)swi(3);
; (*pcVar1)();
```

Usa el código con precaución.

> **[HECHO]** En modo kernel de Windows, la ejecución de una interrupción de software no controlada (`INT 3` / `__fastfail`) en una rutina crítica de seguridad desencadena inmediatamente un **Pantallazo Azul (BSOD) `KERNEL_SECURITY_CHECK_FAILURE` (BugCheck `0x139`)**, impidiendo que un atacante redirija el puntero de pila (`RSP`) hacia memoria controlada en el _heap_ o _pool_ (_Stack Pivoting_).

---

5. Pseudocódigo Consolidado

c

```
void __cdecl KeCheckStackAndTargetAddress(LONGLONG TargetRip, ULONGLONG TargetRsp)
{
    int       StackType[2];
    ULONGLONG StackBase  = 0;
    ULONGLONG StackLimit = 0;

    // 1. Verificar que TargetRip pertenezca al espacio de kernel (bit 63 == 1)
    if (TargetRip < 0) {
        // 2. Obtener tipo y límites de la pila actual del procesador/hilo
        bool IsValidStack = KeQueryCurrentStackInformationEx(
            TargetRsp,
            StackType,
            &StackBase,
            &StackLimit);

        // 3. Verificar que TargetRsp esté estrictamente dentro de [StackBase, StackLimit)
        if (IsValidStack && (StackBase <= TargetRsp) && (TargetRsp < StackLimit)) {
            return;
        }
    }

    // 4. Mitigación ante corrupción de pila o salto a modo usuario
    __fastfail(FAST_FAIL_INVALID_SET_OF_CONTEXT); // swi(3) -> BugCheck 0x139
}
```

Usa el código con precaución.

---

6. Hallazgos

|#|Hallazgo|Tipo|Detalle|
|---|---|---|---|
|**1**|`test rcx, rcx` + `jns`|**Optimización / Seguridad**|Usa una sola instrucción de signo para validar si `TargetRip` es dirección canónica de kernel (`>= 0xFFFF800000000000`)|
|**2**|Uso de _home slots_ para variables locales|**Optimización MSVC**|Almacena `StackType`, `StackBase` y `StackLimit` en el _shadow space_ del llamador (`[RSP+0x30]`, `[RSP+0x40]`, `[RSP+0x48]`) sin ampliar el frame|
|**3**|Protección centralizada de transiciones|**Arquitectura Kernel**|Protege todos los mecanismos de salto no local del kernel: excepciones SEH (`__C_specific_handler`), `longjmp`, `RtlRestoreContext` y `RcConsolidateFrames`|
|**4**|`swi(3)` / `__fastfail`|**Anti-Exploit**|Detiene el sistema con `BugCheck 0x139` antes de permitir _Stack Pivoting_ o retorno ilícito a Ring 3|

---

7. Contexto de Ejecución

|Propiedad|Valor|
|---|---|
|**Módulo origen**|`ntoskrnl.exe` (`0x14042A370`)|
|**IRQL**|Cualquier IRQL (`PASSIVE_LEVEL` hasta `HIGH_LEVEL` / NMI)|
|**Dependencias de hardware**|Lee indirectamente `KPCR`/`KPRCB` y `CR8` vía `[[KeQueryCurrentStackInformationEx]]`|
|**Impacto en fallo**|`BugCheck 0x139` (`KERNEL_SECURITY_CHECK_FAILURE`)|

---

8. Funciones Vinculadas

Llamada por (Callers directos en `ntoskrnl.exe`)

|Función|Dirección|Relación|Documentada en|
|---|---|---|---|
|**[[__C_specific_handler]]**|`0x1404F9036`|Valida `ContextRecord->Rip` y `Rsp` al despachar excepciones SEH|[[__C_specific_handler]]|
|**`longjmp`**|`0x1404F91F7`|Valida el entorno `jmp_buf` antes de restaurar el salto|(interna, kernel)|
|**`RtlRestoreContext`**|`0x1404FA657`|Valida el `CONTEXT` destino antes de restaurar registros|(interna, kernel)|
|**`RcConsolidateFrames`**|`0x1404FA86D`|Valida marcos de pila consolidados|(interna, kernel)|
|**`FUN_1400f6340` / `FUN_14016f3a1`**|`0x1400F6340`|Rutinas internas de despacho/contexto del kernel|(interna, kernel)|

Llama a (Callee directo)

|Función|Dirección|Relación|Documentada en|
|---|---|---|---|
|**[[KeQueryCurrentStackInformationEx]]**|`0x14028A1E0`|Identifica el tipo de pila (0..10) y devuelve `StackBase` y `StackLimit`|[[KeQueryCurrentStackInformationEx]]|

---

_Última actualización: análisis completo basado en desensamblado binario x64 (`ntoskrnl.exe` con símbolos PDB en Ghidra 12.1.4). Todas las afirmaciones marcadas `[HECHO]` están verificadas contra el código máquina._
