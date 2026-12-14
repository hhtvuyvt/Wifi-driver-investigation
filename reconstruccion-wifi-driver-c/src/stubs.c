// ================================================================
// stubs.c — Placeholders temporales para subrutinas pendientes de análisis
// ================================================================

#include "include/driver.h"

// ── Inicialización temprana y ETW (pendientes) ───────────
VOID Stub_DevicePnP_CancelOidHandler(VOID) {}

VOID NTAPI EtwEnableCallback(
    _In_ LPCGUID SourceId,
    _In_ ULONG ControlCode,
    _In_ UCHAR Level,
    _In_ ULONGLONG MatchAnyKeyword,
    _In_ ULONGLONG MatchAllKeyword,
    _In_opt_ PEVENT_FILTER_DESCRIPTOR FilterData,
    _In_opt_ PVOID CallbackContext
)
{
    UNREFERENCED_PARAMETER(SourceId);
    UNREFERENCED_PARAMETER(ControlCode);
    UNREFERENCED_PARAMETER(Level);
    UNREFERENCED_PARAMETER(MatchAnyKeyword);
    UNREFERENCED_PARAMETER(MatchAllKeyword);
    UNREFERENCED_PARAMETER(FilterData);
    UNREFERENCED_PARAMETER(CallbackContext);
}

VOID WPP_SF_c(_In_ PVOID Context, _In_ USHORT Id, _In_ LPCGUID Guid, _In_ CHAR Value)
{
    UNREFERENCED_PARAMETER(Context);
    UNREFERENCED_PARAMETER(Id);
    UNREFERENCED_PARAMETER(Guid);
    UNREFERENCED_PARAMETER(Value);
}


VOID LogEventDword(_In_ PVOID Context, _In_ USHORT Id, _In_ LPCGUID Guid, _In_ ULONG Value)
{
    UNREFERENCED_PARAMETER(Context);
    UNREFERENCED_PARAMETER(Id);
    UNREFERENCED_PARAMETER(Guid);
    UNREFERENCED_PARAMETER(Value);
}

VOID WPP_SF_L(_In_ PVOID Context, _In_ USHORT Id, _In_ LPCGUID Guid, _In_ LONG Value)
{
    UNREFERENCED_PARAMETER(Context);
    UNREFERENCED_PARAMETER(Id);
    UNREFERENCED_PARAMETER(Guid);
    UNREFERENCED_PARAMETER(Value);
}

// ── NDIS Miniport Handlers base (WDI 1.1.9) ───────────────
NDIS_STATUS SetOptionsHandler(
    _In_ NDIS_HANDLE NdisDriverHandle,
    _In_ NDIS_HANDLE DriverContext
)
{
    UNREFERENCED_PARAMETER(NdisDriverHandle);
    UNREFERENCED_PARAMETER(DriverContext);
    return NDIS_STATUS_SUCCESS;
}

VOID MiniportHaltEx(
    _In_ NDIS_HANDLE      MiniportAdapterContext,
    _In_ NDIS_HALT_ACTION HaltAction
)
{
    UNREFERENCED_PARAMETER(MiniportAdapterContext);
    UNREFERENCED_PARAMETER(HaltAction);
}

VOID DevicePnPEventNotifyHandler(
    _In_ NDIS_HANDLE           MiniportAdapterContext,
    _In_ PNET_DEVICE_PNP_EVENT NetDevicePnPEvent
)
{
    UNREFERENCED_PARAMETER(MiniportAdapterContext);
    UNREFERENCED_PARAMETER(NetDevicePnPEvent);
}

NDIS_STATUS MiniportResetEx(
    _In_  NDIS_HANDLE MiniportAdapterContext,
    _Out_ PBOOLEAN    AddressingReset
)
{
    UNREFERENCED_PARAMETER(MiniportAdapterContext);
    if (AddressingReset != NULL) *AddressingReset = FALSE;
    return NDIS_STATUS_SUCCESS;
}

NDIS_STATUS MiniportOidRequest(
    _In_ NDIS_HANDLE       MiniportAdapterContext,
    _In_ PNDIS_OID_REQUEST OidRequest
)
{
    UNREFERENCED_PARAMETER(MiniportAdapterContext);
    UNREFERENCED_PARAMETER(OidRequest);
    return NDIS_STATUS_NOT_SUPPORTED;
}

NDIS_STATUS MiniportDirectOidRequest(
    _In_ NDIS_HANDLE       MiniportAdapterContext,
    _In_ PNDIS_OID_REQUEST OidRequest
)
{
    UNREFERENCED_PARAMETER(MiniportAdapterContext);
    UNREFERENCED_PARAMETER(OidRequest);
    return NDIS_STATUS_NOT_SUPPORTED;
}

VOID MiniportShutdownEx(
    _In_ NDIS_HANDLE          MiniportAdapterContext,
    _In_ NDIS_SHUTDOWN_ACTION ShutdownAction
)
{
    UNREFERENCED_PARAMETER(MiniportAdapterContext);
    UNREFERENCED_PARAMETER(ShutdownAction);
}

NDIS_STATUS RtwInternalRegisterWdiMiniport(
    _In_  PRTW_GLOBAL_DRIVER_CONTEXT              GlobalContext,
    _In_  PNDIS_MINIPORT_DRIVER_CHARACTERISTICS   NdisChars,
    _In_  PNDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS WdiChars,
    _Out_ PNDIS_HANDLE                            NdisDriverHandle
)
{
    return NdisMRegisterWdiMiniportDriver(
        GlobalContext->DriverObject,
        NULL,
        NULL,
        NdisChars,
        WdiChars,
        NdisDriverHandle
    );
}

// ── WDI TAL Callbacks pendientes ──────────────────────────
VOID WdiFreeAdapter(_In_ NDIS_HANDLE MiniportAdapterContext)
{
    UNREFERENCED_PARAMETER(MiniportAdapterContext);
}

NDIS_STATUS WdiOpenAdapter(
    _In_ NDIS_HANDLE               MiniportAdapterContext,
    _In_ PNDIS_WDI_INIT_PARAMETERS OpenParameters
)
{
    UNREFERENCED_PARAMETER(MiniportAdapterContext);
    UNREFERENCED_PARAMETER(OpenParameters);
    return NDIS_STATUS_NOT_SUPPORTED;
}

NDIS_STATUS WdiCloseAdapter(_In_ NDIS_HANDLE MiniportAdapterContext)
{
    UNREFERENCED_PARAMETER(MiniportAdapterContext);
    return NDIS_STATUS_SUCCESS;
}

NDIS_STATUS WdiTalTxRxInitialize(
    _In_    NDIS_HANDLE                      MiniportAdapterContext,
    _In_    NDIS_HANDLE                      NdisMiniportDataPathHandle,
    _In_    PNDIS_WDI_DATA_API               NdisWdiDataPathApi,
    _Out_   PTAL_TXRX_HANDLE                 pMiniportTalTxRxContext,
    _Inout_ PNDIS_MINIPORT_WDI_DATA_HANDLERS pMiniportDataHandlers,
    _Out_   UINT32* pMiniportWdiFrameMetadataExtraSpace
)
{
    UNREFERENCED_PARAMETER(MiniportAdapterContext);
    UNREFERENCED_PARAMETER(NdisMiniportDataPathHandle);
    UNREFERENCED_PARAMETER(NdisWdiDataPathApi);
    UNREFERENCED_PARAMETER(pMiniportDataHandlers);

    if (pMiniportTalTxRxContext != NULL) {
        *pMiniportTalTxRxContext = NULL;
    }
    if (pMiniportWdiFrameMetadataExtraSpace != NULL) {
        *pMiniportWdiFrameMetadataExtraSpace = 0;
    }

    return NDIS_STATUS_NOT_SUPPORTED;
}

VOID WdiTalTxRxDeinitialize(_In_ NDIS_HANDLE MiniportAdapterContext)
{
    UNREFERENCED_PARAMETER(MiniportAdapterContext);
}

NDIS_STATUS WdiHangDiagnose(
    _In_  NDIS_HANDLE    MiniportDriverContext,
    _In_  eDiagnoseLevel DiagnoseLevel,
    _In_  UINT32         BufferSize,
    _Out_ UINT8* FirmwareBlob,
    _Out_ UINT32* pOutputSize
)
{
    UNREFERENCED_PARAMETER(MiniportDriverContext);
    UNREFERENCED_PARAMETER(DiagnoseLevel);
    UNREFERENCED_PARAMETER(BufferSize);
    UNREFERENCED_PARAMETER(FirmwareBlob);
    if (pOutputSize != NULL) *pOutputSize = 0;
    return NDIS_STATUS_SUCCESS;
}

NDIS_STATUS WdiStartOperation(_In_ NDIS_HANDLE MiniportAdapterContext)
{
    UNREFERENCED_PARAMETER(MiniportAdapterContext);
    return NDIS_STATUS_NOT_SUPPORTED;
}

NDIS_STATUS WdiStopOperation(_In_ NDIS_HANDLE MiniportAdapterContext)
{
    UNREFERENCED_PARAMETER(MiniportAdapterContext);
    return NDIS_STATUS_SUCCESS;
}

// ── Reserva de memoria, recursos y WorkItems ──────────────
PVOID AllocInitialResource(VOID) { return NULL; }

VOID InitializePlatformWorkItem(
    _In_     PWIFI_ADAPTER      Adapter,
    _Out_    PRTW_WORK_ITEM_CTX WorkItemCtx,
    _In_     PVOID              Callback,
    _In_opt_ PVOID              Context,
    _In_opt_ PCSTR              Name
)
{
    UNREFERENCED_PARAMETER(Adapter);
    UNREFERENCED_PARAMETER(WorkItemCtx);
    UNREFERENCED_PARAMETER(Callback);
    UNREFERENCED_PARAMETER(Context);
    UNREFERENCED_PARAMETER(Name);
}

// ── Subrutinas de Hardware PCIe / HAL pendientes ──────────
VOID     InitPostDeviceCreation(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
VOID     InitComponentA(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
VOID     InitComponentB(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
NTSTATUS InitHwStep1(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); return STATUS_SUCCESS; }
BOOLEAN  PciCheckDevice(_In_ PNDIS_HANDLE MiniportHandlePtr) { UNREFERENCED_PARAMETER(MiniportHandlePtr); return FALSE; }

BOOLEAN CheckResourceAvailability(_In_ PWIFI_ADAPTER Adapter, _In_ USHORT ChipType) { 
    UNREFERENCED_PARAMETER(Adapter); 
    UNREFERENCED_PARAMETER(ChipType); 
    return FALSE; 
}
VOID     InitPreHw(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
VOID     InitPrePhy(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }

NTSTATUS RtwInitHardwarePhase4(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); return STATUS_NOT_SUPPORTED; }
VOID     InitPhyMac(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
VOID     InitComponentC(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
VOID     InitComponentD(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
VOID     InitComponentE(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
VOID     InitComponentF(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
VOID     InitComponentG(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
VOID     InitComponentH(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
VOID     InitComponentI(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
VOID     InitComponentJ(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
VOID     InitComponentK(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
VOID     InitComponentL(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
VOID     InitPrePciCheck(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
NTSTATUS PciValidate(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); return STATUS_SUCCESS; }
VOID     InitPlatformWorkItemsAndTimers(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
VOID     PrePostInit(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
NTSTATUS PostInitFinal(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); return STATUS_SUCCESS; }
VOID     InitConditionalA(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
VOID     InitConditionalB(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
VOID     InitConditionalC(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
VOID     InitConditionalD(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
VOID RtRollbackAndCleanupAdapterResources(
    _In_ PWIFI_ADAPTER          Adapter,
    _In_ PADAPTER_STATE_MACHINE StateSnapshot
)
{
    UNREFERENCED_PARAMETER(Adapter);
    UNREFERENCED_PARAMETER(StateSnapshot);
}
// ── Callbacks de hilos del adaptador (pendientes) ─────────
VOID RxHandleInterruptThreadProc(_In_ PRTW_THREAD_CTX ThreadCtx) { UNREFERENCED_PARAMETER(ThreadCtx); }
VOID InterruptThreadProc(_In_ PRTW_THREAD_CTX ThreadCtx) { UNREFERENCED_PARAMETER(ThreadCtx); }
VOID WdiTaskThreadProc(_In_ PRTW_THREAD_CTX ThreadCtx) { UNREFERENCED_PARAMETER(ThreadCtx); }
VOID WdiPropertyThreadProc(_In_ PRTW_THREAD_CTX ThreadCtx) { UNREFERENCED_PARAMETER(ThreadCtx); }
VOID PnpWorkItemCallback(_In_ PVOID Context) { UNREFERENCED_PARAMETER(Context); }
// ── Stubs de WdiOpenAdapterWorker (wdi_open_worker.obj) ───
NTSTATUS InitDmaScatterGather(
    _In_  PWIFI_ADAPTER Adapter,
    _Out_ PULONG        OutErr,
    _Out_ PULONG        OutDetail
)
{
    UNREFERENCED_PARAMETER(Adapter);
    if (OutErr != NULL) *OutErr = 0;
    if (OutDetail != NULL) *OutDetail = 0;
    return STATUS_SUCCESS;
}
NTSTATUS FUN_1400F6F30(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); return STATUS_SUCCESS; }
VOID     FUN_140042690(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
NTSTATUS FUN_140045694(
    _In_  PWIFI_ADAPTER Adapter,
    _Out_ PULONG        OutErr,
    _Out_ PULONG        OutDetail
)
{
    UNREFERENCED_PARAMETER(Adapter);
    if (OutErr != NULL) *OutErr = 0;
    if (OutDetail != NULL) *OutDetail = 0;
    return STATUS_SUCCESS;
}
VOID FUN_140032964(_In_ ULONG Microseconds) { UNREFERENCED_PARAMETER(Microseconds); }
VOID FUN_1400F803C(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
NTSTATUS NTAPI FUN_140045010(
    _In_ LPCGUID SettingGuid,
    _In_reads_bytes_(ValueLength) PVOID Value,
    _In_ ULONG ValueLength,
    _Inout_opt_ PVOID Context
)
{
    UNREFERENCED_PARAMETER(SettingGuid);
    UNREFERENCED_PARAMETER(Value);
    UNREFERENCED_PARAMETER(ValueLength);
    UNREFERENCED_PARAMETER(Context);
    return STATUS_SUCCESS;
}
NTSTATUS NTAPI FUN_140046C30(
    _In_ LPCGUID SettingGuid,
    _In_reads_bytes_(ValueLength) PVOID Value,
    _In_ ULONG ValueLength,
    _Inout_opt_ PVOID Context
)
{
    UNREFERENCED_PARAMETER(SettingGuid);
    UNREFERENCED_PARAMETER(Value);
    UNREFERENCED_PARAMETER(ValueLength);
    UNREFERENCED_PARAMETER(Context);
    return STATUS_SUCCESS;
}
VOID     FUN_1400EA88C(_In_ PWIFI_ADAPTER Adapter, _In_ PVOID Param) { UNREFERENCED_PARAMETER(Adapter); UNREFERENCED_PARAMETER(Param); }
NTSTATUS FUN_1400338A4(_In_ PWIFI_ADAPTER Adapter, _In_ NDIS_HANDLE MiniportHandle) { UNREFERENCED_PARAMETER(Adapter); UNREFERENCED_PARAMETER(MiniportHandle); return STATUS_SUCCESS; }
VOID     FUN_1401A5E08(_In_ PVOID Context) { UNREFERENCED_PARAMETER(Context); }
VOID     FUN_14003D484(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
NTSTATUS FUN_14015AA70(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); return STATUS_SUCCESS; }
NTSTATUS FUN_140008F4C(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); return STATUS_SUCCESS; }
VOID     FUN_140479DE0(VOID) {}
VOID FUN_14005DE40(
    _In_ PWIFI_ADAPTER Adapter,
    _In_ PVOID         Context,
    _In_ ULONG         Arg3,
    _In_ UCHAR         Arg4
)
{
    UNREFERENCED_PARAMETER(Adapter);
    UNREFERENCED_PARAMETER(Context);
    UNREFERENCED_PARAMETER(Arg3);
    UNREFERENCED_PARAMETER(Arg4);
}
VOID RtSignalWdiTaskCompleted(_In_ PWIFI_ADAPTER Adapter, _In_ ULONG TaskId)
{
    UNREFERENCED_PARAMETER(Adapter);
    UNREFERENCED_PARAMETER(TaskId);
}
// ── Stubs de WaitFirmwareResponse (wait_firmware.obj) ─────
VOID FUN_1403DA3F8(_In_ PVOID CommandContext, _In_ ULONG CommandId, _In_ PVOID Param)
{
    UNREFERENCED_PARAMETER(CommandContext);
    UNREFERENCED_PARAMETER(CommandId);
    UNREFERENCED_PARAMETER(Param);
}
BOOLEAN  FUN_1401DA590(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); return FALSE; }
INT      FUN_140103974(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); return 0; }
PVOID    FUN_1401DA720(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); return NULL; }
NTSTATUS FUN_1401DA400(_In_ PWIFI_ADAPTER Adapter, _In_ PVOID Buffer, _In_ UCHAR Mode)
{
    UNREFERENCED_PARAMETER(Adapter);
    UNREFERENCED_PARAMETER(Buffer);
    UNREFERENCED_PARAMETER(Mode);
    return STATUS_SUCCESS;
}
VOID FUN_1401DA868(_In_ PWIFI_ADAPTER Adapter, _In_ PVOID Buffer)
{
    UNREFERENCED_PARAMETER(Adapter);
    UNREFERENCED_PARAMETER(Buffer);
}
VOID AcquireDriverLock(_In_ PWIFI_ADAPTER Adapter, _In_ ULONG LockType, _In_ PCSTR FileName, _In_ ULONG Line)
{
    UNREFERENCED_PARAMETER(Adapter);
    UNREFERENCED_PARAMETER(LockType);
    UNREFERENCED_PARAMETER(FileName);
    UNREFERENCED_PARAMETER(Line);
}
VOID ReleaseDriverLock(_In_ PWIFI_ADAPTER Adapter, _In_ ULONG LockType, _In_ PCSTR FileName, _In_ ULONG Line)
{
    UNREFERENCED_PARAMETER(Adapter);
    UNREFERENCED_PARAMETER(LockType);
    UNREFERENCED_PARAMETER(FileName);
    UNREFERENCED_PARAMETER(Line);
}
VOID      RtFlushRxIndicateQueue(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
VOID      FUN_1400CB590(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
VOID      FUN_1400BA2DC(_In_ PWIFI_ADAPTER Adapter, _In_ UCHAR Mode) { UNREFERENCED_PARAMETER(Adapter); UNREFERENCED_PARAMETER(Mode); }
VOID      FUN_140199CD4(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
ULONGLONG FUN_140030CD4(VOID) { return 0; }
VOID      FUN_140188AE4(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
VOID FUN_14011AE48(_In_ PWIFI_ADAPTER Adapter, _In_ UCHAR Arg1, _In_ ULONG FlagMask, _In_ ULONG LineTag)
{
    UNREFERENCED_PARAMETER(Adapter);
    UNREFERENCED_PARAMETER(Arg1);
    UNREFERENCED_PARAMETER(FlagMask);
    UNREFERENCED_PARAMETER(LineTag);
}

// ── Stubs temporales para AllocateAdapterContext ──────────
VOID     FUN_14015f75c(VOID) {}

VOID FUN_140030ba4(_In_ PVOID Buffer, _In_ SIZE_T Size)
{
    UNREFERENCED_PARAMETER(Size);
    if (Buffer != NULL) {
        ExFreePoolWithTag(Buffer, 'RtwM');
    }
}

// ── Stubs de Profundidad 2 para adapter_context.obj ───────
VOID     TraceAllocateAdapterStart(VOID) {}
VOID     InitDot11dContextFields(_In_ PVOID Dot11dContext) { UNREFERENCED_PARAMETER(Dot11dContext); }
VOID     InitExtPwrInfoFields(_In_ PVOID ExtPwrInfoContext) { UNREFERENCED_PARAMETER(ExtPwrInfoContext); }

PVOID    InitPrimaryPortContext(_In_ PWIFI_ADAPTER Adapter) { return Adapter; }
VOID     CleanupPrimaryPortContext(_In_ PVOID PortCtx) { UNREFERENCED_PARAMETER(PortCtx); }
BOOLEAN  FUN_14017dbf0(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); return TRUE; }
VOID     CleanupMgntContext(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
BOOLEAN  FUN_1400bfdec(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); return TRUE; }
BOOLEAN  FUN_1400c0490(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); return TRUE; }
BOOLEAN  FUN_1400bfcd4(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); return TRUE; }
NTSTATUS FUN_1401489f4(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); return STATUS_SUCCESS; }
VOID     FUN_140149048(_In_ PVOID SubCtx) { UNREFERENCED_PARAMETER(SubCtx); }
VOID     FUN_140149458(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
NTSTATUS FUN_140097524(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); return STATUS_SUCCESS; }
VOID     CleanupSubPhase2_A(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
NTSTATUS FUN_1401341b8(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); return STATUS_SUCCESS; }
VOID     CleanupSubPhase2_B(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
VOID     FUN_14009839c(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
VOID     FUN_140171344(_In_ PWIFI_ADAPTER Adapter, _In_ UCHAR Flag, _In_ PVOID Callback) { UNREFERENCED_PARAMETER(Adapter); UNREFERENCED_PARAMETER(Flag); UNREFERENCED_PARAMETER(Callback); }
VOID     FUN_140171400(VOID) {}
VOID     FUN_1400c1ce8(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
VOID     FUN_1400c1b68(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
VOID     CleanupPrimaryPortEntry_529a50(_In_ PVOID Ctx) { UNREFERENCED_PARAMETER(Ctx); }

// ── Stubs de Nivel 6 para pci_bus.obj ─────────────────────
NTSTATUS RtwConfigurePciCacheLineSize(
    _In_  PWIFI_ADAPTER      Adapter,
    _In_  PPCI_COMMON_CONFIG PciConfig,
    _In_  UCHAR              CacheLineSize,
    _Out_ PULONG             OutErrorCode,
    _Out_ PULONG             OutErrorValue
)
{
    UNREFERENCED_PARAMETER(Adapter);
    UNREFERENCED_PARAMETER(PciConfig);
    UNREFERENCED_PARAMETER(CacheLineSize);
    if (OutErrorCode != NULL) *OutErrorCode = 0;
    if (OutErrorValue != NULL) *OutErrorValue = 0;
    return STATUS_SUCCESS;
}

NTSTATUS RtwQueryPcieClockPowerMgmt(
    _In_  PWIFI_ADAPTER Adapter,
    _Out_ PULONG        OutErrorCode,
    _Out_ PULONG        OutErrorValue,
    _Out_ PBOOLEAN      OutClockPmEnabled
)
{
    UNREFERENCED_PARAMETER(Adapter);
    if (OutErrorCode != NULL) *OutErrorCode = 0;
    if (OutErrorValue != NULL) *OutErrorValue = 0;
    if (OutClockPmEnabled != NULL) *OutClockPmEnabled = FALSE;
    return STATUS_SUCCESS;
}

NTSTATUS FUN_1400419ec(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); return STATUS_SUCCESS; }

VOID FUN_140041458(
    _In_  PWIFI_ADAPTER Adapter,
    _In_  USHORT        VendorId,
    _In_  USHORT        DeviceId,
    _In_  UCHAR         InterruptLine,
    _In_  UCHAR         Arg5,
    _In_  CHAR          Arg6,
    _In_  UCHAR         Arg7,
    _Out_ PUCHAR        OutBus,
    _Out_ PUCHAR        OutDev,
    _Out_ PUCHAR        OutFunc
)
{
    UNREFERENCED_PARAMETER(Adapter); UNREFERENCED_PARAMETER(VendorId);
    UNREFERENCED_PARAMETER(DeviceId); UNREFERENCED_PARAMETER(InterruptLine);
    UNREFERENCED_PARAMETER(Arg5); UNREFERENCED_PARAMETER(Arg6); UNREFERENCED_PARAMETER(Arg7);
    if (OutBus != NULL) *OutBus = 0xFF;
    if (OutDev != NULL) *OutDev = 0xFF;
    if (OutFunc != NULL) *OutFunc = 0xFF;
}

ULONG     FUN_14000b474(_In_ PWIFI_ADAPTER Adapter, _In_ UCHAR Bus, _In_ UCHAR Dev, _In_ UCHAR Func, _In_ ULONG Offset) { UNREFERENCED_PARAMETER(Adapter); UNREFERENCED_PARAMETER(Bus); UNREFERENCED_PARAMETER(Dev); UNREFERENCED_PARAMETER(Func); UNREFERENCED_PARAMETER(Offset); return 0; }
VOID      FUN_140043074(_In_ PWIFI_ADAPTER Adapter) { UNREFERENCED_PARAMETER(Adapter); }
ULONG_PTR FUN_140041088(_In_ PWIFI_ADAPTER Adapter, _In_ UCHAR Bus, _In_ UCHAR Dev, _In_ UCHAR Func) { UNREFERENCED_PARAMETER(Adapter); UNREFERENCED_PARAMETER(Bus); UNREFERENCED_PARAMETER(Dev); UNREFERENCED_PARAMETER(Func); return 0; }
VOID      FUN_1400417c8(_In_ PWIFI_ADAPTER Adapter, _In_ PUCHAR AspmState, _Out_ PUSHORT OutCap) { UNREFERENCED_PARAMETER(Adapter); UNREFERENCED_PARAMETER(AspmState); if (OutCap != NULL) *OutCap = 0; }
VOID      WPP_SF_DDDDDD(_In_ PVOID Context, _In_ USHORT Id, _In_ LPCGUID Guid, _In_ ULONG Val) { UNREFERENCED_PARAMETER(Context); UNREFERENCED_PARAMETER(Id); UNREFERENCED_PARAMETER(Guid); UNREFERENCED_PARAMETER(Val); }