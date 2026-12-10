// ================================================================
// registration.c — Registro del Miniport NDIS 6.50 y WDI 1.1.9
// ================================================================

#include "include/driver.h"

#define RTW_WDI_VERSION_1_1_9 0x00010109

// ── Prototipos de handlers NDIS activos en WDI ──
// (MiniportDriverUnload ya viene declarado en cleanup.h)
MINIPORT_SET_OPTIONS             SetOptionsHandler;
MINIPORT_OID_REQUEST             MiniportOidRequest;
MINIPORT_RESET                   MiniportResetEx;
MINIPORT_DEVICE_PNP_EVENT_NOTIFY DevicePnPEventNotifyHandler;
MINIPORT_SHUTDOWN                MiniportShutdownEx;
MINIPORT_DIRECT_OID_REQUEST      MiniportDirectOidRequest;
VOID                             Stub_DevicePnP_CancelOidHandler(VOID);

// ── Prototipos de handlers WDI (TAL) ──
MINIPORT_WDI_ALLOCATE_ADAPTER           WdiAllocateAdapter;
MINIPORT_WDI_FREE_ADAPTER               WdiFreeAdapter;
MINIPORT_WDI_OPEN_ADAPTER               WdiOpenAdapter;
MINIPORT_WDI_CLOSE_ADAPTER              WdiCloseAdapter;
MINIPORT_WDI_TAL_TXRX_INITIALIZE        WdiTalTxRxInitialize;
MINIPORT_WDI_TAL_TXRX_DEINITIALIZE      WdiTalTxRxDeinitialize;
MINIPORT_WDI_HANG_DIAGNOSE_HANDLER      WdiHangDiagnose;
MINIPORT_WDI_START_OPERATION_HANDLER    WdiStartOperation;
MINIPORT_WDI_STOP_OPERATION_HANDLER     WdiStopOperation;

// ================================================================
// RtwRegisterMiniportWrapper
// ================================================================
NDIS_STATUS RtwRegisterMiniportWrapper(
    _In_    PDRIVER_OBJECT                        DriverObject,
    _In_    PCUNICODE_STRING                      RegistryPath,
    _Inout_ PNDIS_MINIPORT_DRIVER_CHARACTERISTICS NdisChars
)
{
    NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS wdiChars;

    UNREFERENCED_PARAMETER(DriverObject);
    UNREFERENCED_PARAMETER(RegistryPath);

    // 1. Configurar estructura WDI 1.1.9
    RtlZeroMemory(&wdiChars, sizeof(wdiChars));
    wdiChars.Header.Type = (UCHAR)NDIS_OBJECT_TYPE_MINIPORT_WDI_CHARACTERISTICS; // 0xC0
    wdiChars.Header.Revision = NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS_REVISION_1; // 1
    wdiChars.Header.Size = (USHORT)NDIS_SIZEOF_MINIPORT_WDI_CHARACTERISTICS_REVISION_1; // 0x70
    wdiChars.WdiVersion = RTW_WDI_VERSION_1_1_9; // 0x10109

    wdiChars.AllocateAdapterHandler = WdiAllocateAdapter;
    wdiChars.FreeAdapterHandler = WdiFreeAdapter;
    wdiChars.OpenAdapterHandler = WdiOpenAdapter;
    wdiChars.CloseAdapterHandler = WdiCloseAdapter;
    wdiChars.TalTxRxInitializeHandler = WdiTalTxRxInitialize;
    wdiChars.TalTxRxDeinitializeHandler = WdiTalTxRxDeinitialize;
    wdiChars.HangDiagnoseHandler = WdiHangDiagnose;
    wdiChars.StartOperationHandler = WdiStartOperation;
    wdiChars.StopOperationHandler = WdiStopOperation;

    wdiChars.PostPauseHandler = NULL;
    wdiChars.PostRestartHandler = NULL;
    wdiChars.LeIdleNotificationHandler = NULL;
    wdiChars.LeCancelIdleNotificationHandler = NULL;

    // 2. Configurar handlers base de NDIS
    NdisChars->SetOptionsHandler = SetOptionsHandler;
    NdisChars->UnloadHandler = MiniportDriverUnload;
    NdisChars->OidRequestHandler = MiniportOidRequest;
    NdisChars->CheckForHangHandlerEx = NULL;
    NdisChars->ResetHandlerEx = MiniportResetEx;
    NdisChars->DevicePnPEventNotifyHandler = DevicePnPEventNotifyHandler;
    NdisChars->ShutdownHandlerEx = MiniportShutdownEx;
    NdisChars->CancelOidRequestHandler = NULL;
    NdisChars->DirectOidRequestHandler = MiniportDirectOidRequest;
    NdisChars->CancelDirectOidRequestHandler = NULL;

    // 3. Registrar ante NDIS/WDI a través del wrapper interno de Realtek
    return RtwInternalRegisterWdiMiniport(
        &g_GlobalDriverState,
        NdisChars,
        &wdiChars,
        &NdisMiniportDriverHandle
    );
}
