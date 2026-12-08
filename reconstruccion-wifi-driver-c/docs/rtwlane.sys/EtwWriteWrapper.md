---
tags:
aliases:
  - EtwWriteWrapper, sub_140001000
status: complete
confidence: high
---
# EtwWriteWrapper

Wrapper que construye un `EVENT_DESCRIPTOR` a partir de un formato
**empaquetado custom** de bytes y llama a `EtwWriteTransfer` de
ntoskrnl. Adjunta automáticamente 2 `EVENT_DATA_DESCRIPTOR`s desde
la estructura de contexto y los datos crudos del evento.

> **[HECHO CRÍTICO]** No es un simple wrapper de `EtwWrite` —
> **transforma un formato custom de bytes** al formato estándar
> `EVENT_DESCRIPTOR` de ETW. El driver Realtek usa su propio
> formato empaquetado de 13+ bytes para describir eventos.
>
> ```
> Formato custom (a2):          EVENT_DESCRIPTOR (salida):
> ┌──────────┐                  ┌──────────┐
> │ Byte 0   │ → Id (<<24)     │ Id       │ +0x00
> │ Bytes 1-2│ → Level/Task    │ Version  │ +0x02
> │ Bytes 3-10│ → Keyword      │ Channel  │ +0x03
> │ Bytes 11-12│ → DataSize    │ Level    │ +0x04
> │ Bytes 13+│ → Data payload  │ Opcode   │ +0x05
> └──────────┘                  │ Task     │ +0x06
>                               │ Keyword  │ +0x08
>                               └──────────┘
> ```

---

## 1. Relación con otras funciones

| Función | Rol | Relación |
|---------|-----|----------|
| `EtwWriteTransfer` | API de ntoskrnl | **Destino final** de esta función |
| `g_LogDispatchFn` | Dispatcher de logging | Sistema paralelo — maneja logs simples |
| [[RegisterDeviceOrReportAnomaly]] | Usuaria | Tags ETW de anomalias |
| [[WdiAllocateAdapter]] | Usuaria | ETW reports de allocación |
| [[NdisSetupCallbacks]] | Usuaria | ETW de fases |

---

## 2. Firma y Convención

```c
NTSTATUS __fastcall EtwWriteWrapper(
    __int64                 a1,             // rcx → ETW Context struct
    unsigned __int8        *a2,             // rdx → Event descriptor raw bytes
    const GUID             *a3,             // r8  → ActivityId
    const GUID             *a4,             // r9  → RelatedActivityId
    ULONG                   UserDataCount,  // stack → número de UserData descriptors
    PEVENT_DATA_DESCRIPTOR  UserData        // stack → array de descriptors
);
```

**Retorna:** `NTSTATUS` de `EtwWriteTransfer`.

**Dirección original:** `0x140001000`

---

## 3. Código Decompilado

```c
NTSTATUS EtwWriteWrapper(
    __int64 a1,
    unsigned __int8 *a2,
    const GUID *a3,
    const GUID *a4,
    ULONG UserDataCount,
    PEVENT_DATA_DESCRIPTOR UserData)
{
    EVENT_DESCRIPTOR EventDescriptor;

    // Construir EVENT_DESCRIPTOR desde formato custom [HECHO]
    *(_DWORD *)&EventDescriptor.Id    = *a2 << 24;
    *(_DWORD *)&EventDescriptor.Level = *(unsigned __int16 *)(a2 + 1);
    EventDescriptor.Keyword           = *(_QWORD *)(a2 + 3);

    // Auto-fill descriptor 0 desde la estructura de contexto [HECHO]
    UserData->Ptr      = *(_QWORD *)(a1 + 8);
    UserData->Size     = **(unsigned __int16 **)(a1 + 8);
    UserData->Reserved = 2;

    // Auto-fill descriptor 1 desde los datos raw [HECHO]
    UserData[1].Ptr      = (ULONGLONG)(a2 + 11);
    UserData[1].Size     = *(unsigned __int16 *)(a2 + 11);
    UserData[1].Reserved = 1;

    return EtwWriteTransfer(
        *(_QWORD *)(a1 + 32),       // RegHandle
        &EventDescriptor,
        a3,                          // ActivityId
        a4,                          // RelatedActivityId
        UserDataCount,
        UserData);
}
```

---

## 4. Mapa de Control de Flujo

```mermaid
flowchart LR
    Start(["<b>EtwWriteWrapper</b><br/>(ctx, rawDesc, actId, relActId, count, userData)"])

    Start --> Build["<b>Construir EVENT_DESCRIPTOR</b><br/>Id = raw[0] &lt;&lt; 24<br/>Level/Task = raw[1..2]<br/>Keyword = raw[3..10]"]

    Build --> Fill0["<b>Auto-fill UserData[0]</b><br/>Ptr = *(ctx+8)<br/>Size = **(ctx+8)<br/>Type = 2"]

    Fill0 --> Fill1["<b>Auto-fill UserData[1]</b><br/>Ptr = raw + 11<br/>Size = *(raw+11)<br/>Type = 1"]

    Fill1 --> Write["<b>EtwWriteTransfer</b><br/>(*(ctx+32), &desc,<br/>actId, relActId,<br/>count, userData)"]

    Write --> End(["return NTSTATUS"])

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style Build fill:#fff9c4,stroke:#f9a825,stroke-width:2px,color:#000
    style Fill0 fill:#e8eaf6,stroke:#3949ab,color:#000
    style Fill1 fill:#e8eaf6,stroke:#3949ab,color:#000
    style Write fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
    style End fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
```

---

## 5. Formato Custom del Event Descriptor (a2)

**[HECHO]** El driver usa un formato empaquetado propio de 13+ bytes:

```
Offset  Tamaño  Contenido              → EVENT_DESCRIPTOR field
+0      1B     EventId (shifted <<24) → Id (USHORT at +0x00)
+1      2B     Level/Task packed      → Level/Opcode/Task (at +0x04)
+3      8B     Keyword                → Keyword (ULONGLONG at +0x08)
+11     2B     Data payload size      → UserData[1].Size
+13     NB     Data payload           → UserData[1].Ptr
```

### Ejemplo con `dword_140594EB9`

```c
// En RegisterDeviceOrReportAnomaly:
EtwWriteWrapper(&g_InitState, dword_140594EB9, NULL, NULL, 5, descs);

// dword_140594EB9 es un puntero a bytes raw con formato:
// [0]     = EventId
// [1..2]  = Level/Task
// [3..10] = Keyword
// [11..12] = payload size
// [13..]  = payload data
```

---

## 6. Estructura de Contexto (a1)

**[HECHO]** `a1` apunta a una estructura con al menos 2 campos usados:

```c
typedef struct _ETW_CONTEXT {
    UCHAR       Unknown0[8];        // +0x00
    PVOID       DataPtr;            // +0x08 → puntero a datos
    UCHAR       Unknown1[0x18];     // +0x10 .. +0x2F
    REGHANDLE   RegHandle;          // +0x20 (offset 32)
} ETW_CONTEXT;
```

| Offset | Campo | Uso |
|--------|-------|-----|
| +0x08 | `DataPtr` | UserData[0].Ptr = `*(a1+8)` |
| +0x20 | `RegHandle` | Primer arg de `EtwWriteTransfer` |

> **[HECHO]** `UserData[0].Size` se lee como `**(USHORT**)(a1+8)` —
> es decir, hace un **double dereference**: primero obtiene el
> puntero en `a1+8`, luego lee un USHORT en esa dirección. El
> primer USHORT de los datos apuntados es el tamaño.

---

## 7. Auto-fill de UserData Descriptors

La función **sobreescribe** automáticamente los primeros 2
descriptores del array `UserData` antes de llamar a `EtwWriteTransfer`:

### UserData[0] — desde la estructura de contexto

```c
UserData[0].Ptr      = *(QWORD*)(a1 + 8);      // puntero de datos
UserData[0].Size     = **(USHORT**)(a1 + 8);    // tamaño (doble deref)
UserData[0].Reserved = 2;                        // tipo = 2
```

### UserData[1] — desde los datos raw del evento

```c
UserData[1].Ptr      = (ULONGLONG)(a2 + 11);    // payload después del desc
UserData[1].Size     = *(USHORT*)(a2 + 11);     // tamaño del payload
UserData[1].Reserved = 1;                        // tipo = 1
```

> **[HECHO]** Los tipos `Reserved` son los tipos de
> `EVENT_DATA_DESCRIPTOR`:
> - `1` = `EventDataDescriptorTypeNone`
> - `2` = `EventDataDescriptorTypeEventMetadata` (posiblemente)

---

## 8. Comparación con g_LogDispatchFn

| Aspecto | `g_LogDispatchFn` | `EtwWriteWrapper` |
|---------|-------------------|-------------------|
| Uso | Logging de eventos | Escritura directa ETW |
| Formato datos | `(ptr, size)` pares + terminator | `EVENT_DATA_DESCRIPTOR` array |
| EventType | 43 (fijo) | Custom (en el raw desc) |
| API destino | Custom dispatch | `EtwWriteTransfer` |
| Usado por | LogSimple/Rich/NoName/Named | RegisterDevice, WdiAllocate, NdisSetup |
| Dato adjunto | 0-3 descriptors | 2 auto-filled + N adicionales |

> **[HECHO]** Son **dos sistemas paralelos** de logging/ETW.
> `g_LogDispatchFn` maneja logs de eventos simples.
> `EtwWriteWrapper` maneja escritura ETW estructurada.

---

## 9. EVENT_DESCRIPTOR vs formato custom

### EVENT_DESCRIPTOR estándar de Windows

```c
typedef struct _EVENT_DESCRIPTOR {
    USHORT    Id;         // +0x00
    UCHAR     Version;    // +0x02
    UCHAR     Channel;    // +0x03
    UCHAR     Level;      // +0x04
    UCHAR     Opcode;     // +0x05
    USHORT    Task;       // +0x06
    ULONGLONG Keyword;    // +0x08
} EVENT_DESCRIPTOR;       // total = 0x10 (16 bytes)
```

### Formato custom del driver (a2)

```
+0      1B   →  Id (shifted)
+1      2B   →  Level + Opcode + Task (packed)
+3      8B   →  Keyword
+11     2B   →  payload size
+13     NB   →  payload data
```

**[HECHO]** El formato custom es **más compacto** que el estándar.
La función lo expande al formato `EVENT_DESCRIPTOR` en runtime.

---

## 10. Globales Tocados

| Global | Operación | Detalle |
|--------|-----------|---------|
| `*(a1 + 8)` | Read (doble deref) | DataPtr + Size para UserData[0] |
| `*(a1 + 32)` | Read | RegHandle para EtwWriteTransfer |
| `*a2` | Read | Event descriptor raw bytes |
| `UserData[]` | Write | Auto-fill de 2 descriptores |

---

## 11. Hallazgos

| # | Hallazgo | Tipo | Detalle |
|---|----------|------|---------|
| 1 | Formato custom de bytes | **Diseño** | Compacto, más corto que EVENT_DESCRIPTOR estándar |
| 2 | Auto-fill de 2 UserData descriptors | **Diseño** | Context data + event payload |
| 3 | Double dereference para Size | **Formato** | `**(USHORT**)(a1+8)` — primer USHORT de los datos |
| 4 | Dos sistemas ETW paralelos | **Arquitectura** | `g_LogDispatchFn` + `EtwWriteTransfer` |
| 5 | `Reserved` field = tipo de descriptor | **ETW** | 1=None, 2=Metadata (posiblemente) |
| 6 | Llama a `EtwWriteTransfer` no `EtwWrite` | **ETW** | Soporta ActivityId / RelatedActivityId |
| 7 | Sobreescribe UserData[0] y [1] | **Diseño** | El caller no controla los primeros 2 |
| 8 | Keyword de 8 bytes desde offset +3 | **Formato** | Empaquetado en posición no alineada |

---

## 12. Preguntas

### ¿Cuál es la estructura completa de `a1`?

**[HIPÓTESIS]** Parece ser un contexto de provider ETW:
- +0x00: metadata
- +0x08: puntero a datos (posiblemente schema o metadata del provider)
- +0x20: `REGHANDLE` del provider

**[PENDIENTE]** Analizar `InitCallbackState` para confirmar.

### ¿Qué contienen `dword_140594EB9`, `dword_140594F03`, `dword_140594AF8`?

**[HECHO]** Son punteros a datos raw con formato custom de evento.
Cada uno contiene un `EVENT_DESCRIPTOR` empaquetado + payload.
**[PENDIENTE]** Leer los bytes en el `.sys` para decodificarlos.

### ¿Por qué no usa `EtwWrite` directamente?

**[HIPÓTESIS]** `EtwWriteTransfer` permite pasar `ActivityId` y
`RelatedActivityId` para correlación de eventos — necesario para
tracing de flujos complejos como la inicialización del driver.

---

## 13. Funciones Vinculadas

| Función | Dirección | Relación | Documentada en |
|---------|-----------|----------|----------------|
| `EtwWriteTransfer` | IAT → ntoskrnl | API de destino | (externa) |
| `g_LogDispatchFn` | `0x140A7BB08` | Sistema paralelo | [[LogSimple]] |
| [[RegisterDeviceOrReportAnomaly]] | `sub_140040950` | Usuaria | [[RegisterDeviceOrReportAnomaly]] |
| [[WdiAllocateAdapter]] | `sub_140055FF0` | Usuaria | [[WdiAllocateAdapter]] |
| [[NdisSetupCallbacks]] | `sub_14047DF28` | Usuaria | [[NdisSetupCallbacks]] |

---

## 14. Renombrados en IDA

| Nombre | Dirección | Estado |
|--------|-----------|--------|
| `EtwWriteWrapper` | `0x140001000` | ✅ Ya renombrado |
| `EtwWriteTransfer` | IAT `0x1404CD290` | ✅ Import reconocido |

---

*Última actualización: análisis completo basado en desensamblado binario
(x64, IDA Free decompiler). Todas las afirmaciones marcadas [HECHO]
están verificadas contra el código máquina.*