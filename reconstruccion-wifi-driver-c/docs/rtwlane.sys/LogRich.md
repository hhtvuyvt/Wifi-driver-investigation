---
tags: [driver, realtek, function, logging, etw, kernel, windows]
aliases: [LogRich, sub_14000F1C4]
status: complete
confidence: high
---
# LogRich

Wrapper del sistema de logging que envía un evento ETW con **3
datos extra** a través del dispatcher central `g_LogDispatchFn`.
Cada dato extra se adjunta como descriptor `(puntero, tamaño)` —
patrón idéntico a `EtwWriteWrapper`.

> **[HECHO]** `LogRich` usa el **mismo EventType `43`** que
> [[LogSimple]]. La única diferencia son los 3 descriptores de datos
> adjuntos. Internamente es la misma función de dispatch.
>
> ```
> LogSimple(ctx, tag, data):
>     g_LogDispatchFn(ctx, 43, data, tag, 0)
>
> LogRich(ctx, tag, data, x, y, z):
>     g_LogDispatchFn(ctx, 43, data, tag,
>         &x, 4, &y, 4, &z, 4, 0)
> ```

---

## 1. Relación con otras funciones

| Función                           | Rol                  | Relación                                 |
| --------------------------------- | -------------------- | ---------------------------------------- |
| [[LogSimple]]                     | Log sin datos extra  | Misma función interna, 0 descriptores    |
| [[LogEventNoName]]                | Log con 1 error code | Misma función interna, 1 descriptor      |
| [[LogNamedEvent]]                 | Log con string       | Misma función interna, string descriptor |
| `g_LogDispatchFn`                 | Dispatcher central   | **Todas** las funciones llaman a esta    |
| [[RegisterDeviceOrReportAnomaly]] | Usuaria principal    | Tags 11, 16                              |
| [[WdiAllocateAdapter]]            | Usuaria              | Tags 25, 26                              |

---

## 2. Firma y Convención

```c
__int64 __fastcall LogRich(
    __int64          a1,     // rcx → ContextPtr
    unsigned __int16 a2,     // rdx → Tag (ETW event tag)
    __int64          a3,     // r8  → LogData (contexto de logging)
    int              a4,     // r9  → Primer dato extra
    ...);                    // stack → Segundo y tercer dato extra
```

**Retorna:** resultado de `g_LogDispatchFn`.

**Dirección original:** `0x14000F1C4`

**Convención:** Los primeros 4 argumentos van en registros
(RCX, RDX, R8, R9). Los datos extra adicionales (`...`) van por
el stack usando la convención variadic de x64.

---

## 3. Código Decompilado

```c
__int64 LogRich(__int64 a1, unsigned __int16 a2, __int64 a3, int a4, ...)
{
    int v5;         // [rsp+88h] — primer dato extra
    __int64 v6;     // [rsp+90h] — segundo dato extra (va_arg)
    __int64 va1;    // [rsp+98h] — tercer dato extra

    va_start(va, a4);
    va_start(va1, a4);
    v6 = va_arg(va1, __int64);
    v5 = a4;

    return g_LogDispatchFn(
        a1,     // ContextPtr
        43,     // EventType
        a3,     // LogData
        a2,     // Tag
        &v5,    // Desc0: puntero al 1er dato
        4,      // Size0: 4 bytes
        va,     // Desc1: puntero al 2do dato
        4,      // Size1: 4 bytes
        va1,    // Desc2: punceptor al 3er dato
        4,      // Size2: 4 bytes
        0       // Terminator
    );
}
```

---

## 4. Mapa de Control de Flujo

```mermaid
flowchart LR
    Start(["<b>LogRich</b><br/>(ctx, tag, data, x, y, z)"])
    Start --> Prep["<b>Preparar descriptores</b><br/>v5 = x (4B)<br/>va = y (4B)<br/>va1 = z (4B)"]
    Prep --> Dispatch["<b>g_LogDispatchFn</b><br/>EventType=43<br/>LogData, Tag<br/>3 descriptores (4B c/u)<br/>Terminator=0"]
    Dispatch --> End(["return result"])

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style Prep fill:#e8eaf6,stroke:#3949ab,color:#000
    style Dispatch fill:#fff9c4,stroke:#f9a825,stroke-width:2px,color:#000
    style End fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
```

---

## 5. Stack Frame

```
        ┌─────────────────────────┐
+020h   │ a4 (primer dato extra)  │  ← r9 guardado aquí
        ├─────────────────────────┤
+088h   │ v5 = a4 (copy local)    │  ← Desc0 → &v5
+090h   │ v6 = va_arg (2do dato)  │  ← Desc1 → va
+098h   │ va1 (3er dato)          │  ← Desc2 → va1
        ├─────────────────────────┤
-020h   │ Size0 = 4               │  ← 6to arg del dispatch
-018h   │ Terminator = 0          │  ← 11vo arg del dispatch
        ├─────────────────────────┤
        │ shadow space (0x20)     │
RSP     └─────────────────────────┘

Frame total: 0x48 bytes
```

---

## 6. Análisis de la Llamada al Dispatcher

### Los 11 argumentos de `g_LogDispatchFn`

| # | Registro | Valor | Significado |
|---|----------|-------|-------------|
| 1 | rcx | `a1` | ContextPtr |
| 2 | rdx | `43` (0x2B) | EventType |
| 3 | r8 | `a3` | LogData |
| 4 | r9 | `Tag` | ETW tag |
| 5 | stack | `&v5` | Descriptor 0: puntero |
| 6 | stack | `4` | Descriptor 0: tamaño |
| 7 | stack | `va` | Descriptor 1: puntero |
| 8 | stack | `4` | Descriptor 1: tamaño |
| 9 | stack | `va1` | Descriptor 2: puntero |
| 10 | stack | `4` | Descriptor 2: tamaño |
| 11 | stack | `0` | Terminator |

### El patrón de descriptores

```
[arg1] [arg2] [arg3] [arg4] [ptr_0, size_0] [ptr_1, size_1] [ptr_2, size_2] [0]
```

**[HECHO]** Patrón variadic de `(puntero, tamaño)` pares seguido
de un terminador `0`. Idéntico al formato de `EtwWriteWrapper`
pero con más flexibilidad en el número de datos.

---

## 7. Sistema de Logging Completo

### Comparación de las 4 funciones

| Función            | EventType | Descriptores            | Terminador | Descripción         |
| ------------------ | --------- | ----------------------- | ---------- | ------------------- |
| [[LogSimple]]      | `43`      | **0**                   | `0`        | Solo tag, sin datos |
| **[[LogRich]]**    | `43`      | **3** (x, y, z; 4B c/u) | `0`        | 3 datos extra       |
| [[LogEventNoName]] | `43`      | **1** (error, 4B)       | `0`        | Error code          |
| [[LogNamedEvent]]  | `43`      | **1** (string)          | `0`        | Nombre de evento    |

**[HECHO]** Todas usan EventType `43`. La variabilidad está solo
en los descriptores.

---

## 8. Tags ETW usados con LogRich

| Tag | Contexto                  | Datos extra                   | Función que llama                 | TipoBus min |
| --- | ------------------------- | ----------------------------- | --------------------------------- | ----------- |
| 11  | WdfDriverCreate FAIL      | wdfStatus, 32, wdfConfig.Size | [[RegisterDeviceOrReportAnomaly]] | >= 2        |
| 16  | NDIS version info         | ndisVersion, ndisMajor, minor | [[RegisterDeviceOrReportAnomaly]] | >= 4        |
| 25  | WDI version check         | wdiVersion, 65801             | [[WdiAllocateAdapter]]            | >= 4        |
| 26  | WDI < 1.1.9 warning       | wdiVersion, 65801             | [[WdiAllocateAdapter]]            | >= 3        |
| 59  | PsCreateSystemThread FAIL | NTSTATUS, —, —                | [[StartAdapterThread]]            | >= 2        |

### Ejemplo de datos por tag

```c
// Tag 11: WdfDriverCreate FAIL
LogRich(ctx, 11, &g_LogContext,
    (ULONG)wdfStatus,        // Desc0: código de error WDF
    32,                       // Desc1: Size del config
    wdfConfig.Size);          // Desc2: Size real

// Tag 16: NDIS version
LogRich(ctx, 16, &g_LogContext,
    ndisVersion,              // Desc0: versión cruda
    ndisMajor,                // Desc1: major (HIWORD)
    (USHORT)ndisVersion);     // Desc2: minor (LOWORD)

// Tag 25: WDI version
LogRich(ctx, 25, &g_LogContext,
    *(ULONG*)(a4 + 4),        // Desc0: WdiVersion del framework
    65801);                    // Desc1: WDI_VERSION_1_1_9
```

---

## 9. Uso del Variadic en x64 Windows

```c
// Convención x64 variadic:
// Los primeros 4 args van en RCX, RDX, R8, R9
// Los restantes van por stack desde [RSP+28h]
//
// LogRich(ctx, tag, data, x, y, z):
//   rcx = ctx
//   rdx = tag
//   r8  = data
//   r9  = x
//   [rsp+28h] = y   ← va_arg #1
//   [rsp+30h] = z   ← va_arg #2
```

> **[HECHO]** En el asm se ve:
> `mov [r11+20h], r9d` guarda `a4` (el primer dato extra que va
> en r9) en el stack, luego `va_start` y `va_arg` extraen los
> datos restantes del stack.

---

## 10. Globales Tocados

| Global                            | Operación   | Detalle                       |
| --------------------------------- | ----------- | ----------------------------- |
| `g_LogDispatchFn` (`0x140A7BB08`) | Read (call) | Dispatcher central de logging |

---

## 11. Hallazgos

| #   | Hallazgo                             | Tipo               | Detalle                                   |
| --- | ------------------------------------ | ------------------ | ----------------------------------------- |
| 1   | Mismo EventType que LogSimple (`43`) | **Consistencia**   | Solo cambia el número de descriptores     |
| 2   | 3 descriptores fijos (4B c/u)        | **Formato**        | Siempre 3 datos extra, nunca más ni menos |
| 3   | Patrón variadic `(ptr, size)`        | **Arquitectura**   | Idéntico a ETW data descriptors           |
| 4   | CFG indirect call                    | **Seguridad**      | `__guard_dispatch_icall_fptr`             |
| 5   | Los datos se copian al stack         | **Compiler**       | `v5 = a4` para tener dirección estable    |
| 6   | `int a4` + `...`                     | **Convención x64** | Primer extra en r9, restantes por stack   |
| 7   | Terminador `0` explícito             | **Formato**        | Marca fin de descriptores                 |

---

## 12. Preguntas

### ¿Por qué siempre 3 descriptores y no variable?

**[HIPÓTESIS]** El dispatch acepta hasta 3 descriptores
(`Desc0, Desc1, Desc2`). `LogRich` siempre los usa todos.
Las otras funciones usan menos. Es un formato fijo de 3 slots.

### ¿Qué significan los datos extra en cada tag?

**[HECHO]** Varían por contexto:

| Tag | Dato 0               | Dato 1            | Dato 2    |
| --- | -------------------- | ----------------- | --------- |
| 11  | Error code WDF       | Size config (32)  | Size real |
| 16  | Versión NDIS cruda   | Major             | Minor     |
| 25  | WdiVersion framework | WDI_VERSION_1_1_9 | —         |

El significado es específico del contexto de cada llamada.

### ¿Se puede llamar con menos de 3 datos?

**[HIPÓTESIS]** Técnicamente sí (los args variadic podrían
ser parciales), pero en este driver siempre se llaman con los 3.
Para menos datos se usa [[LogSimple]] o [[LogEventNoName]].

---

## 13. Funciones Vinculadas

| Función                           | Dirección       | Relación            | Documentada en                    |
| --------------------------------- | --------------- | ------------------- | --------------------------------- |
| `g_LogDispatchFn`                 | `0x140A7BB08`   | Dispatcher central  | (data)                            |
| [[LogSimple]]                     | `sub_1400023C4` | Versión sin extras  | [[LogSimple]]                     |
| [[LogEventNoName]]                | `sub_1400023EC` | Versión con 1 error | [[LogEventNoName]]                |
| [[LogNamedEvent]]                 | `sub_14000F464` | Versión con string  | [[LogNamedEvent]]                 |
| [[RegisterDeviceOrReportAnomaly]] | `sub_140040950` | Usuaria principal   | [[RegisterDeviceOrReportAnomaly]] |
| [[WdiAllocateAdapter]]            | `sub_140055FF0` | Usuaria             | [[WdiAllocateAdapter]]            |
| [[StartAdapterThread]]            | `sub_14047B3F8` | Usuaria (tag 59)    | [[Sistema de Threading]]          |

---

*Última actualización: análisis completo basado en desensamblado binario
(x64, IDA Free decompiler + asm verification). Todas las afirmaciones
marcadas [HECHO] están verificadas contra el código máquina.*