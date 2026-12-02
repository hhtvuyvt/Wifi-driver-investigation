// ================================================================
// registration.c — Registro del Miniport NDIS y WDI
// ================================================================

#include "include/driver.h"

extern PVOID g_DriverRegistryContext;

// ── Declaraciones externas de handlers (definidos en stubs.c) ──
extern VOID MiniportInitializeEx(_Out_ PNDIS_STATUS Status, _Out_ PNDIS_STATUS OpenErrorStatus,
    _In_ NDIS_HANDLE MiniportAdapterContext, _In_ NDIS_HANDLE MiniportDriverContext,
    _In_ PNDIS_MINIPORT_INIT_PARAMETERS InitParameters);
extern VOID MiniportHaltEx(_In_ NDIS_HANDLE MiniportAdapterContext, _In_ NDIS_HALT_ACTION HaltAction);
extern VOID MiniportDriverUnload(_In_ PDRIVER_OBJECT DriverObject);
extern NDIS_STATUS SetOptionsHandler(_In_ NDIS_HANDLE NdisDriverHandle, _In_ NDIS_HANDLE DriverContext,
    _In_ PNDIS_MINIPORT_DRIVER_CHARACTERISTICS MiniportDriverCharacteristics);
extern VOID Stub_DevicePnP_CancelOidHandler(VOID);

// ── Wrapper de registro WDI de Realtek ──
extern NDIS_STATUS NdisMRegisterWdiMiniportDriver(
    _In_ PDRIVER_OBJECT DriverObject,
    _In_ PCUNICODE_STRING RegistryPath,
    _In_ PVOID RegistryContext,
    _In_ PNDIS_MINIPORT_DRIVER_CHARACTERISTICS MiniportCharacteristics,
    _In_ PNDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS WdiCharacteristics,
    _Out_ NDIS_HANDLE* NdisDriverHandle
);

// ── Handlers WDI (definidos en stubs.c) ──
extern VOID WdiFreeAdapter(PVOID AdapterContext);
extern NDIS_STATUS WdiOpenAdapter(PVOID AdapterContext, PVOID OpenContext);
extern VOID WdiCloseAdapter(PVOID AdapterContext);
extern VOID WdiTalTxRxInitialize(PVOID AdapterContext);
extern VOID WdiTalTxRxDeinitialize(PVOID AdapterContext);
extern VOID WdiHangDiagnose(PVOID AdapterContext);
extern VOID WdiStartOperation(PVOID AdapterContext);
extern VOID WdiStopOperation(PVOID AdapterContext);

// ================================================================
// RtwRegisterMiniportWrapper
// ================================================================

VOID RtwRegisterMiniportWrapper(
    _In_ PDRIVER_OBJECT DriverObject,
    _In_ PCUNICODE_STRING RegistryPath,
    _Inout_ PNDIS_MINIPORT_DRIVER_CHARACTERISTICS NdisChars)
{
    NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS wdiChars;

    // 1. Inicializar con ceros
    RtlZeroMemory(&wdiChars, sizeof(NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS));

    // 2. Configurar Header (Revisión 1 estándar de NDIS)
    wdiChars.Header.Type = 0x80; // Valor interno de NDIS_OBJECT_TYPE_MINIPORT_DRIVER
    wdiChars.Header.Revision = 1; // NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS_REVISION_1
    wdiChars.Header.Size = sizeof(NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS);

    wdiChars.WdiVersion = 0x10109;

    // 3. Asignar Handlers WDI
    wdiChars.AllocateAdapterHandler = (PVOID)WdiAllocateAdapter;
    wdiChars.FreeAdapterHandler = (PVOID)WdiFreeAdapter;
    wdiChars.OpenAdapterHandler = (PVOID)WdiOpenAdapter;
    wdiChars.CloseAdapterHandler = (PVOID)WdiCloseAdapter;

    wdiChars.TalTxRxInitializeHandler = (PVOID)WdiTalTxRxInitialize;
    wdiChars.TalTxRxDeinitializeHandler = (PVOID)WdiTalTxRxDeinitialize;
    wdiChars.HangDiagnoseHandler = (PVOID)WdiHangDiagnose;
    wdiChars.StartOperationHandler = (PVOID)WdiStartOperation;
    wdiChars.StopOperationHandler = (PVOID)WdiStopOperation;

    // 4. Configurar Handlers NDIS estándar (6.50)
    NdisChars->MajorNdisVersion = 6;
    NdisChars->MinorNdisVersion = 50;
    NdisChars->MajorDriverVersion = 1;
    NdisChars->MinorDriverVersion = 0;
    NdisChars->Flags = 0;

    NdisChars->InitializeHandlerEx = (PVOID)MiniportInitializeEx;
    NdisChars->HaltHandlerEx = (PVOID)MiniportHaltEx;
    NdisChars->UnloadHandler = (PVOID)MiniportDriverUnload;
    NdisChars->SetOptionsHandler = (PVOID)SetOptionsHandler;

    // Stubs para handlers opcionales (evita errores de miembros inexistentes)
    NdisChars->DevicePnPEventNotifyHandler = NULL;
    NdisChars->ResetHandlerEx = NULL;
    NdisChars->OidRequestHandler = NULL;
    NdisChars->ShutdownHandlerEx = NULL;
    NdisChars->CancelSendHandler = NULL; // Nombre correcto para NDIS 6.0/6.50 base
    NdisChars->CheckForHangHandlerEx = NULL;
    // NdisChars->IndicateWolPatternHandler = (PVOID)Stub_DevicePnP_CancelOidHandler;

    // 5. Llamar al wrapper de registro de Realtek
    NdisMRegisterWdiMiniportDriver(
        DriverObject,
        RegistryPath,
        g_DriverRegistryContext, // Definido en globals.c
        NdisChars,
        &wdiChars,
        &NdisMiniportDriverHandle
    );
}