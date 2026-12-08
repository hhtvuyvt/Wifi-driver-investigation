---
tags:
aliases:
  - NdisSetupCallbacks, sub_14047DF28
status: complete
confidence: high
---
# NdisSetupCallbacks

Inicializa la infraestructura de colas de trabajo y subsistemas internos
del driver Realtek WiFi después del registro NDIS. **No configura callbacks
NDIS** — el nombre es engañoso. Los callbacks NDIS reales se registran
dentro de `RtwRegisterMiniportWrapper` (`sub_14004B84C`).

> **Nota sobre el nombre:** A pesar de llamarse "NdisSetupCallbacks",
> esta función no llena ningún `NDIS_MINIPORT_DRIVER_CHARACTERISTICS`.
> Lo que hace es inicializar 6 colas de trabajo nombradas, 3 subsistemas
> con spinlock, y un sistema de trazas. El nombre correcto sería
> `InitWorkQueues` o `InitPostNdisInfrastructure`.

---

## 1. Firma y Convención

```c
__int64 __fastcall NdisSetupCallbacks(
    __int64 a1,       // rcx → DriverObject
    void *a2          // rdx → NdisMiniportDriverHandle
);
```

**Retorna:** resultado de `PostQueueInit()` (`sub_140048C14`).

---

## 2. Mapa de Control de Flujo

```mermaid
flowchart TD
    Start(["<b>NdisSetupCallbacks</b><br/>(DriverObject, NdisHandle)"])
    Start --> Log90{"Flags<br/>& 0x40000000?"}
    Log90 -->|"SÍ"| Tag90["<b>LogNamedEvent(90)</b><br/>'OS_driver_init'"]
    Log90 -->|"NO"| Save
    Tag90 --> Save

    Save["<b>Guardar handles</b><br/>NdisObjectHandle = NdisHandle<br/>g_DriverObject2 = DriverObject"]

    Save --> Q1["<b>InitNamedQueue</b><br/>(&g_NicQueue, 'nicq')<br/><i>cola NIC</i>"]
    Q1 --> Mem["<b>InitMemoryQueue</b><br/>'os_mem_q'<br/><i>spinlock + zero fields</i>"]
    Mem --> Wifi["<b>InitWifiQueues</b><br/>'wiidleq' + 'wisysq'<br/><i>spinlock + flag</i>"]
    Wifi --> Timer["<b>InitTimerQueues</b><br/>'tmridleq' + 'tmrsysq'<br/><i>spinlock + flag + counter</i>"]
    Timer --> Q2["<b>InitNamedQueue</b><br/>(&g_GlobalThreadQueue, 'gthread_q')<br/><i>cola global de hilos</i>"]
    Q2 --> Post["<b>PostQueueInit</b><br/>(sub_140048C14)"]

    Post --> T1["InitNamedQueue('tcb_traceq')"]
    T1 --> T2["sub_1401D9E6C()<br/><i>[PENDIENTE]</i>"]
    T2 --> T3["sub_140483134()<br/><i>[PENDIENTE]</i>"]
    T3 --> T4["sub_1401680BC()<br/><i>[PENDIENTE]</i>"]
    T4 --> T5["sub_1401663F8()<br/><i>[PENDIENTE]</i>"]
    T5 --> T6["sub_140168DE8()<br/><i>[PENDIENTE]</i>"]

    T6 --> Log91{"Flags<br/>& 0x40000000?"}
    Log91 -->|"SÍ"| Tag91["<b>LogNamedEvent(91)</b><br/>'OS_driver_init'"]
    Log91 -->|"NO"| End
    Tag91 --> End

    End(["return"])

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style End fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
    style Tag90 fill:#f3e5f5,stroke:#6a1b9a,color:#000
    style Tag91 fill:#f3e5f5,stroke:#6a1b9a,color:#000
    style T2 fill:#fff9c4,stroke:#f9a825,color:#000
    style T3 fill:#fff9c4,stroke:#f9a825,color:#000
    style T4 fill:#fff9c4,stroke:#f9a825,color:#000
    style T5 fill:#fff9c4,stroke:#f9a825,color:#000
    style T6 fill:#fff9c4,stroke:#f9a825,color:#000
```

---

## 3. Bloques de Código

### 3.1 Logging de fases (tags 90 y 91)

```c
if (IsListEmpty(&g_WdfDeviceObject)
    && TipoBus >= 4
    && (Flags & 0x40000000))        // [HECHO] bit 30
{
    LogNamedEvent(ContextPtr, 90, &g_LogContextPhase, "OS_driver_init");
}
```

> **[HECHO]** Bit 30 (`0x40000000`) es un flag de tracing **diferente**
> al bit 1 (`0x2`) usado por LogSimple/LogRich/LogEventNoName.
>
> | Bit | Máscara | Funciones | Propósito |
> |-----|---------|-----------|-----------|
> | Bit 1 | `0x2` | LogSimple, LogRich, LogEventNoName | Logging general |
> | Bit 30 | `0x40000000` | LogNamedEvent | Tracing de fases |

### 3.2 Guardado de handles

```c
NdisObjectHandle = a2;              // NdisMiniportDriverHandle
g_DriverObject2 = a1;               // DriverObject (2da copia global)
```

> **[HECHO]** Tres copias globales del DriverObject:
> `g_DriverObject_Backup` (DriverEntry), `g_DriverObject` (RDAR),
> `g_DriverObject2` (esta función). Tres subsistemas independientes.

### 3.3 Cola NIC

```c
InitNamedQueue(&g_NicQueue, "nicq");
```

> **[HECHO]** Primera cola de trabajo. `"nicq"` = NIC queue.

### 3.4 InitMemoryQueue (`sub_14047F4A8`)

```c
void InitMemoryQueue()
{
    InitNamedQueue(&g_MemoryQueue, "os_mem_q");
    KeInitializeSpinLock(&g_MemoryQueueLock);

    // Zero de campos de gestión de memoria (~0xC0 bytes)
    g_MemState = 0;
    // ... campos de estadísticas/contadores ...
}
```

> **[HECHO]** Subsistema de gestión de memoria. Cola `"os_mem_q"`
> + spinlock + zero de campos de estadísticas.

### 3.5 InitWifiQueues (`sub_14048099C`)

```c
void InitWifiQueues()
{
    KeInitializeSpinLock(&g_WifiStateLock);
    KIRQL oldIrql = KeAcquireSpinLockRaiseToDpc(&g_WifiStateLock);
    g_WifiActiveFlag = 0;
    g_WifiSavedIrql = oldIrql;
    KeReleaseSpinLock(&g_WifiStateLock, oldIrql);

    InitNamedQueue(&g_WifiIdleQueue, "wiidleq");
    InitNamedQueue(&g_WifiSystemQueue, "wisysq");
}
```

> **[HECHO]** Subsistema WiFi. Dos colas: idle (`"wiidleq"`) y
> sistema (`"wisysq"`). Flag protegido por spinlock.

### 3.6 InitTimerQueues (`sub_1404801E4`)

```c
void InitTimerQueues()
{
    KeInitializeSpinLock(&g_TimerStateLock);
    KIRQL oldIrql = KeAcquireSpinLockRaiseToDpc(&g_TimerStateLock);
    g_TimerActiveCount = 0;
    g_TimerSavedIrql = oldIrql;
    g_TimerActiveFlag = 0;
    KeReleaseSpinLock(&g_TimerStateLock, oldIrql);

    InitNamedQueue(&g_TimerIdleQueue, "tmridleq");
    InitNamedQueue(&g_TimerSystemQueue, "tmrsysq");
}
```

> **[HECHO]** Subsistema Timer. Mismo patrón que WiFi: dos colas
> (idle + sistema), spinlock, flag + contador.

### 3.7 Cola global de hilos

```c
InitNamedQueue(&g_GlobalThreadQueue, "gthread_q");
```

> **[HECHO]** Cola para hilos de trabajo globales del driver.

### 3.8 PostQueueInit (`sub_140048C14`)

```c
void PostQueueInit()
{
    InitNamedQueue(&g_TraceQueue, "tcb_traceq");   // cola de trazas
    sub_1401D9E6C();    // [PENDIENTE]
    sub_140483134();    // [PENDIENTE]
    sub_1401680BC();    // [PENDIENTE]
    sub_1401663F8();    // [PENDIENTE]
    sub_140168DE8();    // [PENDIENTE]
}
```

> **[HECHO]** Inicialización final post-colas. Primero crea una cola
> de trazas (`"tcb_traceq"`), luego llama 5 funciones de init sin
> argumentos. **[PENDIENTE]** Analizar cada una.

---

## 4. Pseudocódigo Consolidado

```c
__int64 NdisSetupCallbacks(
    PDRIVER_OBJECT DriverObject,
    PVOID NdisHandle)
{
    // ── Log inicio (tag 90) ──────────────────────────────
    if (ShouldLogPhase()) {
        LogNamedEvent(ctx, 90, &g_LogContextPhase, "OS_driver_init");
    }

    // ── Guardar handles ─────────────────────────────────
    NdisObjectHandle = NdisHandle;
    g_DriverObject2 = DriverObject;

    // ── Inicializar colas de trabajo ────────────────────
    InitNamedQueue(&g_NicQueue, "nicq");
    InitMemoryQueue();          // "os_mem_q"
    InitWifiQueues();           // "wiidleq" + "wisysq"
    InitTimerQueues();          // "tmridleq" + "tmrsysq"
    InitNamedQueue(&g_GlobalThreadQueue, "gthread_q");

    // ── Init post-colas ─────────────────────────────────
    PostQueueInit();            // "tcb_traceq" + 5 init functions

    // ── Log fin (tag 91) ────────────────────────────────
    if (ShouldLogPhase()) {
        LogNamedEvent(ctx, 91, &g_LogContextPhase, "OS_driver_init");
    }

    return result;
}
```

---

## 5. Sistema de Colas (6 colas nombradas)

| Cola | Nombre | Subsistema | Propósito [HIPÓTESIS] |
|------|--------|------------|----------------------|
| `g_NicQueue` | `"nicq"` | NIC | Paquetes de red |
| `g_MemoryQueue` | `"os_mem_q"` | Memoria | Operaciones de alloc/free |
| `g_WifiIdleQueue` | `"wiidleq"` | WiFi | Tareas idle/low-power |
| `g_WifiSystemQueue` | `"wisysq"` | WiFi | Scan, connect, etc. |
| `g_TimerIdleQueue` | `"tmridleq"` | Timer | Timers idle |
| `g_TimerSystemQueue` | `"tmrsysq"` | Timer | Timers de sistema |
| `g_GlobalThreadQueue` | `"gthread_q"` | Global | Hilos de trabajo |
| `g_TraceQueue` | `"tcb_traceq"` | Trazas | Logging/tracing |

---

## 6. Patrón de Subsistemas (3 con spinlock)

| Subsistema | Lock | Flag | Counter | Colas |
|------------|------|------|---------|-------|
| Memoria | `g_MemoryQueueLock` | `g_MemState` | — | `"os_mem_q"` |
| WiFi | `g_WifiStateLock` | `g_WifiActiveFlag` | — | `"wiidleq"` + `"wisysq"` |
| Timer | `g_TimerStateLock` | `g_TimerActiveFlag` | `g_TimerActiveCount` | `"tmridleq"` + `"tmrsysq"` |

**Patrón idéntico en los tres:**

```c
KeInitializeSpinLock(&Lock);
oldIrql = KeAcquireSpinLockRaiseToDpc(&Lock);
Flag = 0;
SavedIrql = oldIrql;
KeReleaseSpinLock(&Lock, oldIrql);
InitNamedQueue(&IdleQueue, "xxxidleq");
InitNamedQueue(&SystemQueue, "xxxsyssq");
```

---

## 7. Tabla de Eventos ETW

| Tag | Función | Contexto | Flag check | Momento |
|-----|---------|----------|------------|---------|
| 90 | `LogNamedEvent` | `"OS_driver_init"` | `Flags & 0x40000000` | Inicio |
| 91 | `LogNamedEvent` | `"OS_driver_init"` | `Flags & 0x40000000` | Fin |

**Timeline:** 90 → (init) → 91

---

## 8. Globales Tocados

| Dirección | Nombre | Tipo | Operación |
|-----------|--------|------|-----------|
| `NdisObjectHandle` | NDIS handle | `PVOID` | Set |
| `g_DriverObject2` | DriverObject copia | `PVOID` | Set |
| `g_NicQueue` | NIC queue | NamedQueue | Init |
| `g_MemoryQueue` | Memory queue | NamedQueue | Init |
| `g_MemoryQueueLock` | Memory lock | `KSPIN_LOCK` | Init |
| `g_WifiStateLock` | WiFi lock | `KSPIN_LOCK` | Init |
| `g_WifiActiveFlag` | WiFi flag | `BYTE` | Set 0 |
| `g_WifiIdleQueue` | WiFi idle queue | NamedQueue | Init |
| `g_WifiSystemQueue` | WiFi system queue | NamedQueue | Init |
| `g_TimerStateLock` | Timer lock | `KSPIN_LOCK` | Init |
| `g_TimerActiveFlag` | Timer flag | `BYTE` | Set 0 |
| `g_TimerActiveCount` | Timer counter | `DWORD` | Set 0 |
| `g_TimerIdleQueue` | Timer idle queue | NamedQueue | Init |
| `g_TimerSystemQueue` | Timer system queue | NamedQueue | Init |
| `g_GlobalThreadQueue` | Global thread queue | NamedQueue | Init |
| `g_TraceQueue` | Trace queue | NamedQueue | Init |

---

## 9. Nuevas Funciones Descubiertas

| Función | Dirección | Inferencia | Confianza |
|---------|-----------|-----------|-----------|
| `InitMemoryQueue` | `sub_14047F4A8` | Init subsistema memoria | **Alta** |
| `InitWifiQueues` | `sub_14048099C` | Init subsistema WiFi | **Alta** |
| `InitTimerQueues` | `sub_1404801E4` | Init subsistema Timer | **Alta** |
| `PostQueueInit` | `sub_140048C14` | Init post-colas (trace + 5) | **Alta** |
| `sub_1401D9E6C` | — | Init post-trace A | Baja |
| `sub_140483134` | — | Init post-trace B | Baja |
| `sub_1401680BC` | — | Init post-trace C | Baja |
| `sub_1401663F8` | — | Init post-trace D | Baja |
| `sub_140168DE8` | — | Init post-trace E | Baja |

---

## 10. Hallazgos

| # | Hallazgo | Tipo | Detalle |
|---|----------|------|---------|
| 1 | No configura callbacks NDIS | **Nombre engañoso** | Solo init de colas y subsistemas |
| 2 | Flag bit 30 para tracing | **Diseño** | `0x40000000` separado de bit 1 (`0x2`) |
| 3 | 3 copias de DriverObject | **Diseño** | 3 subsistemas independientes |
| 4 | 8 colas nombradas | **Arquitectura** | NIC, Mem, WiFi×2, Timer×2, Global, Trace |
| 5 | Patrón idéntico en 3 subsistemas | **Código reutilizado** | spinlock + flag + queues |
| 6 | `"tcb_traceq"` en PostQueueInit | **Tracing** | Sistema de trazas TCB separado |
| 7 | 5 funciones init sin args | **Ofuscación** | Flujo por globales, rompe análisis estático |

---

## 11. Preguntas

### ¿Qué hacen las 5 funciones de `PostQueueInit`?

**[SIN RESOLVER]** `sub_1401D9E6C`, `sub_140483134`, `sub_1401680BC`,
`sub_1401663F8`, `sub_140168DE8`. Todas sin argumentos.
**[PENDIENTE]** Analizar cada una.

### ¿Qué es TCB en `"tcb_traceq"`?

**[HIPÓTESIS]** TCB = "Trace Control Block" o "Task Control Block".
Es el sistema de trazas del driver. **[PENDIENTE]** Verificar.

### ¿Cuándo se usan las colas idle vs system?

**[HIPÓTESIS]** Las colas idle procesan tareas cuando el subsistema
está inactivo. Las colas system procesan tareas activas. El flag
(`g_WifiActiveFlag`, `g_TimerActiveFlag`) controla cuál está activa.

---

## 12. Funciones Vinculadas

| Función                           | Dirección       | Documentada en                    |
| --------------------------------- | --------------- | --------------------------------- |
| [[InitNamedQueue]]                | `sub_14047E524` | [PENDIENTE]                       |
| `InitMemoryQueue`                 | `sub_14047F4A8` | Esta nota                         |
| `InitWifiQueues`                  | `sub_14048099C` | Esta nota                         |
| `InitTimerQueues`                 | `sub_1404801E4` | Esta nota                         |
| `PostQueueInit`                   | `sub_140048C14` | Esta nota                         |
| [[RegisterDeviceOrReportAnomaly]] | `sub_140040950` | [[RegisterDeviceOrReportAnomaly]] |
| [[LogNamedEvent]]                 | `sub_14000F464` | [PENDIENTE]                       |

---

*Última actualización: análisis completo basado en desensamblado binario
(x64, IDA Free decompiler). Todas las afirmaciones marcadas [HECHO]
están verificadas contra el código máquina.*