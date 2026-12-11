// ================================================================
// adapter_context.c — Asignación e inicialización del contexto WIFI_ADAPTER
// ================================================================

#include "include/driver.h"

// Declaraciones de memoria rastreada (implementación real pendiente en stubs.c)
extern ULONG LookupNamedResource(_In_ PCSTR ResourceName);
extern ULONG AllocateTrackedMemory(
    _In_  PWIFI_ADAPTER Adapter,
    _In_  ULONG         Tag,
    _Out_ PVOID* OutBuffer,
    _In_  SIZE_T        Size
);
extern VOID  FreeTrackedMemory(_In_ PVOID Buffer, _In_ SIZE_T Size);

// Declaraciones de subrutinas internas de Profundidad 2 (stubs temporales)
extern VOID     TraceAllocateAdapterStart(VOID);
extern VOID     InitDot11dContextFields(_In_ PVOID Dot11dContext);
extern VOID     InitExtPwrInfoFields(_In_ PVOID ExtPwrInfoContext);

extern PVOID    InitPrimaryPortContext(_In_ PWIFI_ADAPTER Adapter);
extern VOID     CleanupPrimaryPortContext(_In_ PVOID PortCtx);
extern BOOLEAN  FUN_14017dbf0(_In_ PWIFI_ADAPTER Adapter);
extern VOID     CleanupMgntContext(_In_ PWIFI_ADAPTER Adapter);
extern BOOLEAN  FUN_1400bfdec(_In_ PWIFI_ADAPTER Adapter);
extern BOOLEAN  FUN_1400c0490(_In_ PWIFI_ADAPTER Adapter);
extern BOOLEAN  FUN_1400bfcd4(_In_ PWIFI_ADAPTER Adapter);
extern NTSTATUS FUN_1401489f4(_In_ PWIFI_ADAPTER Adapter);
extern VOID     FUN_140149048(_In_ PVOID SubCtx);
extern VOID     FUN_140149458(_In_ PWIFI_ADAPTER Adapter);
extern NTSTATUS FUN_140097524(_In_ PWIFI_ADAPTER Adapter);
extern VOID     CleanupSubPhase2_A(_In_ PWIFI_ADAPTER Adapter);
extern NTSTATUS FUN_1401341b8(_In_ PWIFI_ADAPTER Adapter);
extern VOID     CleanupSubPhase2_B(_In_ PWIFI_ADAPTER Adapter);
extern VOID     FUN_14009839c(_In_ PWIFI_ADAPTER Adapter);
extern VOID     FUN_140171344(_In_ PWIFI_ADAPTER Adapter, _In_ UCHAR Flag, _In_ PVOID Callback);
extern VOID     FUN_140171400(VOID);
extern VOID     FUN_1400c1ce8(_In_ PWIFI_ADAPTER Adapter);
extern VOID     FUN_1400c1b68(_In_ PWIFI_ADAPTER Adapter);
extern VOID     CleanupPrimaryPortEntry_529a50(_In_ PVOID Ctx);

// ================================================================
// Subcontextos de PORT_COMMON_INFO (Profundidad 2 — Fase 1)
// ================================================================
NTSTATUS InitBatchIndicationContext(_In_ PWIFI_ADAPTER Adapter)
{
    PPORT_COMMON_INFO portCommon = Adapter->PortCommonInfo;
    ULONG tag = LookupNamedResource("BatchIndicationAllocateMemory");

    if (AllocateTrackedMemory(Adapter, tag, &portCommon->BatchIndicationContext, 0x28) != 0) {
        if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
            LogNamedEvent(g_TraceProvider.ContextPtr, 0x4F, &g_EtwProviderGuid, "BatchIndicationAllocateMemory");
        }
        return STATUS_UNSUCCESSFUL;
    }

    RtlZeroMemory(portCommon->BatchIndicationContext, 0x28);
    if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
        LogNamedEvent(g_TraceProvider.ContextPtr, 0x50, &g_EtwProviderGuid, "BatchIndicationAllocateMemory");
    }
    return STATUS_SUCCESS;
}

VOID CleanupBatchIndicationContext(_In_ PWIFI_ADAPTER Adapter)
{
    if (Adapter->PortCommonInfo != NULL && Adapter->PortCommonInfo->BatchIndicationContext != NULL) {
        FreeTrackedMemory(Adapter->PortCommonInfo->BatchIndicationContext, 0x28);
        Adapter->PortCommonInfo->BatchIndicationContext = NULL;
    }
}

NTSTATUS InitChnlCommContext(_In_ PWIFI_ADAPTER Adapter)
{
    PPORT_COMMON_INFO portCommon = Adapter->PortCommonInfo;
    ULONG tag = LookupNamedResource("ChnlCommAllocateMemory");

    if (AllocateTrackedMemory(Adapter, tag, &portCommon->ChnlCommContext, 0x18) != 0) {
        if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
            LogNamedEvent(g_TraceProvider.ContextPtr, 0x52, &g_EtwProviderGuid, "ChnlCommAllocateMemory");
        }
        return STATUS_UNSUCCESSFUL;
    }

    RtlZeroMemory(portCommon->ChnlCommContext, 0x18);
    if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
        LogNamedEvent(g_TraceProvider.ContextPtr, 0x53, &g_EtwProviderGuid, "ChnlCommAllocateMemory");
    }
    return STATUS_SUCCESS;
}

VOID CleanupChnlCommContext(_In_ PWIFI_ADAPTER Adapter)
{
    if (Adapter->PortCommonInfo != NULL && Adapter->PortCommonInfo->ChnlCommContext != NULL) {
        FreeTrackedMemory(Adapter->PortCommonInfo->ChnlCommContext, 0x18);
        Adapter->PortCommonInfo->ChnlCommContext = NULL;
    }
}

ULONG InitDot11dContext(_In_ PWIFI_ADAPTER Adapter)
{
    PPORT_COMMON_INFO portCommon = Adapter->PortCommonInfo;
    ULONG tag;

    if (g_TraceProvider.KeywordMask & 0x02) {
        LogSimple(g_TraceProvider.ContextPtr, 0xA5, &g_EtwProviderGuid);
    }

    tag = LookupNamedResource("DOT11D_AllocateMemory");
    if (AllocateTrackedMemory(Adapter, tag, &portCommon->Dot11dContext, 0x1140) != 0) {
        if (ShouldLog(3) && (g_TraceProvider.KeywordMask & 0x02)) {
            LogSimple(g_TraceProvider.ContextPtr, 0xA6, &g_EtwProviderGuid);
        }
        if (g_TraceProvider.KeywordMask & 0x02) {
            LogSimple(g_TraceProvider.ContextPtr, 0xA7, &g_EtwProviderGuid);
        }
        return 3;
    }

    if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
        LogEventNoName(g_TraceProvider.ContextPtr, 0xA8, &g_EtwProviderGuid, 0x1140);
    }

    RtlZeroMemory(portCommon->Dot11dContext, 0x1140);
    InitDot11dContextFields(portCommon->Dot11dContext);

    if (g_TraceProvider.KeywordMask & 0x02) {
        LogSimple(g_TraceProvider.ContextPtr, 0xA9, &g_EtwProviderGuid);
    }
    return 0;
}

VOID CleanupDot11dContext(_In_ PWIFI_ADAPTER Adapter)
{
    if (Adapter->PortCommonInfo != NULL && Adapter->PortCommonInfo->Dot11dContext != NULL) {
        FreeTrackedMemory(Adapter->PortCommonInfo->Dot11dContext, 0x1140);
        Adapter->PortCommonInfo->Dot11dContext = NULL;
    }
}

ULONG InitExtPwrInfoContext(_In_ PWIFI_ADAPTER Adapter)
{
    PPORT_COMMON_INFO portCommon = Adapter->PortCommonInfo;
    ULONG tag;

    if (g_TraceProvider.KeywordMask & 0x02) {
        LogSimple(g_TraceProvider.ContextPtr, 0x49, &g_EtwProviderGuid);
    }

    tag = LookupNamedResource("ExtPwrInfo_AllocateMemory");
    if (AllocateTrackedMemory(Adapter, tag, &portCommon->ExtPwrInfoContext, 0x70) != 0) {
        if (ShouldLog(3) && (g_TraceProvider.KeywordMask & 0x02)) {
            LogSimple(g_TraceProvider.ContextPtr, 0x4A, &g_EtwProviderGuid);
        }
        if (g_TraceProvider.KeywordMask & 0x02) {
            LogSimple(g_TraceProvider.ContextPtr, 0x4B, &g_EtwProviderGuid);
        }
        return 3;
    }

    if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
        LogEventNoName(g_TraceProvider.ContextPtr, 0x4C, &g_EtwProviderGuid, 0x70);
    }

    RtlZeroMemory(portCommon->ExtPwrInfoContext, 0x70);
    InitExtPwrInfoFields(portCommon->ExtPwrInfoContext);

    if (g_TraceProvider.KeywordMask & 0x02) {
        LogSimple(g_TraceProvider.ContextPtr, 0x4D, &g_EtwProviderGuid);
    }
    return 0;
}

VOID CleanupExtPwrInfoContext(_In_ PWIFI_ADAPTER Adapter)
{
    if (Adapter->PortCommonInfo != NULL && Adapter->PortCommonInfo->ExtPwrInfoContext != NULL) {
        FreeTrackedMemory(Adapter->PortCommonInfo->ExtPwrInfoContext, 0x70);
        Adapter->PortCommonInfo->ExtPwrInfoContext = NULL;
    }
}

VOID InitInlineAdapterContext(_In_ PWIFI_ADAPTER Adapter)
{
    if (Adapter == NULL) {
        return;
    }

    if (Adapter->PortCommonInfo != NULL &&
        Adapter->PortCommonInfo->Adapter != NULL &&
        Adapter->PortCommonInfo->Adapter->PortCommonInfo != NULL)
    {
        Adapter->PortCommonInfo->Adapter->PortCommonInfo->InlineInitFlag_A30 = 0;
    }

    InitializeListHead(&Adapter->InlineCtx.ListEntry);
    Adapter->InlineCtx.IsInitialized = 1;
    Adapter->InlineCtx.OwnerAdapter = Adapter;
}

NTSTATUS InitTxIntrMitigateContext(_In_ PWIFI_ADAPTER Adapter)
{
    PPORT_COMMON_INFO portCommon = Adapter->PortCommonInfo;
    ULONG tag;

    if (g_TraceProvider.KeywordMask & 0x02) {
        LogSimple(g_TraceProvider.ContextPtr, 0x0F, &g_EtwProviderGuid);
    }

    tag = LookupNamedResource("TxIntrMitigate_Allocate");
    if (AllocateTrackedMemory(Adapter, tag, &portCommon->TxIntrMitigateContext, 0x20) != 0) {
        if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
            LogNamedEvent(g_TraceProvider.ContextPtr, 0x10, &g_EtwProviderGuid, "TxIntrMitigate_Allocate");
        }
        return STATUS_UNSUCCESSFUL;
    }

    if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
        LogNamedEvent(g_TraceProvider.ContextPtr, 0x11, &g_EtwProviderGuid, "TxIntrMitigate_Allocate");
    }
    return STATUS_SUCCESS;
}

VOID CleanupTxIntrMitigateContext(_In_ PWIFI_ADAPTER Adapter)
{
    if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
        LogNamedEvent(g_TraceProvider.ContextPtr, 0x12, &g_EtwProviderGuid, "TxIntrMitigate_Free");
    }

    if (Adapter->PortCommonInfo != NULL && Adapter->PortCommonInfo->TxIntrMitigateContext != NULL) {
        FreeTrackedMemory(Adapter->PortCommonInfo->TxIntrMitigateContext, 0x20);
        Adapter->PortCommonInfo->TxIntrMitigateContext = NULL;
    }

    if (g_TraceProvider.KeywordMask & 0x02) {
        LogSimple(g_TraceProvider.ContextPtr, 0x13, &g_EtwProviderGuid);
    }
}

// ================================================================
// Fase 1: Inicialización y limpieza de PORT_COMMON_INFO
// ================================================================
VOID CleanupAdapterContext_Phase1(_In_ PWIFI_ADAPTER Adapter)
{
    if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
        LogNamedEvent(g_TraceProvider.ContextPtr, 0x61, &g_EtwProviderGuid, "PortCommonInfoFreeMemory");
    }

    CleanupBatchIndicationContext(Adapter);
    CleanupChnlCommContext(Adapter);
    CleanupDot11dContext(Adapter);
    CleanupExtPwrInfoContext(Adapter);
    CleanupTxIntrMitigateContext(Adapter);

    if (Adapter->PortCommonInfo != NULL) {
        FreeTrackedMemory(Adapter->PortCommonInfo, sizeof(PORT_COMMON_INFO));
        Adapter->PortCommonInfo = NULL;
    }
}
NTSTATUS InitAdapterContext_Phase1(_In_ PWIFI_ADAPTER Adapter)
{
    ULONG tag = LookupNamedResource("PortCommonInfoAllocateMemoryWithCriticalInitialization");
    USHORT errTag = 0;
    if (AllocateTrackedMemory(Adapter, tag, (PVOID*)&Adapter->PortCommonInfo, sizeof(PORT_COMMON_INFO)) != 0 ||
        Adapter->PortCommonInfo == NULL)
    {
        if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
            LogNamedEvent(g_TraceProvider.ContextPtr, 0x58, &g_EtwProviderGuid, "PortCommonInfoAllocateMemoryWithCriticalInitialization");
        }
        return STATUS_UNSUCCESSFUL;
    }
    RtlZeroMemory(Adapter->PortCommonInfo, sizeof(PORT_COMMON_INFO));
    Adapter->PortCommonInfo->Adapter = Adapter;
    if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
        LogNamedEvent(g_TraceProvider.ContextPtr, 0x59, &g_EtwProviderGuid, "PortCommonInfoAllocateMemoryWithCriticalInitialization");
    }
    if (InitBatchIndicationContext(Adapter) != 0) { errTag = 0x5A; goto Fail; }
    if (InitChnlCommContext(Adapter) != 0) { errTag = 0x5B; goto Fail; }
    if (InitDot11dContext(Adapter) != 0) { errTag = 0x5D; goto Fail; }
    if (InitExtPwrInfoContext(Adapter) != 0) { errTag = 0x5E; goto Fail; }
    InitInlineAdapterContext(Adapter);
    if (InitTxIntrMitigateContext(Adapter) != 0) {
        if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
            LogNamedEvent(g_TraceProvider.ContextPtr, 0x60, &g_EtwProviderGuid, "PortCommonInfoAllocateMemoryWithCriticalInitialization");
        }
        CleanupAdapterContext_Phase1(Adapter);
        return STATUS_UNSUCCESSFUL;
    }
    InitializeListHead(&Adapter->PortCommonInfo->PortList_88E8);
    return STATUS_SUCCESS;
Fail:
    if (errTag != 0 && ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
        LogNamedEvent(g_TraceProvider.ContextPtr, errTag, &g_EtwProviderGuid, "PortCommonInfoAllocateMemoryWithCriticalInitialization");
    }
    CleanupAdapterContext_Phase1(Adapter);
    return STATUS_UNSUCCESSFUL;
}
// ================================================================
// Helper de Fase 2: Reserva y encadena bloques en MgntMemoryListHead
// ================================================================
static BOOLEAN RtAllocMgntTrackedBlock(
    _In_ PWIFI_ADAPTER Adapter,
    _Out_ PVOID* TargetField,
    _In_ ULONG         Size
)
{
    ULONG tag;
    PMGNT_TRACKED_BLOCK block = NULL;
    *TargetField = NULL;
    tag = LookupNamedResource("MgntAllocMemory");
    if (AllocateTrackedMemory(Adapter, tag, TargetField, Size) != 0 || *TargetField == NULL) {
        return FALSE;
    }
    RtlZeroMemory(*TargetField, Size);
    block = (PMGNT_TRACKED_BLOCK)(*TargetField);
    block->SelfPtr = block;
    block->Size = Size;
    InsertTailList(&Adapter->MgntMemoryListHead, &block->ListEntry);
    return TRUE;
}
// ================================================================
// Fase 2: Estructuras dinámicas de gestión (MGNT) y limpieza
// ================================================================
VOID CleanupAdapterContext_Phase2(_In_ PWIFI_ADAPTER Adapter)
{
    PUCHAR base_103250 = (PUCHAR)Adapter + 0x103250;
    ULONG  i;
    CleanupSubPhase2_B(Adapter);
    CleanupSubPhase2_A(Adapter);
    FUN_14009839c(Adapter);
    FUN_140171344(Adapter, 1, (PVOID)(ULONG_PTR)FUN_140171400);
    FUN_1400c1ce8(Adapter);
    FUN_1400c1b68(Adapter);
    // 1. Liberar 4 pares (Size, Buffer) consecutivos en +0x4CDFC8..+0x4CE000
    for (i = 0; i < 4; i++) {
        PUCHAR pairPtr = base_103250 + 0x4CDFC8 + (i * 0x10);
        ULONG  sz = *(PULONG)pairPtr;
        PVOID  buf = (PVOID)(pairPtr + 0x08);
        if (sz != 0 && buf != NULL) {
            FreeTrackedMemory(buf, sz);
            *(PULONG)pairPtr = 0;
        }
    }
    // 2. Liberar buffers de las 64 entradas STA/Peer (stride 0x5B0, offset +0x4C8)
    for (i = 0; i < 64; i++) {
        PUCHAR staFields = base_103250 + 0x4B73D8 + (i * 0x5B0);
        ULONG  sz1 = *(PULONG)(staFields + 0x08);
        ULONG  sz2 = *(PULONG)(staFields + 0x18);
        if (sz1 != 0) FreeTrackedMemory(*(PVOID*)staFields, sz1);
        if (sz2 != 0) FreeTrackedMemory(*(PVOID*)(staFields + 0x10), sz2);
    }

    // 3. Liberar contextos de puerto primario/secundario (+0x529A50 y +0x529A58)
    if (*(PVOID*)(base_103250 + 0x529A50) != NULL) {
        CleanupPrimaryPortEntry_529a50(*(PVOID*)(base_103250 + 0x529A50));
        *(PVOID*)(base_103250 + 0x529A50) = NULL;
    }

    if (*(PVOID*)(base_103250 + 0x529A58) != NULL) {
        FUN_140149048(*(PVOID*)(base_103250 + 0x529A58));
        FUN_140149458(Adapter);
        *(PVOID*)(base_103250 + 0x529A58) = NULL;
    }
    // 4. Vaciar y liberar todos los bloques encadenados en MgntMemoryListHead
    while (!IsListEmpty(&Adapter->MgntMemoryListHead)) {
        PLIST_ENTRY entry = RemoveHeadList(&Adapter->MgntMemoryListHead);
        PMGNT_TRACKED_BLOCK block = CONTAINING_RECORD(entry, MGNT_TRACKED_BLOCK, ListEntry);
        FreeTrackedMemory(block->SelfPtr, block->Size);
    }
    CleanupMgntContext(Adapter);
}
NTSTATUS InitAdapterContext_Phase2(_In_ PWIFI_ADAPTER Adapter)
{
    PUCHAR   base_103250 = (PUCHAR)Adapter + 0x103250;
    PUCHAR   base_62CF00 = (PUCHAR)Adapter + 0x62CF00;
    NTSTATUS status = STATUS_UNSUCCESSFUL;
    BOOLEAN  isPrimaryAdapter;
    InitializeListHead(&Adapter->MgntMemoryListHead);
    // 1. Reservar los 13 bloques dinámicos rastreados
    if (!RtAllocMgntTrackedBlock(Adapter, (PVOID*)(base_103250 + 0x5257E8), 0x0F80)) goto Fail;
    if (!RtAllocMgntTrackedBlock(Adapter, (PVOID*)(base_103250 + 0x4D0998), 0x00A8)) goto Fail;
    if (!RtAllocMgntTrackedBlock(Adapter, (PVOID*)(base_103250 + 0x5299F8), 0x1800)) goto Fail;
    if (!RtAllocMgntTrackedBlock(Adapter, (PVOID*)(base_103250 + 0x4B2A20), 400))    goto Fail;
    if (!RtAllocMgntTrackedBlock(Adapter, (PVOID*)(base_103250 + 0x4B2A28), 200))    goto Fail;
    if (!RtAllocMgntTrackedBlock(Adapter, (PVOID*)(base_103250 + 0x4B2A18), 0x00D8)) goto Fail;
    if (!RtAllocMgntTrackedBlock(Adapter, (PVOID*)(base_103250 + 0x529A18), 0x14A8)) goto Fail;
    if (!RtAllocMgntTrackedBlock(Adapter, (PVOID*)(base_103250 + 0x529A20), 0x3940)) goto Fail;
    if (!RtAllocMgntTrackedBlock(Adapter, (PVOID*)(base_103250 + 0x529A08), 0x0810)) goto Fail;
    if (!RtAllocMgntTrackedBlock(Adapter, (PVOID*)(base_103250 + 0x529A30), 0x0180)) goto Fail;
    if (!RtAllocMgntTrackedBlock(Adapter, (PVOID*)(base_62CF00 + 0x00A248), 0x1920)) goto Fail;
    if (!RtAllocMgntTrackedBlock(Adapter, (PVOID*)(base_103250 + 0x529B00), 0x1508)) goto Fail;
    if (!RtAllocMgntTrackedBlock(Adapter, (PVOID*)(base_62CF00 + 0x00A260), 0x1460)) goto Fail;
    // 2. Inicializar subcontextos funcionales de la Fase 2
    isPrimaryAdapter = (Adapter->PortCommonInfo != NULL && Adapter == Adapter->PortCommonInfo->Adapter);
    if (isPrimaryAdapter && InitPrimaryPortContext(Adapter) == NULL) {
        goto Fail;
    }
    if (!FUN_14017dbf0(Adapter)) goto Fail;
    if (!FUN_1400bfdec(Adapter)) goto Fail;
    if (!FUN_1400c0490(Adapter)) goto Fail;
    if (!FUN_1400bfcd4(Adapter)) goto Fail;
    if (isPrimaryAdapter) {
        if (FUN_1401489f4(Adapter) != 0) {
            goto Fail;
        }
    }
    else {
        *(PVOID*)(base_103250 + 0x529A58) = NULL;
    }
    status = FUN_140097524(Adapter);
    if (status != STATUS_SUCCESS) {
        goto Fail;
    }
    status = FUN_1401341b8(Adapter);
    if (status != STATUS_SUCCESS) {
        goto Fail;
    }
    return STATUS_SUCCESS;
Fail:
    CleanupAdapterContext_Phase2(Adapter);
    return status;
}
// ================================================================
// NdisAllocateAdapterMemory (FUN_140041ea8)
// ================================================================
NTSTATUS NdisAllocateAdapterMemory(
    _In_ NDIS_HANDLE    MiniportAdapterHandle,
    _Out_ PWIFI_ADAPTER* OutAdapter,
    _In_ SIZE_T         AdapterSize
)
{
    PWIFI_ADAPTER         adapter = NULL;
    PWIFI_ADAPTER_SUB_648 halData = NULL;
    ULONG                 tag;
    if (OutAdapter == NULL) {
        return STATUS_UNSUCCESSFUL;
    }
    *OutAdapter = NULL;
    tag = LookupNamedResource("N6PciAllocateAdapterSketchAndStoreHandle");
    if (AllocateTrackedMemory(NULL, tag, (PVOID*)&adapter, AdapterSize) != 0 || adapter == NULL) {
        if (ShouldLog(2) && (g_TraceProvider.KeywordMask & 0x02)) {
            LogSimple(g_TraceProvider.ContextPtr, 0x3D, &g_LogContext);
        }
        return STATUS_UNSUCCESSFUL;
    }
    RtlZeroMemory(adapter, AdapterSize);
    tag = LookupNamedResource("N6PciAllocateAdapterSketchAndStoreHandle");
    if (AllocateTrackedMemory(NULL, tag, (PVOID*)&halData, sizeof(WIFI_ADAPTER_SUB_648)) != 0 || halData == NULL) {
        if (ShouldLog(2) && (g_TraceProvider.KeywordMask & 0x02)) {
            LogSimple(g_TraceProvider.ContextPtr, 0x3E, &g_LogContext);
        }
        FreeTrackedMemory(adapter, AdapterSize);
        return STATUS_UNSUCCESSFUL;
    }
    RtlZeroMemory(halData, sizeof(WIFI_ADAPTER_SUB_648));
    halData->MiniportAdapterHandle = MiniportAdapterHandle;
    adapter->HalData = halData;
    *OutAdapter = adapter;
    return STATUS_SUCCESS;
}
// ================================================================
// AllocateAdapterContext (FUN_140041e18)
// ================================================================
NDIS_STATUS AllocateAdapterContext(
    _Out_ PWIFI_ADAPTER* OutAdapter,
    _In_ NDIS_HANDLE    MiniportAdapterHandle
)
{
    PWIFI_ADAPTER localAdapter = NULL;
    NTSTATUS      status;
    if (OutAdapter == NULL) {
        return NDIS_STATUS_FAILURE;
    }
    *OutAdapter = NULL;
    TraceAllocateAdapterStart();
    status = NdisAllocateAdapterMemory(MiniportAdapterHandle, &localAdapter, sizeof(WIFI_ADAPTER));
    if (status != STATUS_SUCCESS || localAdapter == NULL) {
        return NDIS_STATUS_FAILURE;
    }
    if (InitAdapterContext_Phase1(localAdapter) != STATUS_SUCCESS) {
        goto CleanupMemory;
    }
    if (InitAdapterContext_Phase2(localAdapter) != STATUS_SUCCESS) {
        CleanupAdapterContext_Phase1(localAdapter);
        goto CleanupMemory;
    }
    *OutAdapter = localAdapter;
    return NDIS_STATUS_SUCCESS;
CleanupMemory:
    if (localAdapter->HalData != NULL) {
        FreeTrackedMemory(localAdapter->HalData, sizeof(WIFI_ADAPTER_SUB_648));
    }
    FreeTrackedMemory(localAdapter, sizeof(WIFI_ADAPTER));
    return NDIS_STATUS_FAILURE;
}