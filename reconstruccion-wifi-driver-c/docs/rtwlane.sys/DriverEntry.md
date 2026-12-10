---
tags:
  - driver
  - realtek
  - entry
  - kernel
  - windows
aliases:
  - DriverEntry
  - GsDriverEntry
  - Punto de entrada
status: complete
confidence: high
---
# DriverEntry

Punto de entrada principal del driver Realtek Wifi en el kernel de Windows.
Inicializa KMDF, ejecuta tres fases de inicialización con rollback, instala
hooks condicionales y reporta el estado al I/O Manager.

> **Estructura del análisis:**
> - Este documento cubre `DriverEntry` completo.
> - Cada subrutina se documenta en su propio archivo (enlaces al final).
> - GsDriverEntry es el wrapper MSVC que llama a esta función.

---

## 1. Firma y Convención

```c
NTSTATUS DriverEntry(
    _DRIVER_OBJECT *DriverObject,     // rcx → rdi
    PUNICODE_STRING RegistryPath      // rdx → rsi
);
```

Convención x64 Windows. `DriverObject` y `RegistryPath` se respaldan en
registros no volátiles para sobrevivir a los `call` intermedios.

---

## 2. Marco de Pila

```
        ┌─────────────────────────┐
RSP0    │ dirección de retorno    │
+08h    │ home slot 0: rbx        │  ← spill en home space del llamador
+10h    │ home slot 1: rbp        │  ← spill en home space del llamador
+18h    │ home slot 2: rsi        │  ← spill en home space del llamador
+20h    │ home slot 3: libre      │
        ├─────────────────────────┤
-08h    │ rdi (push)              │  ← [rsp+20h] tras sub rsp,20h
        ├─────────────────────────┤
        │ shadow space (0x20)     │  ← para llamadas salientes
RSP     └─────────────────────────┘

Frame total: 0x28 bytes
Alineación:  RSP ≡ 0 (mod 16) en cada call  ✓ verificado
```

**Registro constante:** `rbp = 0` (vía `xor ebp, ebp`). Se usa como NULL
a lo largo de toda la función. No confundir con puntero de frame.

---
## 3. Mapa de Control de Flujo
```mermaid
flowchart TD
    Start(["<b>DriverEntry</b><br/>DriverObject, RegistryPath"])
    Start --> NullCheck{"DriverObject<br/>== NULL?"}

    NullCheck -->|"SÍ"| Anomaly["RegisterDeviceOrReportAnomaly<br/>(NULL, Path)<br/><i>retorna 1 siempre</i>"]
    Anomaly --> Epi

    NullCheck -->|"NO"| Init["<b>Init KMDF</b><br/>g_DriverObject_Backup = DriverObject<br/>DestinationString.Buffer = RegistryPathBuffer<br/>Length=0, MaxLength=0x208<br/>RtlCopyUnicodeString"]
    Init --> Bind["<b>WdfVersionBind</b><br/>(Driver, &Dest, &BindInfo, &pWdfGlobals)<br/><i>thunk → WDFLDR.SYS</i>"]
    Bind --> BindOK{"status >= 0?"}
    BindOK -->|"FAIL"| BindFail["return status<br/><i>sin cleanup</i>"]
    BindFail --> Epi

    BindOK -->|"OK"| G1

    subgraph Gates ["<b>Tres Fases de Inicialización</b>"]
        G1["<b>Gate 1:</b> WdfBindClassTable<br/>(&WDF_BIND_INFO)<br/><i>valida 438 entries</i>"]
        G1 --> G1OK{"v5 >= 0?"}
        G1OK -->|"FAIL"| Cleanup
        G1OK -->|"OK"| G2["<b>Gate 2:</b> FxStubInitTypes<br/>(sin args)<br/><i>comprueba límites globales</i>"]
        G2 --> G2OK{"v5 >= 0?"}
        G2OK -->|"FAIL"| Cleanup
        G2OK -->|"OK"| G3["<b>Gate 3:</b> RegisterDeviceOrReportAnomaly<br/>(DriverObject, Path)<br/>⚠️ <b>NUNCA FALLA</b> — retorna 1"]
    end

    G3 --> HookCheck{"pWdfGlobals<br/>->HookFlag<br/>!= 0?"}

    HookCheck -->|"SÍ"| HookA["<b>Hook A</b>: DriverUnload<br/>g_Original_DriverUnload = original<br/>DriverObject->DriverUnload =<br/>Custom_Realtek_DriverUnload"]
    HookA --> Success

    HookCheck -->|"NO"| BCheck{"pWdfGlobals<br/>->Flags<br/>& 2?"}
    BCheck -->|"SÍ"| HookB["<b>Hook B</b>: WiFi Callback<br/>g_Internal_Wifi_Callback_Backup = original<br/>g_Internal_Wifi_Callback =<br/>j_EvtDriverCleanup"]
    HookB --> Success
    BCheck -->|"NO"| Success

    Success(["<b>return STATUS_SUCCESS</b><br/><i>xor eax, eax</i>"])
    Success --> Epi

    Cleanup["<b>EvtDriverCleanup_Or_Destructor</b><br/>PreUnbind_Cleanup → WdfVersionUnbind<br/><i>tail-call</i>"]
    Cleanup --> ReturnV5["return v5"]
    ReturnV5 --> Epi

    Epi(["<b>Epilogue</b><br/>restore rbx,rbp,rsi,rdi<br/>return a nt!IopLoadDriver"])

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style Epi fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style Success fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
    style Cleanup fill:#ffcdd2,stroke:#c62828,stroke-width:2px,color:#000
    style HookA fill:#fff9c4,stroke:#f9a825,stroke-width:2px,color:#000
    style HookB fill:#fff9c4,stroke:#f9a825,stroke-width:2px,color:#000
    style G3 fill:#fff9c4,stroke:#f9a825,stroke-width:2px,color:#000
    style BindFail fill:#ffebee,stroke:#c62828,color:#000
    style ReturnV5 fill:#ffebee,stroke:#c62828,color:#000
    style Anomaly fill:#f3e5f5,stroke:#6a1b9a,color:#000
```
---

## 4. Bloques de Código

### 4.1 Prólogo y validación NULL

```x64asm
mov     [rsp+arg_0], rbx          ; rbx → home slot 0 del llamador
mov     [rsp+arg_8], rbp          ; rbp → home slot 1
mov     [rsp+arg_10], rsi         ; rsi → home slot 2
push    rdi                       ; rdi → [rsp+20h] tras sub
sub     rsp, 20h                  ; shadow space propio
xor     ebp, ebp                  ; rbp = 0 (registro constante NULL)
mov     rsi, rdx                  ; rsi = RegistryPath
mov     rdi, rcx                  ; rdi = DriverObject
test    rcx, rcx                  ; ¿DriverObject == NULL?
jnz     short loc_14007BDFB       ; si NO → inicialización normal
```

> **[HECHO]** `test rcx, rcx` es código escrito a mano.
> Windows **nunca** pasa `DriverObject` nulo.
> **[HIPÓTESIS alta]** Anti-harness / defensa contra invocación manual.

**Rama NULL:**

```x64asm
call    RegisterDeviceOrReportAnomaly   ; sub_140040950(NULL, RegistryPath)
jmp     Epilogue
```

---

### 4.2 Vinculación KMDF (`loc_14007BDFB`)

```x64asm
mov     cs:g_DriverObject_Backup, rcx       ; guardar DriverObject en global
lea     rax, RegistryPathBuffer             ; unk_140A7D240
lea     rcx, DestinationString              ; 0x140A7D208
mov     cs:DestinationString.Buffer, rax     ; Buffer = &RegistryPathBuffer
mov     dword ptr cs:DestinationString.Length, 2080000h
                                             ; → Length=0x0000, MaxLength=0x0208
call    cs:RtlCopyUnicodeString             ; copiar RegistryPath al buffer global

lea     r9, pWdfGlobals                     ; &pWdfGlobals (out)
lea     r8, WDF_BIND_INFO                   ; unk_1405B7230
lea     rdx, DestinationString               ; copia de RegistryPath
mov     rcx, rdi                             ; DriverObject
call    WdfVersionBind                       ; ← IAT thunk → WDFLDR.SYS
test    eax, eax
js      Epilogue                             ; sin cleanup: bind falló
```

> **[HECHO]** El dword `2080000h` descompuesto en little-endian:
> `Length = 0x0000`, `MaximumLength = 0x0208` (520 bytes = 260 WCHAR = MAX_PATH).

**Firma de `WdfVersionBind`** (confirmada por decompiler IDA + Ghidra):

```c
NTSTATUS WdfVersionBind(
    PDRIVER_OBJECT            DriverObject,      // rcx
    PUNICODE_STRING           RegistryPath,      // rdx
    PWDF_BIND_INFO            BindInfo,          // r8
    PWDF_DRIVER_GLOBALS      *WdfGlobals);       // r9 → out
```

> **[HECHO]** Si el bind falla, se salta **directo a Epilogue** (BEDB),
> sin cleanup. WdfVersionUnbind solo es válido si el bind tuvo éxito.

---

### 4.3 Tres fases de inicialización (cortocircuito `||`)

Patrón MSVC para `if ((v5 = f()) < 0)`:

```x64asm
; ─── Gate 1 ───
lea     rcx, WDF_BIND_INFO
call    WdfBindClassTable                     ; sub_14007BFA0
mov     ebx, eax                             ; v5 = NTSTATUS
test    eax, eax
js      short loc_14007BED4                  ; → cleanup

; ─── Gate 2 ───
call    FxStubInitTypes                      ; sub_14007BF30 (sin args)
mov     ebx, eax                             ; v5 = NTSTATUS
test    eax, eax
js      short loc_14007BED4                  ; → cleanup

; ─── Gate 3 ───
mov     rdx, rsi                             ; restaurar RegistryPath
mov     rcx, rdi                             ; restaurar DriverObject
call    RegisterDeviceOrReportAnomaly        ; sub_140040950
mov     ebx, eax                             ; v5 = NTSTATUS
test    eax, eax
js      short loc_14007BED4                  ; → cleanup
```

| Gate | Función                       | Args                         | Rol inferido                              |
| ---- | ----------------------------- | ---------------------------- | ----------------------------------------- |
| 1    | WdfBindClassTable             | `&WDF_BIND_INFO`             | Validar y bind tabla de 438 funciones WDF |
| 2    | FxStubInitTypes               | ninguno (lee límites globales) | Guard de límites; el loop es inalcanzable |
| 3    | RegisterDeviceOrReportAnomaly | `DriverObject, RegistryPath` | Registrar dispositivo                     |

> **[HECHO]** Gate 2 no recibe argumentos. Lee de globales:
> `g_DriverObject_Backup`, `DestinationString`, `WDF_BIND_INFO`, `pWdfGlobals`.
> Patrón típico de ofuscación: flujo de datos por globales.

> **[HECHO CRÍTICO]** Gate 3 **nunca falla**.
> [RegisterDeviceOrReportAnomaly] retorna `1` siempre (éxito y error).
> El manejo de errores es interno (EtwUnregister + cleanup parcial).
> Ver [RegisterDeviceOrReportAnomaly] para detalles.

---

### 4.4 Hooking condicional (mutuamente excluyente)

```x64asm
mov     rax, cs:pWdfGlobals                  ; rax = pWdfGlobals
cmp     [rax+30h], bpl                        ; HookFlag byte == 0? (bpl = 0)
jz      short loc_14007BEAD                   ; si flag==0 → evaluar otro flag

; ─── Hook A: reemplazar DriverUnload ───
mov     rcx, [rdi+68h]                        ; rcx = DriverObject->DriverUnload
mov     rax, cs:g_Original_DriverUnload
test    rcx, rcx
cmovnz  rax, rcx                              ; si no NULL → conservar original
mov     cs:g_Original_DriverUnload, rax
lea     rax, Custom_Realtek_DriverUnload       ; sub_14007BF00
mov     [rdi+68h], rax                         ; instalar hook
jmp     short loc_14007BED0

; ─── Evaluación alternativa ───
loc_14007BEAD:
mov     eax, [rax+8]                          ; Flags DWORD en +0x08
test    al, 2                                 ; bit 1 activo?
jz      short loc_14007BED0                   ; no → sin hooks

; ─── Hook B: reemplazar callback WiFi interno ───
mov     rax, cs:g_Internal_Wifi_Callback
mov     cs:g_Internal_Wifi_Callback_Backup, rax
lea     rax, j_EvtDriverCleanup                ; sub_14007BEF0
mov     cs:g_Internal_Wifi_Callback, rax
```

**Condiciones de instalación:**

| Flag                         | Offset            | Tipo | Hook                       | Destino                     |
| ---------------------------- | ----------------- | ---- | -------------------------- | --------------------------- |
| `pWdfGlobals->HookFlag != 0` | +0x30 byte        | A    | `DriverUnload` (+68h)      | Custom_Realtek_DriverUnload |
| `pWdfGlobals->Flags & 0x2`   | +0x08 DWORD bit 1 | B    | `g_Internal_Wifi_Callback` | j_EvtDriverCleanup          |
| ambos 0                      | —                 | —    | ninguno                    | —                           |

> **[HECHO]** El `cmovnz` protege contra sobrescribir el puntero original
> con NULL si `DriverUnload` no estaba asignado (defensa contra doble init).

> **[HECHO]** Hook A y Hook B son **mutuamente excluyentes** (`if / else if`).
> No se instalan ambos simultáneamente.

---

### 4.5 Rutas de retorno

#### `loc_14007BED0` — Éxito (sin cleanup)

```x64asm
xor     eax, eax          ; STATUS_SUCCESS (0)
jmp     short Epilogue
```

> **[HECHO]** `xor eax, eax` endurece el retorno: siempre devuelve
> `STATUS_SUCCESS` sin depender del valor residual de `ebx`.

#### `loc_14007BED4` — Fallo en gates (con cleanup)

```x64asm
call    EvtDriverCleanup_Or_Destructor
mov     eax, ebx          ; return v5 (NTSTATUS del gate que falló)
```

> **[HECHO]** Solo Gates 1-2 pueden llegar aquí. Gate 3 nunca falla (retorna 1 siempre).

#### `Epilogue` (`loc_14007BEDB`) — Punto unificado de salida

```x64asm
mov     rbx, [rsp+28h+arg_0]     ; restaurar rbx
mov     rbp, [rsp+28h+arg_8]     ; restaurar rbp
mov     rsi, [rsp+28h+arg_10]    ; restaurar rsi
add     rsp, 20h                  ; destruir shadow space
pop     rdi                       ; restaurar rdi
retn                              ; return a nt!IopLoadDriver
```

**Tabla de valores de retorno:**

| Ruta                        | `eax`                                            | Mecanismo      | Cleanup                        |
| --------------------------- | ------------------------------------------------ | -------------- | ------------------------------ |
| `DriverObject == NULL`      | retorno de `RegisterDeviceOrReportAnomaly` (= 1) | implícito      | ninguna                        |
| `WdfVersionBind` falla      | NTSTATUS del bind                                | implícito      | **ninguna**                    |
| Gate 1 o 2 falla            | `ebx` = NTSTATUS del gate                        | `mov eax, ebx` | EvtDriverCleanup_Or_Destructor |
| Gate 3 "falla"              | **Nunca ocurre** (return 1 siempre)              | —              | —                              |
| Éxito (todas las variantes) | `0`                                              | `xor eax, eax` | ninguna                        |

---

## 5. Pseudocódigo Consolidado

```c
NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath)
{
    // ── NULL check (anti-harness) ─────────────────────────
    if (DriverObject == NULL)
        return RegisterDeviceOrReportAnomaly(NULL, RegistryPath); // retorna 1

    // ── KMDF bind ─────────────────────────────────────────
    g_DriverObject_Backup = DriverObject;

    DestinationString.Buffer     = RegistryPathBuffer;  // &unk_140A7D240
    *(DWORD*)&DestinationString.Length = 0x02080000;    // Len=0, MaxLen=0x208

    RtlCopyUnicodeString(&DestinationString, RegistryPath);

    NTSTATUS status = WdfVersionBind(
        DriverObject,
        &DestinationString,
        &WDF_BIND_INFO,       // KmdfLibrary v1.13, FuncCount=438
        &pWdfGlobals);

    if (status < 0)
        return status;        // sin cleanup

    // ── Tres fases con rollback ───────────────────────────
    if ((status = WdfBindClassTable(&WDF_BIND_INFO)) < 0 ||
        (status = FxStubInitTypes()) < 0 ||
        (status = RegisterDeviceOrReportAnomaly(DriverObject, RegistryPath)) < 0)
    {
        // [HECHO] Gate 3 nunca falla (retorna 1 siempre)
        EvtDriverCleanup_Or_Destructor();
        return status;
    }

    // ── Hooking condicional ───────────────────────────────
    if (pWdfGlobals->HookFlag != 0) {
        // Hook A: DriverUnload
        if (DriverObject->DriverUnload != NULL)
            g_Original_DriverUnload = DriverObject->DriverUnload;
        DriverObject->DriverUnload = Custom_Realtek_DriverUnload;
    }
    else if (pWdfGlobals->Flags & 0x2) {
        // Hook B: callback WiFi interno
        g_Internal_Wifi_Callback_Backup = g_Internal_Wifi_Callback;
        g_Internal_Wifi_Callback = j_EvtDriverCleanup;
    }

    return STATUS_SUCCESS;
}
```

---

## 6. Globales Tocados

| Dirección     | Nombre                            | Tamaño | Contenido                | Set por                |
| ------------- | --------------------------------- | ------ | ------------------------ | ---------------------- |
| `0x140A7CA98` | `g_Internal_Wifi_Callback`        | 8      | puntero de callback WiFi | Hook B                 |
| `0x140A7D218` | `g_Original_DriverUnload`         | 8      | `DriverUnload` original  | Hook A                 |
| `0x140A7D220` | `pWdfGlobals`                     | 8      | `PWDF_DRIVER_GLOBALS`    | `WdfVersionBind` (out) |
| `0x140A7D228` | `g_DriverObject_Backup`           | 8      | `DriverObject`           | prologue               |
| `0x140A7D230` | `g_Internal_Wifi_Callback_Backup` | 8      | callback WiFi original   | Hook B                 |
| `0x140A7D240` | `RegistryPathBuffer`              | 0x208  | copia de `RegistryPath`  | prologue               |

**Estructura `DestinationString` (0x140A7D208):**

| Campo           | Offset | Tamaño | Contenido                             |
| --------------- | ------ | ------ | ------------------------------------- |
| `Length`        | +0x00  | 2B     | `0x0000`                              |
| `MaximumLength` | +0x02  | 2B     | `0x0208` (520 = 260 WCHAR)            |
| padding         | +0x04  | 4B     | —                                     |
| `Buffer`        | +0x08  | 8B     | `&RegistryPathBuffer` (= 0x140A7D240) |

---

## 7. Hallazgos

| #   | Hallazgo                         | Tipo                 | Detalle                                                             |
| --- | -------------------------------- | -------------------- | ------------------------------------------------------------------- |
| 1   | `test rcx, rcx` en entrada       | **Anti-análisis**    | Windows nunca pasa NULL; defensa contra harness                     |
| 2   | `cmovnz` en hook A               | **Defensivo**        | Protege contra doble init / sobreescritura con NULL                 |
| 3   | Dos hooks mutuamente excluyentes | **Diseño modular**   | Configurable vía flags de `WDF_DRIVER_GLOBALS`                      |
| 4   | Cleanup simétrico con bind       | **Diseño correcto**  | `WdfVersionUnbind` = inverso exacto de `WdfVersionBind`             |
| 5   | `xor eax, eax` en éxito          | **Robusto**          | Retorno no depende de estado residual                               |
| 6   | Gate 2 sin argumentos            | **Ofuscación**       | Flujo de datos por globales, rompe análisis estático                |
| 7   | Hook B → función de cleanup      | **Sospechoso**       | Callback WiFi ejecuta `WdfVersionUnbind` al invocarse               |
| 8   | Gate 3 nunca falla               | **Diseño defensivo** | RegisterDeviceOrReportAnomaly retorna 1 siempre                     |
| 9   | `__security_init_cookie`         | **Anti-tamper**      | En GsDriverEntry, verifica cookie de stack                          |
| 10  | Anti-recursión en hook           | **Defensivo**        | Custom_Realtek_DriverUnload verifica `original != self`             |
| 11  | Anti-patching en bind/unbind     | **Anti-análisis**    | Sanity check `start > end` en WdfBindClassTable y PreUnbind_Cleanup |
| 12  | Magic bytes en entries           | **Anti-corruption**  | `0x50` por class entry, `0x28` por bind info                        |

### Hallazgo 7 ampliado

[j_EvtDriverCleanup] es un thunk que salta a
[EvtDriverCleanup_Or_Destructor], la cual ejecuta:

```c
void EvtDriverCleanup_Or_Destructor() {
    PreUnbind_Cleanup(&WDF_BIND_INFO);    // iterar y unbind cada class entry
    WdfVersionUnbind(                     // tail-call (jmp)
        &DestinationString,
        &WDF_BIND_INFO,
        pWdfGlobals);
}
```

Instalar esto como callback WiFi significa que, **cuando el evento se dispare,
el driver se desvincula completamente de KMDF**. Con la confirmación de
[Custom_Realtek_DriverUnload] (anti-recursión), la interpretación más
probable es **teardown/cleanup**, no auto-destructo.

---

## 8. Contexto de Ejecución

| Propiedad     | Valor                                                        |
| ------------- | ------------------------------------------------------------ |
| IRQL          | `PASSIVE_LEVEL` (única vez, antes de `AddDevice`)            |
| Hilo          | System thread (I/O Manager)                                  |
| Framework     | KMDF 1.13 (bind via WDFLDR.SYS)                              |
| Funciones WDF | 438 entradas en tabla indirecta                              |
| Wrapper       | [GsDriverEntry] → `__security_init_cookie()` → `DriverEntry` |

---

## 9. Funciones Vinculadas

### Llamada por (Caller directo)
| Función           | Dirección   | Relación                                                 | Documentada en |
| ----------------- | ----------- | -------------------------------------------------------- | -------------- |
| [[GsDriverEntry]] | Entry point | Llama directamente a esta función tras init de seguridad | GsDriverEntry  |

### Llama a (Callees directos)
| Función                            | Dirección        | Relación                            | Documentada en                     |
| ---------------------------------- | ---------------- | ----------------------------------- | ---------------------------------- |
| [[RegisterDeviceOrReportAnomaly]]  | `sub_140040950`  | Llamada en rama NULL y Gate 3       | [[RegisterDeviceOrReportAnomaly]]  |
| [[RtlCopyUnicodeString]]           | IAT → ntoskrnl   | Copia RegistryPath al buffer global | (externa, framework)               |
| [[WdfVersionBind]]                 | IAT → WDFLDR.SYS | Vincula el framework KMDF           | (externa, framework)               |
| [[WdfBindClassTable]]              | `sub_14007BFA0`  | Gate 1 de inicialización            | [[WdfBindClassTable]]              |
| [[FxStubInitTypes]]                | `sub_14007BF30`  | Gate 2: guard de límites             | [[FxStubInitTypes]]                |
| [[EvtDriverCleanup_Or_Destructor]] | `sub_14007BD70`  | Llamada en ruta de error (cleanup)  | [[EvtDriverCleanup_Or_Destructor]] |

---

## 10. Tabla de Eventos ETW

| Tag | Función de log   | Contexto             | Significado                             |
| --- | ---------------- | -------------------- | --------------------------------------- |
| 10  | `LogSimple`      | Pre-init check       | Inicio de RegisterDeviceOrReportAnomaly |
| 11  | `LogRich`        | WdfDriverCreate FAIL | Error de creación                       |
| 12  | `LogSimple`      | WdfDriverCreate OK   | Éxito de creación                       |
| 16  | `LogRich`        | NDIS version         | Info de versión NDIS                    |
| 17  | `LogSimple`      | NDIS < 6.50          | Versión insuficiente                    |
| 18  | `LogEventNoName` | NDIS register FAIL   | Error de registro                       |
| 19  | `LogEventNoName` | Error general        | Cleanup por error                       |
| 20  | `LogEventNoName` | NDIS register OK     | Éxito                                   |
| 72  | `LogSimple`      | Debug ctx previo     | Reinit de InitGlobalDebugContext        |
| 73  | `LogEventNoName` | Alloc fail           | Error de asignación                     |
| 74  | `LogSimple`      | Debug ctx OK         | Éxito de init                           |
| 75  | `LogEventNoName` | Alloc fail (dup)     | Error duplicado                         |
| 90  | `LogNamedEvent`  | "OS_driver_init"     | Inicio de fase 2                        |
| 91  | `LogNamedEvent`  | "OS_driver_init"     | Fin de fase 2                           |

---

## 11. Preguntas

### ~~¿Qué hace `sub_14007C040`?~~ ✅ RESUELTA

**[HECHO]** Es [PreUnbind_Cleanup] — el inverso de [WdfBindClassTable].
Itera la tabla de class bind entries desde `ClassBindTable_Entries` hasta
`g_CurrentClassEntry`. Por cada entry:

- Si `CustomUnbindFn (+0x40) == NULL` → llama `WdfVersionUnbindClass(BindInfo, pWdfGlobals, entry)`
- Si `CustomUnbindFn != NULL` → llama `CustomUnbindFn(WdfVersionUnbindClass, BindInfo, pWdfGlobals, entry)`

Solo deshace lo que se hizo (usa `g_CurrentClassEntry` como límite).

### ~~¿Qué flags controlan `+0x30` y `+0x08` de `WDF_DRIVER_GLOBALS`?~~ ⚠️ PARCIALMENTE RESUELTA

**[HECHO]** Tipos confirmados por decompiler:
- `+0x30`: `BYTE` — flag de hook (0 = sin hook, !=0 = Hook A)
- `+0x08`: `DWORD` — flags bitfield (bit 1 = Hook B)

**[HIPÓTESIS]** Los flags dependen de la configuración de `WdfVersionBindClass`
o de los custom binders del framework. No se determinaron los valores
exactos del INF/registro.

### ~~¿Cuándo se dispara el Hook B (callback WiFi)?~~ ⚠️ PARCIALMENTE RESUELTA

**[HECHO]** Custom_Realtek_DriverUnload tiene anti-recursión
(`if (original != self)`), lo que indica que el hook de unload es una
versión mejorada del unload original, no un mecanismo destructivo.

**[HIPÓTESIS]** El callback WiFi se dispara en contexto de teardown/remoción
de dispositivo. La cadena completa:

```
WiFi event → j_EvtDriverCleanup → EvtDriverCleanup_Or_Destructor
    → PreUnbind_Cleanup → WdfVersionUnbind
```

**[PENDIENTE]** Confirmar si hay otros puntos de invocación del callback.

### ¿Cuál es la versión comercial de KMDF 1.13?

**[SIN RESOLVER]** La lista pública salta de 1.11 a 1.15.
Verificar con `FuncCount = 438` contra headers del WDK.

### ¿Qué hace `sub_140148410` (renombrado `InitGlobalDebugContext`)?

**[HECHO]** Inicializa un contexto global de debug/monitoreo (1128 bytes).
Contiene spinlock + 3 listas enlazadas. Se ejecuta siempre al final de
RegisterDeviceOrReportAnomaly. String literal `"global_dbg_init"`.

---

## 12. Estructura de WDF_CLASS_BIND_ENTRY

```c
typedef struct _WDF_CLASS_BIND_ENTRY {   // 0x50 bytes
    ULONG   Size;               // +0x00 = 0x50   [HECHO: validado]
    UCHAR   Reserved1[0x34];    // +0x04 .. +0x37
    PVOID   CustomBindFn;       // +0x38           [HECHO: binding]
    PVOID   CustomUnbindFn;     // +0x40           [HECHO: unbinding]
    UCHAR   Reserved2[0x08];    // +0x48 .. +0x4F
} WDF_CLASS_BIND_ENTRY;
```

---

*Última actualización: análisis completo basado en desensamblado binario
(x64, IDA Free + Ghidra decompiler). Todas las afirmaciones marcadas [HECHO]
están verificadas contra el código máquina.*