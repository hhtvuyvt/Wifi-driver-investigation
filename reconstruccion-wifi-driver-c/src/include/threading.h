// ================================================================
// threading.h — Estructuras y funciones de hilos del kernel (OSAL Realtek)
// ================================================================

#ifndef THREADING_H
#define THREADING_H

#include <ntddk.h>
#include <ndis.h>

// Flags de estado de RTW_THREAD_CTX (+0x08)
#define RTW_THREAD_FLAG_INITIALIZED     0x01
#define RTW_THREAD_FLAG_STARTING        0x02
#define RTW_THREAD_FLAG_EXECUTING       0x08
#define RTW_THREAD_FLAG_CANCELLED       0x10
#define RTW_THREAD_FLAG_STOPPED         0x40

#define RTW_THREAD_NAME_LEN             36 // 0x24 bytes

typedef struct _WIFI_ADAPTER WIFI_ADAPTER, * PWIFI_ADAPTER;
typedef struct _RTW_THREAD_CTX RTW_THREAD_CTX, * PRTW_THREAD_CTX;
typedef struct _RTW_WORK_ITEM_CTX RTW_WORK_ITEM_CTX, * PRTW_WORK_ITEM_CTX;

typedef VOID(*PFN_RTW_THREAD_PROC)(_In_ PRTW_THREAD_CTX ThreadCtx);

// Estructura interna asignada dinámicamente (0x50 bytes)
typedef struct _RTW_THREAD_INTERNAL {
    NDIS_EVENT StopCompleteEvent;   // +0x00 (0x18 bytes)
    NDIS_EVENT WorkEvent;           // +0x18 (0x18 bytes)
    ULONG      TimeoutMs;           // +0x30 (0x04 bytes)
    ULONG      Reserved;            // +0x34 (0x04 bytes)
    KSPIN_LOCK Lock;                // +0x38 (0x08 bytes)
    KIRQL      SavedIrql;           // +0x40 (0x01 byte)
    UCHAR      Padding[7];          // +0x41 (0x07 bytes)
    PKTHREAD   ThreadObject;        // +0x48 (0x08 bytes)
} RTW_THREAD_INTERNAL, * PRTW_THREAD_INTERNAL;

C_ASSERT(sizeof(RTW_THREAD_INTERNAL) == 0x50);
C_ASSERT(FIELD_OFFSET(RTW_THREAD_INTERNAL, Lock) == 0x38);
C_ASSERT(FIELD_OFFSET(RTW_THREAD_INTERNAL, ThreadObject) == 0x48);

// Contexto de hilo embebido en WIFI_ADAPTER / PORT_COMMON_INFO (0x60 bytes)
typedef struct _RTW_THREAD_CTX {
    PWIFI_ADAPTER        Adapter;       // +0x00 (0x08 bytes)
    UCHAR                Flags;         // +0x08 (0x01 byte)
    UCHAR                Padding1[7];   // +0x09 (0x07 bytes)
    PRTW_THREAD_INTERNAL Internal;      // +0x10 (0x08 bytes)
    PVOID                UserContext;   // +0x18 (0x08 bytes)
    PFN_RTW_THREAD_PROC  Callback;      // +0x20 (0x08 bytes)
    PVOID                ReservedPtr;   // +0x28 (0x08 bytes)
    SHORT                ActiveCount;   // +0x30 (0x02 bytes)
    SHORT                CompletedRuns; // +0x32 (0x02 bytes)
    UCHAR                ThreadType;    // +0x34 (0x01 byte)
    CHAR                 Name[RTW_THREAD_NAME_LEN]; // +0x35 (0x24 bytes)
    UCHAR                Padding2[7];   // +0x59 (0x07 bytes)
} RTW_THREAD_CTX, * PRTW_THREAD_CTX;

C_ASSERT(sizeof(RTW_THREAD_CTX) == 0x60);
C_ASSERT(FIELD_OFFSET(RTW_THREAD_CTX, Name) == 0x35);

// Funciones principales de gestión de hilos
ULONG RtCreateWorkerThread(
    _In_     PWIFI_ADAPTER       Adapter,
    _Out_    PRTW_THREAD_CTX     ThreadCtx,
    _In_     PFN_RTW_THREAD_PROC Callback,
    _In_opt_ PCSTR               Name,
    _In_     UCHAR               ThreadType,
    _In_     ULONG               TimeoutMs,
    _In_opt_ PVOID               UserContext
);

ULONG RtStartWorkerThread(
    _In_     PWIFI_ADAPTER   Adapter,
    _Inout_  PRTW_THREAD_CTX ThreadCtx,
    _In_     KPRIORITY       Priority,
    _In_opt_ PVOID           Context
);

// Funciones de señalización de hilos e inicialización de Work Items
NTSTATUS SignalThreadA(
    _In_     PWIFI_ADAPTER   Adapter,
    _Inout_  PRTW_THREAD_CTX ThreadCtx,
    _In_     UCHAR           Flag,
    _In_opt_ PVOID           Context
);

NTSTATUS SignalThreadB(
    _In_     PWIFI_ADAPTER   Adapter,
    _Inout_  PRTW_THREAD_CTX ThreadCtx,
    _In_     UCHAR           Flag,
    _In_opt_ PVOID           Context
);

VOID InitializePlatformWorkItem(
    _In_     PWIFI_ADAPTER      Adapter,
    _Out_    PRTW_WORK_ITEM_CTX WorkItemCtx,
    _In_     PVOID              Callback,
    _In_opt_ PVOID              Context,
    _In_opt_ PCSTR              Name
);

KSTART_ROUTINE RtThreadStartWrapper;

#endif // THREADING_H
