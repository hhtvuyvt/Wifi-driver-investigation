// ================================================================
// threading.c — Creación, arranque y ciclo de vida de hilos del kernel
// ================================================================

#include "include/driver.h"

extern ULONG LookupNamedResource(_In_ PCSTR ResourceName);
extern BOOLEAN AllocateTrackedMemory(_In_ PWIFI_ADAPTER Adapter, _In_ ULONG Tag,
                                     _Out_ PVOID *OutBuffer, _In_ SIZE_T Size);
extern VOID WPP_SF_L(_In_ PVOID Context, _In_ USHORT Id, _In_ LPCGUID Guid,
                     _In_ LONG Value);

// ================================================================
// RtCreateWorkerThread
// Inicializa RTW_THREAD_CTX y reserva RTW_THREAD_INTERNAL (0x50 bytes)
// Retorna: 0 (éxito), 1 (parámetro inválido) o 3 (fallo de memoria)
// ================================================================
ULONG RtCreateWorkerThread(_In_ PWIFI_ADAPTER Adapter,
                           _Out_ PRTW_THREAD_CTX ThreadCtx,
                           _In_ PFN_RTW_THREAD_PROC Callback,
                           _In_opt_ PCSTR Name, _In_ UCHAR ThreadType,
                           _In_ ULONG TimeoutMs, _In_opt_ PVOID UserContext) {
  PRTW_THREAD_INTERNAL internal = NULL;
  ULONG tag;

  if (ThreadCtx == NULL) {
    return 1;
  }

  ThreadCtx->Internal = NULL;

  tag = LookupNamedResource("PlatformInitializeThread");
  if (AllocateTrackedMemory(Adapter, tag, (PVOID *)&internal,
                            sizeof(RTW_THREAD_INTERNAL)) != 0 ||
      internal == NULL) {
    if (ShouldLog(2) && (g_TraceProvider.KeywordMask & 0x01)) {
      LogNamedEvent(g_TraceProvider.ContextPtr, 0x32, &WPP_Thread_TraceGuid,
                    Name);
    }
    return 3;
  }

  RtlZeroMemory(internal, sizeof(RTW_THREAD_INTERNAL));
  ThreadCtx->Internal = internal;

  KeInitializeSpinLock(&internal->Lock);

  NdisInitializeEvent(&internal->StopCompleteEvent);
  NdisSetEvent(&internal->StopCompleteEvent);

  NdisInitializeEvent(&internal->WorkEvent);
  NdisResetEvent(&internal->WorkEvent);

  internal->TimeoutMs = TimeoutMs;

  ThreadCtx->Adapter = Adapter;
  ThreadCtx->Flags = RTW_THREAD_FLAG_INITIALIZED; // 0x01
  ThreadCtx->UserContext = UserContext;
  ThreadCtx->Callback = Callback;
  ThreadCtx->ReservedPtr = NULL;
  ThreadCtx->ActiveCount = 1;
  ThreadCtx->CompletedRuns = 0;
  ThreadCtx->ThreadType = ThreadType;

  if (Name != NULL) {
    RtlStringCbCopyA(ThreadCtx->Name, sizeof(ThreadCtx->Name), Name);
  } else {
    ThreadCtx->Name[0] = '\0';
  }
  ThreadCtx->Name[RTW_THREAD_NAME_LEN - 1] = '\0';

  return 0;
}

// ================================================================
// RtThreadStartWrapper (FUN_14047A090)
// ================================================================
VOID RtThreadStartWrapper(_In_ PVOID StartContext) {
  PRTW_THREAD_CTX threadCtx = (PRTW_THREAD_CTX)StartContext;
  PWIFI_ADAPTER adapter = threadCtx->Adapter;
  PRTW_THREAD_INTERNAL internal = threadCtx->Internal;
  PWIFI_ADAPTER_SUB_648 sub648 = adapter->HalData;
  KIRQL oldIrql;

  if (internal == NULL) {
    PsTerminateSystemThread(STATUS_UNSUCCESSFUL);
    return;
  }

  oldIrql = KeAcquireSpinLockRaiseToDpc(&internal->Lock);
  internal->SavedIrql = oldIrql;

  if ((threadCtx->Flags & RTW_THREAD_FLAG_CANCELLED) == 0) {
    threadCtx->Flags |= RTW_THREAD_FLAG_EXECUTING;
    KeReleaseSpinLock(&internal->Lock, internal->SavedIrql);

    if (adapter->FailedFlag_0xADC == 0 && adapter->PnPFlag_ADD == 0 &&
        adapter->HaltingFlag_0x81846C == 0) {
      if (threadCtx->Callback != NULL) {
        threadCtx->Callback(threadCtx);
      }

      oldIrql = KeAcquireSpinLockRaiseToDpc(&internal->Lock);
      internal->SavedIrql = oldIrql;
      threadCtx->CompletedRuns++;
      KeReleaseSpinLock(&internal->Lock, internal->SavedIrql);
    }
  } else {
    KeReleaseSpinLock(&internal->Lock, oldIrql);
  }

  oldIrql = KeAcquireSpinLockRaiseToDpc(&internal->Lock);
  internal->SavedIrql = oldIrql;
  threadCtx->Flags &= ~(RTW_THREAD_FLAG_STARTING | RTW_THREAD_FLAG_EXECUTING);
  threadCtx->ActiveCount--;
  NdisSetEvent(&internal->StopCompleteEvent);
  KeReleaseSpinLock(&internal->Lock, internal->SavedIrql);

  oldIrql = KeAcquireSpinLockRaiseToDpc(&sub648->ThreadCountLock);
  sub648->ActiveThreadCount--;
  sub648->ThreadCountSavedIrql = oldIrql;

  if (sub648->ActiveThreadCount == 0) {
    KeReleaseSpinLock(&sub648->ThreadCountLock, oldIrql);
    NdisSetEvent(&sub648->AllThreadsStoppedEvent);
  } else {
    KeReleaseSpinLock(&sub648->ThreadCountLock, oldIrql);
  }

  PsTerminateSystemThread(STATUS_SUCCESS);
}

// ================================================================
// RtStartWorkerThread (FUN_14047B3F8)
// ================================================================
ULONG RtStartWorkerThread(_In_ PWIFI_ADAPTER Adapter,
                          _Inout_ PRTW_THREAD_CTX ThreadCtx,
                          _In_ KPRIORITY Priority, _In_opt_ PVOID Context) {
  PRTW_THREAD_INTERNAL internal;
  PWIFI_ADAPTER_SUB_648 sub648;
  OBJECT_ATTRIBUTES objAttrs;
  HANDLE threadHandle = NULL;
  KIRQL oldIrql;
  NTSTATUS status;

  if (Adapter == NULL || ThreadCtx == NULL || ThreadCtx->Internal == NULL) {
    return 1;
  }

  internal = ThreadCtx->Internal;
  sub648 = Adapter->HalData;

  if (Adapter->FailedFlag_0xADC != 0 || Adapter->PnPFlag_ADD != 0) {
    if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x400)) {
      LogNamedEvent(g_TraceProvider.ContextPtr, 0x38, &WPP_Thread_TraceGuid,
                    ThreadCtx->Name);
    }
    return 1;
  }

  oldIrql = KeAcquireSpinLockRaiseToDpc(&internal->Lock);
  internal->SavedIrql = oldIrql;

  if ((ThreadCtx->Flags & RTW_THREAD_FLAG_STOPPED) != 0) {
    if (ShouldLog(3) && (g_TraceProvider.KeywordMask & 0x400)) {
      LogNamedEvent(g_TraceProvider.ContextPtr, 0x39, &WPP_Thread_TraceGuid,
                    ThreadCtx->Name);
    }
    KeReleaseSpinLock(&internal->Lock, internal->SavedIrql);
    return 1;
  }

  if ((ThreadCtx->Flags & RTW_THREAD_FLAG_INITIALIZED) == 0) {
    KeReleaseSpinLock(&internal->Lock, oldIrql);
    return 1;
  }

  KeReleaseSpinLock(&internal->Lock, oldIrql);

  if (!NdisWaitEvent(&internal->StopCompleteEvent, 2000)) {
    if (ShouldLog(3) && (g_TraceProvider.KeywordMask & 0x400)) {
      LogNamedEvent(g_TraceProvider.ContextPtr, 0x3A, &WPP_Thread_TraceGuid,
                    ThreadCtx->Name);
    }
    return 1;
  }

  oldIrql = KeAcquireSpinLockRaiseToDpc(&internal->Lock);
  internal->SavedIrql = oldIrql;
  NdisResetEvent(&internal->StopCompleteEvent);
  KeReleaseSpinLock(&internal->Lock, internal->SavedIrql);

  InitializeObjectAttributes(&objAttrs, NULL, OBJ_KERNEL_HANDLE, NULL, NULL);

  oldIrql = KeAcquireSpinLockRaiseToDpc(&internal->Lock);
  internal->SavedIrql = oldIrql;
  ThreadCtx->ActiveCount++;
  ThreadCtx->Flags |= RTW_THREAD_FLAG_STARTING;
  ThreadCtx->UserContext = Context;
  KeReleaseSpinLock(&internal->Lock, internal->SavedIrql);

  oldIrql = KeAcquireSpinLockRaiseToDpc(&sub648->ThreadCountLock);
  sub648->ActiveThreadCount++;
  sub648->ThreadCountSavedIrql = oldIrql;
  KeReleaseSpinLock(&sub648->ThreadCountLock, oldIrql);

  status = PsCreateSystemThread(&threadHandle, THREAD_ALL_ACCESS, &objAttrs,
                                NULL, NULL, RtThreadStartWrapper, ThreadCtx);

  if (!NT_SUCCESS(status)) {
    if (ShouldLog(2) && (g_TraceProvider.KeywordMask & 0x400)) {
      WPP_SF_L(g_TraceProvider.ContextPtr, 0x3B, &WPP_Thread_TraceGuid, status);
    }

    oldIrql = KeAcquireSpinLockRaiseToDpc(&internal->Lock);
    internal->SavedIrql = oldIrql;
    ThreadCtx->Flags &= ~RTW_THREAD_FLAG_STARTING;
    ThreadCtx->ActiveCount--;
    KeReleaseSpinLock(&internal->Lock, internal->SavedIrql);

    oldIrql = KeAcquireSpinLockRaiseToDpc(&sub648->ThreadCountLock);
    sub648->ActiveThreadCount--;
    sub648->ThreadCountSavedIrql = oldIrql;
    if (sub648->ActiveThreadCount == 0) {
      NdisSetEvent(&sub648->AllThreadsStoppedEvent);
    }
    KeReleaseSpinLock(&sub648->ThreadCountLock, sub648->ThreadCountSavedIrql);

    oldIrql = KeAcquireSpinLockRaiseToDpc(&internal->Lock);
    internal->SavedIrql = oldIrql;
    NdisSetEvent(&internal->StopCompleteEvent);
    KeReleaseSpinLock(&internal->Lock, internal->SavedIrql);

    return 1;
  }

  ObReferenceObjectByHandle(threadHandle, THREAD_ALL_ACCESS, NULL, KernelMode,
                            (PVOID *)&internal->ThreadObject, NULL);

  if (Priority != 0 && internal->ThreadObject != NULL) {
    KeSetPriorityThread(internal->ThreadObject, Priority);
  }

  ZwClose(threadHandle);
  return 0;
}

// ================================================================
// SignalThreadA & SignalThreadB
// Arrancan o despiertan hilos de trabajo de WDI / Interrupciones
// ================================================================
NTSTATUS SignalThreadA(_In_ PWIFI_ADAPTER Adapter,
                       _Inout_ PRTW_THREAD_CTX ThreadCtx, _In_ UCHAR Flag,
                       _In_opt_ PVOID Context) {
  UNREFERENCED_PARAMETER(Flag);

  if (Adapter == NULL || ThreadCtx == NULL || ThreadCtx->Internal == NULL) {
    return STATUS_INVALID_PARAMETER;
  }

  if ((ThreadCtx->Flags &
       (RTW_THREAD_FLAG_STARTING | RTW_THREAD_FLAG_EXECUTING)) == 0) {
    if (RtStartWorkerThread(Adapter, ThreadCtx, 0, Context) != 0) {
      return STATUS_UNSUCCESSFUL;
    }
  }

  NdisSetEvent(&ThreadCtx->Internal->WorkEvent);
  return STATUS_SUCCESS;
}

NTSTATUS SignalThreadB(_In_ PWIFI_ADAPTER Adapter,
                       _Inout_ PRTW_THREAD_CTX ThreadCtx, _In_ UCHAR Flag,
                       _In_opt_ PVOID Context) {
  return SignalThreadA(Adapter, ThreadCtx, Flag, Context);
}
