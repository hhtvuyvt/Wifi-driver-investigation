// ================================================================
// driver_init_helpers.c — Subrutinas de inicialización temprana (DriverEntry)
// ================================================================

#include "include/driver.h"

extern VOID NTAPI EtwEnableCallback(
    _In_ LPCGUID SourceId,
    _In_ ULONG ControlCode,
    _In_ UCHAR Level,
    _In_ ULONGLONG MatchAnyKeyword,
    _In_ ULONGLONG MatchAllKeyword,
    _In_opt_ PEVENT_FILTER_DESCRIPTOR FilterData,
    _In_opt_ PVOID CallbackContext
);
extern VOID FUN_140032964(_In_ ULONG Microseconds);
extern VOID LogEventDword(_In_ PVOID Context, _In_ USHORT Id, _In_ LPCGUID Guid, _In_ ULONG Value);

// Punteros resueltos dinámicamente en LogEventInit
typedef NTSTATUS(NTAPI* PFN_PS_GET_VERSION)(PULONG, PULONG, PULONG, PUNICODE_STRING);
typedef NTSTATUS(NTAPI* PFN_ETW_REGISTER_CLASSIC)(LPCGUID, ULONG, PETWENABLECALLBACK, PVOID, PREGHANDLE);

typedef NTSTATUS(NTAPI* PFN_ETW_UNREGISTER)(REGHANDLE RegHandle);

static PFN_PS_GET_VERSION       g_pfnPsGetVersion = NULL;
static PVOID                    g_pfnWmiTraceMessage = NULL;
static PVOID                    g_pfnWmiQueryTraceInformation = NULL;
static PFN_ETW_REGISTER_CLASSIC g_pfnEtwRegister = NULL;
static PFN_ETW_UNREGISTER       g_pfnEtwUnregister = NULL;

// GUIDs reales de subcomponentes extraídos de .rdata (0x1404cf620 .. 0x1404cf670)
static const GUID g_SubCompGuid_0 = { 0xE62B367E, 0xB2F0, 0x4571,{ 0x8C, 0x6A, 0x35, 0x51, 0xA3, 0xA5, 0xA6, 0xB9 } };
static const GUID g_SubCompGuid_1 = { 0x429FFA43, 0x470C, 0x40C2,{ 0xB5, 0x52, 0x9C, 0xC2, 0x3C, 0x26, 0x38, 0xCA } };
static const GUID g_SubCompGuid_2 = { 0x1BB4A286, 0x2D36, 0x463B,{ 0xBE, 0xE4, 0x47, 0xD6, 0xBA, 0x05, 0xB5, 0xF8 } };
static const GUID g_SubCompGuid_3 = { 0x9F9D9E5B, 0x3854, 0x4B87,{ 0x8B, 0xC6, 0x4C, 0xE1, 0xF2, 0x84, 0xD3, 0x4B } };
static const GUID g_SubCompGuid_4 = { 0x7B99CAC3, 0x85DA, 0x419B,{ 0xA4, 0x6D, 0x45, 0x2D, 0x9E, 0x1D, 0x16, 0x59 } };
static const GUID g_SubCompGuid_5 = { 0x0D520601, 0xC0C1, 0x4A23,{ 0xA8, 0xD0, 0xCC, 0x5B, 0x8A, 0xC7, 0x75, 0x17 } };

// ================================================================
// InitDeviceContext (0x1400487e4)
// ================================================================
LPCGUID InitDeviceContext(_Out_ PDEVICE_SUB_COMPONENT SubComponentTable)
{
    const GUID* guids[6] = {
        &g_SubCompGuid_0, &g_SubCompGuid_1, &g_SubCompGuid_2,
        &g_SubCompGuid_3, &g_SubCompGuid_4, &g_SubCompGuid_5
    };
    ULONG i;

    if (SubComponentTable == NULL) {
        return NULL;
    }

    for (i = 0; i < 6; i++) {
        SubComponentTable[i].State = 0;
        SubComponentTable[i].ComponentGuid = guids[i];
        SubComponentTable[i].Context = (i < 5) ? (PVOID)g_DeviceContext.SubCompContexts[i] : NULL;
        SubComponentTable[i].Flags = 0;
        SubComponentTable[i].IsActive = 1;
    }

    return &g_SubCompGuid_5;
}

// ================================================================
// LogEventInit (0x140048a20)
// Resuelve dinámicamente las APIs de trazado ETW / WMI del kernel
// ================================================================
VOID LogEventInit(VOID)
{
    ULONG          majorVersion = 0;
    UNICODE_STRING routineName;

    RtlInitUnicodeString(&routineName, L"PsGetVersion");
    g_pfnPsGetVersion = (PFN_PS_GET_VERSION)(ULONG_PTR)MmGetSystemRoutineAddress(&routineName);

    RtlInitUnicodeString(&routineName, L"WmiTraceMessage");
    g_pfnWmiTraceMessage = MmGetSystemRoutineAddress(&routineName);

    RtlInitUnicodeString(&routineName, L"WmiQueryTraceInformation");
    g_pfnWmiQueryTraceInformation = MmGetSystemRoutineAddress(&routineName);

    g_OperationMode = 2;

    if (g_pfnPsGetVersion != NULL) {
        g_pfnPsGetVersion(&majorVersion, NULL, NULL, NULL);
    }

    if (majorVersion > 5) {
        RtlInitUnicodeString(&routineName, L"EtwRegisterClassicProvider");
        g_pfnEtwRegister = (PFN_ETW_REGISTER_CLASSIC)(ULONG_PTR)MmGetSystemRoutineAddress(&routineName);
        if (g_pfnEtwRegister != NULL) {
            RtlInitUnicodeString(&routineName, L"EtwUnregister");
            g_pfnEtwUnregister = (PFN_ETW_UNREGISTER)(ULONG_PTR)MmGetSystemRoutineAddress(&routineName);
            g_OperationMode = 4;
        }
    }
}

// ================================================================
// RegisterDevicesOrWmi (0x140ad2106)
// ================================================================
VOID RegisterDevicesOrWmi(VOID)
{
    PRTW_TRACE_PROVIDER_NODE node = (PRTW_TRACE_PROVIDER_NODE)&g_DeviceContext;

    if ((PVOID)g_TraceProvider.ContextPtr != (PVOID)&g_DeviceContext) {
        g_TraceProvider.ContextPtr = &g_DeviceContext;

        if (g_OperationMode == 4 && g_pfnEtwRegister != NULL) {
            while (node != NULL) {
                node->RegHandle = 0;
                if (node->ProviderGuid != NULL) {
                    g_pfnEtwRegister(
                        node->ProviderGuid,
                        0,
                        EtwEnableCallback,
                        node,
                        &node->RegHandle
                    );
                }
                node = node->NextNode;
            }
        }
    }
}

// ================================================================
// EtwRegisterIfNotRegistered (0x140041ce8)
// ================================================================
NTSTATUS EtwRegisterIfNotRegistered(
    _In_     LPCGUID            ProviderId,
    _In_opt_ PETWENABLECALLBACK EnableCallback,
    _In_opt_ PVOID              CallbackContext,
    _Out_    PREGHANDLE         RegHandle
)
{
    if (RegHandle == NULL) {
        return STATUS_INVALID_PARAMETER;
    }

    if (*RegHandle != 0) {
        return STATUS_SUCCESS;
    }

    return EtwRegister(ProviderId, EnableCallback, CallbackContext, RegHandle);
}

// ================================================================
// InitSubModuleDebugTable (FUN_140146ad8) & InitModuleA (0x140165bc0)
// ================================================================
static VOID InitSubModuleDebugTable(VOID)
{
    RtlZeroMemory(g_SubModuleDebugTable.StateData, sizeof(g_SubModuleDebugTable.StateData));
    g_SubModuleDebugTable.ModuleTags[0] = "[MANS]";
    g_SubModuleDebugTable.ModuleTags[1] = "[RTOS]";
    g_SubModuleDebugTable.ModuleTags[2] = "[ALM]";
    g_SubModuleDebugTable.ModuleTags[3] = "[PEM]";
    g_SubModuleDebugTable.ModuleTags[4] = "[CMPK]";
    g_SubModuleDebugTable.ModuleTags[5] = "[RAPD]";
    g_SubModuleDebugTable.ModuleTags[6] = "[TXPB]";
    g_SubModuleDebugTable.ModuleTags[7] = "[QUMG]";
}

VOID InitModuleA(VOID)
{
    if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
        LogSimple(g_TraceProvider.ContextPtr, 10, &g_EtwProviderGuid);
    }

    InitSubModuleDebugTable();

    g_GlobalRegDefaults.DefaultMode_08 = 2;
    g_GlobalRegDefaults.SubMode_0C = 0;
    g_GlobalRegDefaults.ByteFlag_0E = 0;
    g_GlobalRegDefaults.ZeroField_10 = 0;
    g_GlobalRegDefaults.ZeroField_18 = 0;
    g_GlobalRegDefaults.ZeroField_20 = 0;
    g_GlobalRegDefaults.EnableFlag_24 = 1;
    g_GlobalRegDefaults.ZeroField_2C = 0;
    g_GlobalRegDefaults.EnableFlag_34 = 1;
    g_GlobalRegDefaults.EnableFlag_38 = 1;
    g_GlobalRegDefaults.EnableFlag_3C = 1;
    g_GlobalRegDefaults.EnableFlag_40 = 1;
    g_GlobalRegDefaults.Padding_44 = 0;
    g_GlobalRegDefaults.ZeroField_48 = 0;
    g_GlobalRegDefaults.EnableFlag_60 = 1;

    g_GlobalHalSharedBuffer[0x04] = 0;
    *(PULONGLONG)(g_GlobalHalSharedBuffer + 0xFD8) = 0;
    *(PULONG)(g_GlobalHalSharedBuffer + 0xFE0) = 0;
}

// ================================================================
// InitModuleB (0x14047d5a0) & InitModuleC (0x14047bd80)
// ================================================================
VOID InitModuleB(VOID)
{
    g_GlobalLockCtx_B.Field_00 = 0;
    g_GlobalLockCtx_B.Field_08 = 0;
    g_GlobalLockCtx_B.Field_10 = 0;
    KeInitializeSpinLock(&g_GlobalLockCtx_B.Lock);
}

VOID InitModuleC(VOID)
{
    ULONG svnVersion = 0x6E27; // 28199 decimal
    UNICODE_STRING regPath;

    if (g_GlobalDriverState.RegistryPathBuffer[0] != L'\0') {
        RtlInitUnicodeString(&regPath, g_GlobalDriverState.RegistryPathBuffer);
        RtlWriteRegistryValue(
            RTL_REGISTRY_ABSOLUTE,
            regPath.Buffer,
            L"SVN_version",
            REG_DWORD,
            &svnVersion,
            sizeof(ULONG)
        );
    }
}

// ================================================================
// CleanupGlobalDebugContext (0x140147a28) & InitGlobalDebugContext
// ================================================================
VOID CleanupGlobalDebugContext(VOID)
{
    PRTW_GLOBAL_DEBUG_CONTEXT dbgCtx = g_GlobalDebugContext;
    KIRQL oldIrql;
    USHORT spinCount = 0;

    if (dbgCtx == NULL) {
        return;
    }

    oldIrql = KeAcquireSpinLockRaiseToDpc(&dbgCtx->Lock);
    dbgCtx->Flags &= ~1UL;
    dbgCtx->SavedIrql = oldIrql;
    KeReleaseSpinLock(&dbgCtx->Lock, oldIrql);

    oldIrql = KeAcquireSpinLockRaiseToDpc(&dbgCtx->Lock);
    while (TRUE) {
        dbgCtx->SavedIrql = oldIrql;
        if (dbgCtx->ActiveRefCount == 0) {
            break;
        }

        spinCount++;
        if ((spinCount % 100000) == 0 && ShouldLog(3) && (g_TraceProvider.KeywordMask & 0x02)) {
            LogEventDword(g_TraceProvider.ContextPtr, 0x4C, &g_EtwProviderGuid, (ULONG)dbgCtx->ActiveRefCount);
        }

        KeReleaseSpinLock(&dbgCtx->Lock, dbgCtx->SavedIrql);
        FUN_140032964(50); // Espera 50 us
        oldIrql = KeAcquireSpinLockRaiseToDpc(&dbgCtx->Lock);
    }

    g_GlobalDebugContext = NULL;
    KeReleaseSpinLock(&dbgCtx->Lock, dbgCtx->SavedIrql);

    while (!IsListEmpty(&dbgCtx->ListHead1) && dbgCtx->ListHead1.Flink != NULL) {
        PLIST_ENTRY entry = RemoveHeadList(&dbgCtx->ListHead1);
        dbgCtx->List1Count--;
        FreeTrackedMemory(entry, 0x1028);
    }

    while (!IsListEmpty(&dbgCtx->ListHead2) && dbgCtx->ListHead2.Flink != NULL) {
        PLIST_ENTRY entry = RemoveHeadList(&dbgCtx->ListHead2);
        dbgCtx->List2Count--;
        FreeTrackedMemory(entry, 0xA8);
    }
    while (!IsListEmpty(&dbgCtx->ListHead3) && dbgCtx->ListHead3.Flink != NULL) {
        PLIST_ENTRY entry = RemoveHeadList(&dbgCtx->ListHead3);
        dbgCtx->List3Count--;
        FreeTrackedMemory(entry, 0x128);
    }
    FreeTrackedMemory(dbgCtx, sizeof(RTW_GLOBAL_DEBUG_CONTEXT));
    if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
        LogSimple(g_TraceProvider.ContextPtr, 0x4D, &g_EtwProviderGuid);
    }
}
VOID InitGlobalDebugContext(VOID)
{
    PRTW_GLOBAL_DEBUG_CONTEXT dbgCtx = NULL;
    ULONG tag;
    ULONG allocStatus;
    KIRQL oldIrql;
    if (g_GlobalDebugContext != NULL) {
        if (ShouldLog(3) && (g_TraceProvider.KeywordMask & 0x02)) {
            LogSimple(g_TraceProvider.ContextPtr, 0x48, &g_EtwProviderGuid);
        }
        CleanupGlobalDebugContext();
        g_GlobalDebugContext = NULL;
    }
    tag = LookupNamedResource("global_dbg_init");
    allocStatus = AllocateTrackedMemory(NULL, tag, (PVOID*)&dbgCtx, sizeof(RTW_GLOBAL_DEBUG_CONTEXT));
    if (allocStatus == 0 && dbgCtx != NULL) {
        RtlZeroMemory(dbgCtx, sizeof(RTW_GLOBAL_DEBUG_CONTEXT));
        KeInitializeSpinLock(&dbgCtx->Lock);
        oldIrql = KeAcquireSpinLockRaiseToDpc(&dbgCtx->Lock);
        dbgCtx->SavedIrql = oldIrql;
        InitializeListHead(&dbgCtx->ListHead1);
        InitializeListHead(&dbgCtx->ListHead2);
        InitializeListHead(&dbgCtx->ListHead3);
        dbgCtx->Flags |= 1;
        KeReleaseSpinLock(&dbgCtx->Lock, dbgCtx->SavedIrql);
        g_GlobalDebugContext = dbgCtx;
        if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
            LogSimple(g_TraceProvider.ContextPtr, 0x4A, &g_EtwProviderGuid);
        }
    }
    else {
        if (ShouldLog(3) && (g_TraceProvider.KeywordMask & 0x02)) {
            LogEventNoName(g_TraceProvider.ContextPtr, 0x49, &g_EtwProviderGuid, allocStatus);
            LogEventNoName(g_TraceProvider.ContextPtr, 0x4B, &g_EtwProviderGuid, allocStatus);
        }
        CleanupGlobalDebugContext();
    }
}

// ================================================================
// CleanupCallbackState (0x140ad2190)
// Desregistra todos los proveedores ETW/WMI registrados en RegisterDevicesOrWmi
// ================================================================
VOID CleanupCallbackState(VOID)
{
    PRTW_TRACE_PROVIDER_NODE node;

    if ((PVOID)g_TraceProvider.ContextPtr != (PVOID)&g_TraceProvider) {
        node = (PRTW_TRACE_PROVIDER_NODE)g_TraceProvider.ContextPtr;

        if (g_OperationMode == 4 && g_pfnEtwUnregister != NULL) {
            while (node != NULL) {
                if (node->RegHandle != 0) {
                    g_pfnEtwUnregister(node->RegHandle);
                    node->RegHandle = 0;
                }
                node = node->NextNode;
            }
        }
        else if (g_OperationMode == 2 && node != NULL) {
            IoWMIRegistrationControl((PDEVICE_OBJECT)node, 0x80000002);
        }

        g_TraceProvider.ContextPtr = &g_TraceProvider;
    }
}
