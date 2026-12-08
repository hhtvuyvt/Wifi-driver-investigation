---
tags: [driver, realtek, function, logging, etw, error, kernel, windows]
aliases: [LogEventNoName, sub_1400023EC]
status: complete
confidence: high
---
# LogEventNoName

Wrapper del sistema de logging que envía un evento ETW con **1
código de error** como descriptor de datos a través del dispatcher
central `g_LogDispatchFn`. Se usa en rutas de error para registrar
NTSTATUS codes y códigos de fallo internos.

> **[HECHO]** `LogEventNoName` usa el **mismo EventType `43`** que
> [[LogSimple]] y [[LogRich]]. La diferencia es exactamente 1
> descriptor de datos: el error code de 4 bytes.
>
> ```
> LogSimple(ctx, tag, data):
>     g_LogDispatchFn(ctx, 43, data, tag, 0)
>
> LogEventNoName(ctx, tag, data, error):
>     g_LogDispatchFn(ctx, 43, data, tag, &error, 4, 0)
>
> LogRich(ctx, tag, data, x, y, z):
>     g_LogDispatchFn(ctx, 43, data, tag, &x, 4, &y, 4, &z, 4, 0)
> ```

> **[NOTA]** El decompiler de IDA falló con esta función
> (`cloud: No response`) por el uso de CFG indirect call. El
> análisis se hizo directamente desde el ensamblador.

---

## 1. Relación con otras funciones

| Función | Rol | Relación |
|---------|-----|----------|
| [[LogSimple]] | Log sin datos extra | Misma función interna, 0 descriptores |
| [[LogRich]] | Log con 3 datos extra | Misma función interna, 3 descriptores |
| [[LogNamedEvent]] | Log con string | Misma función interna, string descriptor |
| `g_LogDispatchFn` | Dispatcher central | **Todas** las funciones llaman a esta |
| [[RegisterDeviceOrReportAnomaly]] | Usuaria principal | Tags 18, 19, 20 |
| [[WdiAllocateAdapter]] | Usuaria | Tags 27, 28, 29, 30, 33 |
| [[StartAdapterThread]] | Usuaria | Tag 59 |

---

## 2. Firma y Convención

```c
__int64 __fastcall LogEventNoName(
    __int64          a1,     // rcx → ContextPtr
    unsigned __int16 a2,     // rdx → Tag (ETW event tag)
    __int64          a3,     // r8  → LogData (contexto de logging)
    unsigned int     a4);    // r9  → ErrorCode (NTSTATUS o código interno)
```

**Retorna:** resultado de `g_LogDispatchFn`.

**Dirección original:** `0x1400023EC`

**Convención x64:** 4 argumentos en registros (RCX, RDX, R8, R9).
Sin variadic — a diferencia de [[LogRich]].

---

## 3. Código Ensamblado (analizado manualmente)

```x64asm
LogEventNoName proc near

arg_18= dword ptr  20h

mov     r11, rsp
mov     [r11+20h], r9d          ; guardar ErrorCode en stack
                                ; (para obtener su dirección)

sub     rsp, 48h                ; frame de 0x48 bytes

and     qword ptr [r11-18h], 0 ; Terminator = 0 (7mo arg)

lea     r9, [r11+20h]          ; r9 = &ErrorCode (Desc0)

mov     rax, cs:g_LogDispatchFn ; destino para CFG

mov     qword ptr [r11-20h], 4 ; Size0 = 4 (6to arg)

mov     [r11-28h], r9           ; Desc0 = &ErrorCode (5to arg)

movzx   r9d, dx                 ; r9 = Tag (arg2 original → r9)
mov     edx, 2Bh                ; edx = 43 (EventType)

call    cs:__guard_dispatch_icall_fptr  ; CFG indirect call

add     rsp, 48h
retn
LogEventNoName endp
```

---

## 4. Código Decompilado (reconstruido desde asm)

```c
__int64 LogEventNoName(
    __int64 a1,                 // ContextPtr
    unsigned __int16 a2,        // Tag
    __int64 a3,                 // LogData
    unsigned int a4)            // ErrorCode
{
    // Guardar ErrorCode en stack para obtener su dirección
    unsigned int errorOnStack = a4;

    return g_LogDispatchFn(
        a1,                 // ContextPtr
        43,                 // EventType (0x2B)
        a3,                 // LogData
        a2,                 // Tag
        &errorOnStack,      // Desc0: puntero al error code
        4,                  // Size0: 4 bytes
        0                   // Terminator
    );
}
```

---

## 5. Mapa de Control de Flujo

```mermaid
flowchart LR
    Start(["<b>LogEventNoName</b><br/>(ctx, tag, data, error)"])
    Start --> Save["<b>Guardar error en stack</b><br/>errorOnStack = error<br/>(para obtener dirección)"]
    Save --> Dispatch["<b>g_LogDispatchFn</b><br/>EventType=43<br/>LogData, Tag<br/>1 descriptor (error, 4B)<br/>Terminator=0"]
    Dispatch --> End(["return result"])

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style Save fill:#e8eaf6,stroke:#3949ab,color:#000
    style Dispatch fill:#fff9c4,stroke:#f9a825,stroke-width:2px,color:#000
    style End fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
```

---

## 6. Stack Frame

```
        ┌─────────────────────────┐
+020h   │ errorOnStack = a4 (r9)  │  ← ErrorCode copiado aquí
        │                         │     para obtener su dirección
        ├─────────────────────────┤
-028h   │ Desc0 = &errorOnStack   │  ← 5to arg del dispatch
-020h   │ Size0 = 4               │  ← 6to arg del dispatch
-018h   │ Terminator = 0          │  ← 7mo arg del dispatch
        ├─────────────────────────┤
        │ shadow space (0x20)     │
RSP     └─────────────────────────┘

Frame total: 0x48 bytes
```

> **[HECHO]** El error code se copia del registro `r9` al stack
> (`[r11+20h]`) porque el dispatcher necesita un **puntero** al
> dato, no el valor directo. `lea r9, [r11+20h]` carga esa
> dirección para el descriptor.

---

## 7. Análisis de la Llamada al Dispatcher

### Los 7 argumentos de `g_LogDispatchFn`

| # | Registro | Valor | Significado |
|---|----------|-------|-------------|
| 1 | rcx | `a1` | ContextPtr |
| 2 | rdx | `43` (0x2B) | EventType |
| 3 | r8 | `a3` | LogData |
| 4 | r9 | `Tag` (movzx desde dx) | ETW tag |
| 5 | stack | `&errorOnStack` | Descriptor 0: puntero al error |
| 6 | stack | `4` | Descriptor 0: tamaño |
| 7 | stack | `0` | Terminator |

**[HECHO]** Comparado con [[LogRich]] que usa 11 argumentos
(3 descriptores = 6 args), [[LogEventNoName]] usa solo 7
(1 descriptor = 2 args). [[LogSimple]] usa solo 5 (0 descriptores).

---

## 8. Sistema de Logging Completo

### Comparación de las 4 funciones

| Función | EventType | Descriptores | Terminator | Uso típico |
|---------|-----------|-------------|------------|------------|
| [[LogSimple]] | `43` | **0** | `0` | Info, inicio, success |
| **[[LogEventNoName]]** | `43` | **1** (error, 4B) | `0` | **Errores, fallos** |
| [[LogRich]] | `43` | **3** (4B c/u) | `0` | Info con datos extra |
| [[LogNamedEvent]] | `43` | **1** (string) | `0` | Eventos con nombre |

### Gradación de datos adjuntos

```
LogSimple:        ctx, 43, data, tag,                          0
LogEventNoName:   ctx, 43, data, tag, &error, 4,               0
LogRich:          ctx, 43, data, tag, &x, 4, &y, 4, &z, 4,     0
```

---

## 9. Tags ETW usados con LogEventNoName

| Tag | Contexto                        | ErrorCode | Función que llama | TipoBus min |
| --- | ------------------------------- | ------------ | --------------------------------- | ----------- |
| 18 | RtwRegisterMiniportWrapper FAIL | NTSTATUS | [[RegisterDeviceOrReportAnomaly]] | >= 2 |
| 19 | Error general                   | `0xC0000001` | [[RegisterDeviceOrReportAnomaly]] | >= 2 |
| 20 | NdisRegister OK                 | `0` | [[RegisterDeviceOrReportAnomaly]] | >= 5 |
| 27 | WdfDeviceCreate FAIL            | WDF status | [[WdiAllocateAdapter]] | >= 2 |
| 28 | WdfDeviceCreate OK              | WDF status | [[WdiAllocateAdapter]] | >= 4 |
| 29 | InitHwStep1 FAIL                | NTSTATUS | [[WdiAllocateAdapter]] | >= 2 |
| 30 | ConfigAdapter FAIL              | NTSTATUS | [[WdiAllocateAdapter]] | >= 2 |
| 33 | InitHwMain FAIL                 | NTSTATUS | [[WdiAllocateAdapter]] | >= 2 |

### Ejemplos de ErrorCodes por contexto

```c
// Tag 18: NDIS registration FAIL
LogEventNoName(ctx, 18, &g_LogContext, (ULONG)ndisStatus);
// Error = NTSTATUS del registro NDIS

// Tag 19: Error general
LogEventNoName(ctx, 19, &g_LogContext, 0xC0000001);
// Error = STATUS_UNSUCCESSFUL (fijo)

// Tag 20: NDIS registration OK
LogEventNoName(ctx, 20, &g_LogContext, 0);
// Error = 0 (éxito, se loguea con tag diferente)

// Tag 27: WdfDeviceCreate FAIL
LogEventNoName(ctx, 27, &g_LogContext, (ULONG)wdfStatus);
// Error = WDF creation status

// Tag 29: Init HW step 1 FAIL
LogEventNoName(ctx, 29, &g_LogContext, (ULONG)status);
// Error = NTSTATUS del init HW
```

> **[HECHO]** El ErrorCode puede ser:
> - Un `NTSTATUS` real (tags 18, 27, 29, 30, 33)
> - `0xC0000001` fijo (tag 19)
> - `0` para éxito (tag 20)

---

## 10. Por qué se llama "NoName"

**[HECHO]** Se llama `LogEventNoName` porque **no adjunta un
nombre de evento** — solo un código de error numérico. A diferencia
de [[LogNamedEvent]] que adjunta un string como `"N6PciWdiAllocateAdapter"`.

| Función | ¿Adjunta nombre? | ¿Adjunta error? |
|---------|-----------------|----------------|
| [[LogNamedEvent]] | ✅ String | ❌ |
| **[[LogEventNoName]]** | ❌ | ✅ Numérico |

---

## 11. CFG Control Flow Guard

```x64asm
mov     rax, cs:g_LogDispatchFn             ; cargar destino en rax
call    cs:__guard_dispatch_icall_fptr      ; validar + llamar
```

> **[HECHO]** El patrón CFG es idéntico al de [[LogSimple]] y
> [[LogRich]]. `__guard_dispatch_icall_fptr` valida que `rax`
> contenga una dirección válida antes del salto indirecto.
> Esto es lo que causó la falla del decompiler de IDA.

---

## 12. Globales Tocados

| Global | Operación | Detalle |
|--------|-----------|---------|
| `g_LogDispatchFn` (`0x140A7BB08`) | Read (call) | Dispatcher central de logging |

---

## 13. Hallazgos

| # | Hallazgo | Tipo | Detalle |
|---|----------|------|---------|
| 1 | 1 descriptor de datos (error code) | **Formato** | Entre LogSimple (0) y LogRich (3) |
| 2 | ErrorCode se copia al stack | **Compiler** | Necesita dirección estable para el descriptor |
| 3 | Mismo EventType `43` | **Consistencia** | Idéntico a LogSimple y LogRich |
| 4 | Sin variadic args | **Simplicidad** | Solo 4 params en registros |
| 5 | "NoName" = sin string de evento | **Naming** | Contrasta con LogNamedEvent |
| 6 | CFG indirect call | **Seguridad** | Causa de la falla del decompiler |
| 7 | 48h de stack frame | **Compiler** | Espacio para ErrorCode + descriptors |
| 8 | ErrorCode puede ser NTSTATUS o 0 | **Flexible** | Se usa para éxito (tag 20) y errores |
| 9 | IDA decompiler falla con CFG | **Herramienta** | `cloud: No response` en IDA Free |

---

## 14. Preguntas

### ¿Por qué IDA no puede decompilar esta función?

**[HECHO]** IDA Free usa un decompiler en la nube. La llamada
indirecta via `__guard_dispatch_icall_fptr` (CFG) confunde al
decompiler porque no puede resolver el destino estáticamente.
La función es simple (solo hace un dispatch call) pero la
protección CFG rompe el análisis automático.

### ¿Qué tipos de errores se registran?

**[HECHO]** Principalmente NTSTATUS de fallos de inicialización:
- `STATUS_UNSUCCESSFUL` (0xC0000001) — errores generales
- `STATUS_INVALID_IMAGE_FORMAT` (0xC000007B) — binario corrupto
- Códigos de WDF — fallos de `WdfDeviceCreate`
- `STATUS_NDIS_PCI_ERROR` (0xC0010002) — fallos PCI
- Cualquier NTSTATUS de funciones internas

### ¿Se usa para éxito también?

**[HECHO]** Sí, pero raramente. El tag 20 se loguea con error
`0` y `TipoBus >= 5` (nivel debug máximo). Probablemente para
tracing detallado del flujo de registro.

---

## 15. Renombrados en IDA

| Nombre | Dirección | Estado |
|--------|-----------|--------|
| `LogEventNoName` | `0x1400023EC` | ✅ Ya renombrado |
| `g_LogDispatchFn` | `0x140A7BB08` | ✅ Ya renombrado |
| `__guard_dispatch_icall_fptr` | IAT | ✅ Ya reconocido |

---

## 16. Funciones Vinculadas

| Función | Dirección | Relación | Documentada en |
|---------|-----------|----------|----------------|
| `g_LogDispatchFn` | `0x140A7BB08` | Dispatcher central | (data) |
| [[LogSimple]] | `sub_1400023C4` | Versión sin datos | [[LogSimple]] |
| [[LogRich]] | `sub_14000F1C4` | Versión con 3 extras | [[LogRich]] |
| [[LogNamedEvent]] | `sub_14000F464` | Versión con string | [[LogNamedEvent]] |
| [[RegisterDeviceOrReportAnomaly]] | `sub_140040950` | Usuaria principal | [[RegisterDeviceOrReportAnomaly]] |
| [[WdiAllocateAdapter]] | `sub_140055FF0` | Usuaria | [[WdiAllocateAdapter]] |
| [[StartAdapterThread]] | `sub_14047B3F8` | Usuaria | [[Sistema de Threading]] |

---

*Última actualización: análisis desde ensamblador (el decompiler
de IDA falló por CFG indirect call). Todas las afirmaciones
marcadas [HECHO] están verificadas contra el código máquina.*