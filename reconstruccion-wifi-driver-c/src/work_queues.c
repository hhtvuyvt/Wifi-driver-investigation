#include "include/driver.h"

// ================================================================
// InitNamedQueue (FUN_14047e524)
// ================================================================
// Inicializa una cola con nombre para uso en el driver.
// Establece la lista doblemente enlazada, el spinlock, el estado
// y copia el nombre de la cola. Registra un evento de log si
// el tracing está habilitado.
//
// @param Queue   Puntero a la estructura NAMED_QUEUE a inicializar
// @param Name    Nombre de la cola (máximo 35 caracteres + null terminator)
//
// Offsets verificados en Ghidra:
//   +0x00: ListHead.Flink
//   +0x08: ListHead.Blink
//   +0x10: Lock (KSPIN_LOCK)
//   +0x20: State (ULONG)
//   +0x24: Name (CHAR[36])
// ================================================================

VOID InitNamedQueue(PNAMED_QUEUE Queue, const char* Name)
{
    // 1. Inicializar lista doblemente enlazada (apunta a sí misma)
    Queue->ListHead.Flink = &Queue->ListHead;
    Queue->ListHead.Blink = &Queue->ListHead;

    // 2. Inicializar spinlock para sincronización
    KeInitializeSpinLock(&Queue->Lock);

    // 3. Establecer estado inicial en 0
    Queue->State = 0;

    // 4. Copiar nombre de la cola (máximo 36 bytes incluyendo null terminator)
    if (Name != NULL) {
        StringCopyBounded(Queue->Name, Name, 36);  // 0x24 = 36
    }

    // 5. Logging condicional (solo si tracing está habilitado)
    // Verifica: proveedor válido && nivel > 4 (Verbose) && flag 0x40000000 activo
    if (ShouldLogVerbose() && (g_TraceProvider.Flags & FLAG_TRACING_ENABLED)) {
        LogNamedEvent(
            g_TraceProvider.ContextPtr,  // Contexto de log
            0x18,                         // Tag 24 = "QueueInit"
            &DAT_140594af8,              // Puntero a datos de log (probablemente "InitNamedQueue")
            Queue->Name                   // Nombre de la cola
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
    // ✅ CORREGIDO: Solo inicializar el spinlock, no adquirirlo
    KeInitializeSpinLock(&g_WifiStateLock);
    g_WifiActiveFlag = 0;
    InitNamedQueue(&g_WifiIdleQueue, "wiidleq");
    InitNamedQueue(&g_WifiSystemQueue, "wisysq");
}

VOID InitTimerQueues(VOID)
{
    // ✅ CORREGIDO: Solo inicializar el spinlock, no adquirirlo
    KeInitializeSpinLock(&g_TimerStateLock);
    g_TimerActiveCount = 0;
    g_TimerActiveFlag = 0;
    InitNamedQueue(&g_TimerIdleQueue, "tmridleq");
    InitNamedQueue(&g_TimerSystemQueue, "tmrsysq");
}

VOID PostQueueInit(VOID)
{
    InitNamedQueue(&g_TraceQueue, "tcb_traceq");
    PostTraceInitA();
    PostTraceInitB();
    PostTraceInitC();
    PostTraceInitD();
    PostTraceInitE();
}

VOID PostTraceInitA(VOID) {}
VOID PostTraceInitB(VOID) {}
VOID PostTraceInitC(VOID) {}
VOID PostTraceInitD(VOID) {}
VOID PostTraceInitE(VOID) {}

__int64 __fastcall NdisSetupCallbacks(PVOID DriverObject, PVOID NdisHandle)
{
    __int64 result = 0;
    if (ShouldLog(4)) LogNamedEvent(GetLogContextPtr(), 90, g_LogContextPhase, "OS_driver_init");
    NdisObjectHandle = NdisHandle;
    g_DriverObject2 = DriverObject;
    InitNamedQueue(&g_NicQueue, "nicq");
    InitMemoryQueue();
    InitWifiQueues();
    InitTimerQueues();
    InitNamedQueue(&g_GlobalThreadQueue, "gthread_q");
    PostQueueInit();
    if (ShouldLog(4)) LogNamedEvent(GetLogContextPtr(), 91, g_LogContextPhase, "OS_driver_init");
    return result;
}