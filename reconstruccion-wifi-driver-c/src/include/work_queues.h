// ================================================================
// work_queues.h — Declaraciones de colas de trabajo y estructura NAMED_QUEUE
// ================================================================

#ifndef WORK_QUEUES_H
#define WORK_QUEUES_H

#include <ntddk.h>
#include <ndis.h>

#define ETW_TAG_QUEUE_INIT      0x18
#define ETW_TAG_PHASE_BEGIN     90
#define ETW_TAG_PHASE_END       91
#define FLAG_TRACING_ENABLED    0x40000000

#define NAMED_QUEUE_NAME_LEN    36 // 0x24 bytes

// Estructura reconstruida de cola con nombre (0x48 bytes)
typedef struct _NAMED_QUEUE {
    LIST_ENTRY ListHead;                  // +0x00 (16 bytes)
    KSPIN_LOCK Lock;                      // +0x10 (8 bytes)
    PVOID      Reserved;                  // +0x18 (8 bytes)
    ULONG      State;                     // +0x20 (4 bytes)
    CHAR       Name[NAMED_QUEUE_NAME_LEN]; // +0x24 (36 bytes)
} NAMED_QUEUE, * PNAMED_QUEUE;

C_ASSERT(sizeof(NAMED_QUEUE) == 0x48);
C_ASSERT(FIELD_OFFSET(NAMED_QUEUE, Name) == 0x24);

// Funciones principales
VOID InitNamedQueue(_Out_ PNAMED_QUEUE Queue, _In_opt_ const char* Name);
VOID InitMemoryQueue(VOID);
VOID InitWifiQueues(VOID);
VOID InitTimerQueues(VOID);
VOID PostQueueInit(VOID);
VOID PostTraceInitA(VOID);
VOID PostTraceInitB(VOID);
VOID PostTraceInitC(VOID);
VOID PostTraceInitD(VOID);
VOID PostTraceInitE(VOID);

// Callback de setup NDIS (RtwRegisterOptionalHandlers)
NTSTATUS NdisSetupCallbacks(_In_ PDRIVER_OBJECT DriverObject, _In_ NDIS_HANDLE NdisHandle);

#endif // WORK_QUEUES_H
