// ================================================================
// work_queues.c — Inicialización de colas nombradas y subsistema OSAL
// ================================================================

#include "include/driver.h"

// ================================================================
// InitNamedQueue (FUN_14047e524)
// Offsets verificados en Ghidra (sizeof(NAMED_QUEUE) == 0x48):
//   +0x00: ListHead (LIST_ENTRY - 16 bytes)
//   +0x10: Lock     (KSPIN_LOCK - 8 bytes)
//   +0x18: Reserved (8 bytes)
//   +0x20: State    (ULONG - 4 bytes)
//   +0x24: Name     (CHAR[36])
// ================================================================
VOID InitNamedQueue(
    _Out_    PNAMED_QUEUE Queue,
    _In_opt_ const char* Name
)
{
    // 1. Inicializar lista doblemente enlazada (ListHead.Flink = ListHead.Blink = &ListHead)
    InitializeListHead(&Queue->ListHead);

    // 2. Inicializar spinlock y estado inicial
    KeInitializeSpinLock(&Queue->Lock);
    Queue->State = 0;

    // 3. Copia segura del nombre (reemplaza el strncpy inlined de Ghidra garantizando '\0')
    if (Name != NULL) {
        RtlStringCbCopyA(Queue->Name, sizeof(Queue->Name), Name);
    }
    else {
        Queue->Name[0] = '\0';
    }

    // 4. Evento WPP / ETW (Tag 0x18 = 24)
    if (ShouldLogVerbose() && (g_TraceProvider.KeywordMask & FLAG_TRACING_ENABLED)) {
        LogNamedEvent(
            g_TraceProvider.ContextPtr,
            0x18,
            (LPGUID)&WPP_Queue_TraceGuid,
            Queue->Name
        );
    }
}

VOID InitMemoryQueue(VOID)
{
    InitNamedQueue(&g_MemoryQueue, "os_mem_q");
    KeInitializeSpinLock(&g_MemoryQueueLock);
}

VOID InitWifiQueues(VOID)
{
    KeInitializeSpinLock(&g_WifiStateLock);
    g_WifiActiveFlag = 0;
    InitNamedQueue(&g_WifiIdleQueue, "wiidleq");
    InitNamedQueue(&g_WifiSystemQueue, "wisysq");
}

VOID InitTimerQueues(VOID)
{
    KeInitializeSpinLock(&g_TimerStateLock);
    g_TimerActiveCount = 0;
    g_TimerActiveFlag = 0;
    InitNamedQueue(&g_TimerIdleQueue, "tmridleq");
    InitNamedQueue(&g_TimerSystemQueue, "tmrsysq");
}

VOID PostTraceInitA(VOID) {}
VOID PostTraceInitB(VOID) {}
VOID PostTraceInitC(VOID) {}
VOID PostTraceInitD(VOID) {}
VOID PostTraceInitE(VOID) {}

VOID PostQueueInit(VOID)
{
    InitNamedQueue(&g_TraceQueue, "tcb_traceq");
    PostTraceInitA();
    PostTraceInitB();
    PostTraceInitC();
    PostTraceInitD();
    PostTraceInitE();
}

// ================================================================
// NdisSetupCallbacks (RtwRegisterOptionalHandlers en DriverEntry)
// ================================================================
NTSTATUS NdisSetupCallbacks(
    _In_ PDRIVER_OBJECT DriverObject,
    _In_ NDIS_HANDLE    NdisHandle
)
{
    if (ShouldLog(4)) {
        LogNamedEvent(GetLogContextPtr(), 90, g_LogContextPhase, "OS_driver_init");
    }

    NdisObjectHandle = NdisHandle;
    g_DriverObject2 = DriverObject;

    InitNamedQueue(&g_NicQueue, "nicq");
    InitMemoryQueue();
    InitWifiQueues();
    InitTimerQueues();
    InitNamedQueue(&g_GlobalThreadQueue, "gthread_q");
    PostQueueInit();

    if (ShouldLog(4)) {
        LogNamedEvent(GetLogContextPtr(), 91, g_LogContextPhase, "OS_driver_init");
    }

    return STATUS_SUCCESS;
}
