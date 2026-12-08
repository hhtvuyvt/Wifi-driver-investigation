---
tags: [driver, realtek, function, logging, etw, kernel, windows]
aliases: [LogNamedEvent, sub_14000F464]
status: complete
confidence: high
---
# LogNamedEvent

Wrapper del sistema de logging que envía un evento ETW con un
**string de nombre** como descriptor de datos a través del
dispatcher central `g_LogDispatchFn`. Calcula el tamaño del string
incluyendo el null terminator. Se usa para identificar eventos con
nombres legibles como `"OS_driver_init"` o `"N6PciWdiAllocateAdapter"`.

> **[HECHO]** `LogNamedEvent` usa el **mismo EventType `43`** que
> las otras funciones de logging. La diferencia es que adjunta un
> **string** (puntero + longitud) en vez de datos numéricos.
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
>
> LogNamedEvent(ctx, tag, data, name):     ← ESTA FUNCIÓN
>     g_LogDispatchFn(ctx, 43, data, tag, name, strlen(name)+1, 0)
> ```

---

## 1. Relación con otras funciones

| Función | Rol | Relación |
|---------|-----|----------|
| [[LogSimple]] | Log sin datos extra | Misma función interna, 0 descriptores |
| [[LogRich]] | Log con 3 datos extra | Misma función interna, 3 descriptores |
| [[LogEventNoName]] | Log con error code | Misma función interna, 1 descriptor numérico |
| `g_LogDispatchFn` | Dispatcher central | **Todas** las funciones llaman a esta |
| [[InitNamedQueue]] | Usuaria | Tag 24 |
| [[NdisSetupCallbacks]] | Usuaria | Tags 90, 91 |
| [[StartAdapterThread]] | Usuaria | Tags 56, 57, 58 |
| [[WdiAllocateAdapter]] | Usuaria | Tag 34 |

---

## 2. Firma y Convención

```c
__int64 __fastcall LogNamedEvent(
    __int64          a1,    // rcx → ContextPtr
    unsigned __int16 a2,    // rdx → Tag (ETW event tag)
    __int64          a3,    // r8  → LogData (contexto de logging)
    const char      *a4);   // r9  → Name (string del evento)
```

**Retorna:** resultado de `g_LogDispatchFn`.

**Dirección original:** `0x14000F464`

**Convención x64:** 4 argumentos en registros (RCX, RDX, R8, R9).
Sin variadic — igual que [[LogEventNoName]].

---

## 3. Código Decompilado

```c
__int64 LogNamedEvent(
    __int64 a1,                 // ContextPtr
    unsigned __int16 a2,        // Tag
    __int64 a3,                 // LogData
    const char *a4)             // Name
{
    __int64 length;

    if (a4 != NULL) {
        // Calcular strlen manualmente [HECHO]
        __int64 i = -1;
        do
            ++i;
        while (a4[i] != 0);
        length = i + 1;         // incluir null terminator
    }
    else {
        length = 5;             // "NULL" + null = 5
    }

    // Si el nombre es NULL, usar "NULL" [HECHO]
    const char *safeName = (a4 != NULL) ? a4 : "NULL";

    return g_LogDispatchFn(
        a1,         // ContextPtr
        43,         // EventType (0x2B)
        a3,         // LogData
        a2,         // Tag
        safeName,   // Desc0: puntero al string
        length,     // Size0: longitud + null terminator
        0           // Terminator
    );
}
```

---

## 4. Mapa de Control de Flujo

```mermaid
flowchart TD
    Start(["<b>LogNamedEvent</b><br/>(ctx, tag, data, name)"])

    Start --> CheckNull{"name != NULL?"}

    CheckNull -->|"SÍ"| Strlen["<b>Calcular strlen</b><br/>i = -1<br/>do i++ while name[i] != 0<br/>length = i + 1"]

    CheckNull -->|"NO"| Default["length = 5<br/>safeName = 'NULL'"]

    Strlen --> SafeName["safeName = name"]

    SafeName --> Dispatch
    Default --> Dispatch

    Dispatch["<b>g_LogDispatchFn</b><br/>EventType=43<br/>LogData, Tag<br/>1 descriptor (string, length)<br/>Terminator=0"]

    Dispatch --> End(["return result"])

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style CheckNull fill:#fff9c4,stroke:#f9a825,stroke-width:2px,color:#000
    style Strlen fill:#e8eaf6,stroke:#3949ab,color:#000
    style Default fill:#ffebee,stroke:#c62828,color:#000
    style Dispatch fill:#fff9c4,stroke:#f9a825,stroke-width:2px,color:#000
    style End fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
```

---

## 5. El cálculo de longitud del string

### Loop manual de `strlen`

```c
__int64 i = -1;
do
    ++i;
while (a4[i] != 0);
length = i + 1;
```

**Asm equivalente:**

```x64asm
mov     r10, -1                 ; i = -1
loop:
    inc     r10                  ; i++
    cmp     byte ptr [a4 + r10], 0
    jne     loop                 ; hasta encontrar null
    lea     v6, [r10 + 1]        ; length = i + 1
```

> **[HECHO]** Es un `strlen` compilado inline. El `+1` al final
> incluye el null terminator en el tamaño. El resultado es
> `strlen(a4) + 1`.
>
> **[HECHO]** El `do-while` con `i = -1` asegura que el primer
> `++i` ponga `i = 0` antes del primer check — así cubre strings
> vacíos correctamente.

### Manejo de string NULL

| Input `a4` | `safeName` | `length` | Significado |
|------------|-----------|----------|-------------|
| `"hello"` | `"hello"` | 6 | strlen + 1 |
| `""` (vacío) | `""` | 1 | Solo null terminator |
| `NULL` | `"NULL"` | 5 | Fallback: literal "NULL" |

> **[HECHO]** Si el nombre es `NULL`, se usa el literal `"NULL"`
> con longitud 5 (4 caracteres + null terminator). Esto evita
> un crash por null pointer en el dispatcher.

---

## 6. Análisis de la Llamada al Dispatcher

### Los 7 argumentos de `g_LogDispatchFn`

| # | Registro | Valor | Significado |
|---|----------|-------|-------------|
| 1 | rcx | `a1` | ContextPtr |
| 2 | rdx | `43` (0x2B) | EventType |
| 3 | r8 | `a3` | LogData |
| 4 | r9 | `Tag` | ETW tag |
| 5 | stack | `safeName` | Descriptor 0: puntero al string |
| 6 | stack | `length` | Descriptor 0: tamaño (con null) |
| 7 | stack | `0` | Terminator |

**[HECHO]** Mismo número de argumentos que [[LogEventNoName]]
(7 args = 1 descriptor). La diferencia es que el descriptor es un
**string variable** en vez de un entero fijo de 4 bytes.

---

## 7. Sistema de Logging Completo

### Comparación de las 4 funciones

| Función | EventType | Descriptor 0 | Terminator | Uso |
|---------|-----------|-------------|------------|-----|
| [[LogSimple]] | `43` | *(ninguno)* | `0` | Info simple |
| [[LogEventNoName]] | `43` | error code (4B) | `0` | Errores |
| [[LogRich]] | `43` | x(4B), y(4B), z(4B) | `0` | Info con datos |
| **[[LogNamedEvent]]** | `43` | **string (variable)** | `0` | **Eventos nombrados** |

### Patrón unificado

```
g_LogDispatchFn(ContextPtr, 43, LogData, Tag, [descriptors...], 0)

LogSimple:        → (                        0)
LogEventNoName:   → (&error, 4,              0)
LogRich:          → (&x, 4, &y, 4, &z, 4,    0)
LogNamedEvent:    → (name, strlen+1,         0)
```

---

## 8. Tags ETW usados con LogNamedEvent

| Tag | String | Contexto | Función que llama | Flag check |
|-----|--------|----------|-------------------|------------|
| 24 | `queue->Name` | InitNamedQueue success | [[InitNamedQueue]] | `0x40000000` |
| 34 | `"N6PciWdiAllocateAdapter"` | PCI validation fail | [[WdiAllocateAdapter]] | `0x2` |
| 50 | `thread->Name` | Thread alloc fail | [[CreateAdapterThread]] | `0x1` |
| 56 | `thread->Name` | Thread skip | [[StartAdapterThread]] | `0x400` |
| 57 | `thread->Name` | Thread already running | [[StartAdapterThread]] | `0x400` |
| 58 | `thread->Name` | Thread timeout | [[StartAdapterThread]] | `0x400` |
| 90 | `"OS_driver_init"` | Fase inicio | [[NdisSetupCallbacks]] | `0x40000000` |
| 91 | `"OS_driver_init"` | Fase fin | [[NdisSetupCallbacks]] | `0x40000000` |

### Ejemplos de strings

```c
// Tag 24: InitNamedQueue — nombre de la cola
LogNamedEvent(ctx, 24, &unk_140594AF8, queue->Name);
// name = "nicq", "os_mem_q", "wiidleq", "wisysq",
//        "tmridleq", "tmrsysq", "gthread_q", "tcb_traceq"

// Tag 34: PCI error — nombre del handler
LogNamedEvent(ctx, 34, &g_LogContext, "N6PciWdiAllocateAdapter");
// name = "N6PciWdiAllocateAdapter" (literal)

// Tag 50: Thread alloc — nombre del thread
LogNamedEvent(ctx, 50, &unk_140594A70, a4);
// name = "RxHandleInterruptThread", "InterruptThread",
//        "TaskThread", "PropertyThread"

// Tags 90/91: Fases — nombre de la fase
LogNamedEvent(ctx, 90, &g_LogContextPhase, "OS_driver_init");
// name = "OS_driver_init" (literal)
```

---

## 9. Flags de Logging por Tag

**[HECHO]** Diferentes tags usan diferentes flags de verificación:

| Flag | Bit | Tags | Funciones |
|------|-----|------|-----------|
| `0x1` | 0 | 50 | `LogNamedEvent` |
| `0x2` | 1 | 34 | `LogNamedEvent` |
| `0x400` | 10 | 56, 57, 58 | `LogNamedEvent` |
| `0x40000000` | 30 | 24, 90, 91 | `LogNamedEvent` |

> **[HECHO]** `LogNamedEvent` es la única función de logging que
> se usa con los 4 flags diferentes. Las demás usan solo `0x2`.
> Esto sugiere que los eventos nombrados son más granulares y se
> controlan independientemente.

---

## 10. Globales Tocados

| Global | Operación | Detalle |
|--------|-----------|---------|
| `g_LogDispatchFn` (`0x140A7BB08`) | Read (call) | Dispatcher central de logging |

---

## 11. Hallazgos

| # | Hallazgo | Tipo | Detalle |
|---|----------|------|---------|
| 1 | `strlen` compilado inline | **Compiler** | Loop `do-while` manual, no llama a `strlen` |
| 2 | Tamaño incluye null terminator | **Formato** | `length = strlen(a4) + 1` |
| 3 | Fallback `"NULL"` para puntero nulo | **Defensivo** | Evita crash, length = 5 |
| 4 | Descriptor es string variable | **Formato** | A diferencia de los ints fijos de LogRich |
| 5 | Mismo EventType `43` | **Consistencia** | Idéntico a las otras 3 funciones |
| 6 | 4 flags de logging diferentes | **Granularidad** | Única función con todos los flags |
| 7 | Strings son nombres de recursos | **Semántica** | Colas, threads, fases, handlers |
| 8 | `do-while` con `i = -1` | **Idiomático** | Maneja strings vacíos correctamente |

---

## 12. Preguntas

### ¿Por qué calcula strlen manualmente en vez de llamar a `strlen`?

**[HECHO]** El compilador inlinea `strlen` automáticamente cuando
se usa en una función simple. MSVC genera el loop directamente
en vez de generar un `call strlen`. Es optimización estándar.

### ¿Qué hace el dispatcher con el string?

**[HIPÓTESIS alta]** Probablemente lo pasa como `UserData` a
`EtwWrite`, o lo incluye en el evento ETW como campo de string.
El formato `(puntero, tamaño)` es compatible con
`EVENT_DATA_DESCRIPTOR` de ETW.

### ¿Por qué los nombres de queues y threads van en tags diferentes?

**[HECHO]** Cada tag identifica un **tipo de evento** diferente:
- Tag 24 = init de cola
- Tags 56-58 = operaciones de threads
- Tags 90-91 = fases de inicialización

El string adjunto identifica **cuál** cola, thread, o fase.

---

## 13. Renombrados en IDA

| Nombre | Dirección | Estado |
|--------|-----------|--------|
| `LogNamedEvent` | `0x14000F464` | ✅ Ya renombrado |
| `g_LogDispatchFn` | `0x140A7BB08` | ✅ Ya renombrado |

---

## 14. Funciones Vinculadas

| Función                | Dirección       | Relación              | Documentada en           |
| ---------------------- | --------------- | --------------------- | ------------------------ |
| `g_LogDispatchFn`      | `0x140A7BB08`   | Dispatcher central    | (data)                   |
| [[LogSimple]]          | `sub_1400023C4` | Versión sin datos     | [[LogSimple]]            |
| [[LogRich]]            | `sub_14000F1C4` | Versión con 3 extras  | [[LogRich]]              |
| [[LogEventNoName]]     | `sub_1400023EC` | Versión con error     | [[LogEventNoName]]       |
| [[InitNamedQueue]]     | `sub_14047E524` | Usuaria (tag 24)      | [[InitNamedQueue]]       |
| [[NdisSetupCallbacks]] | `sub_14047DF28` | Usuaria (tags 90, 91) | [[NdisSetupCallbacks]]   |
| [[StartAdapterThread]] | `sub_14047B3F8` | Usuaria (tags 56-58)  | [[Sistema de Threading]] |
| [[WdiAllocateAdapter]] | `sub_140055FF0` | Usuaria (tag 34)      | [[WdiAllocateAdapter]]   |

---

*Última actualización: análisis completo basado en desensamblado binario
(x64, IDA Free decompiler). Todas las afirmaciones marcadas [HECHO]
están verificadas contra el código máquina.*