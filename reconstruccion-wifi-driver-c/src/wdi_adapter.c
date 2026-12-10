// ================================================================
// wdi_adapter.c — Implementación del Handler WDI AllocateAdapter
// ================================================================

#include "include/driver.h"

#ifndef SET_ADAPTER_STATE
#define SET_ADAPTER_STATE(adapter, state) \
    do { \
        if ((adapter)->StateMachine.Count < 32) { \
            (adapter)->StateMachine.States[(adapter)->StateMachine.Count++] = (state); \
        } \
    } while (0)
#endif

#define GET_LOG_CTX() (GetLogContextPtr())

// ================================================================
// WdiAllocateAdapter (MINIPORT_WDI_ALLOCATE_ADAPTER)
// ================================================================
NDIS_STATUS WdiAllocateAdapter(
    _In_    NDIS_HANDLE                                      NdisMiniportHandle,
    _In_    NDIS_HANDLE                                      MiniportDriverContext,
    _In_    PNDIS_MINIPORT_INIT_PARAMETERS                   MiniportInitParameters,
    _In_    PNDIS_WDI_INIT_PARAMETERS                        NdisWdiInitParameters,
    _Inout_ PNDIS_MINIPORT_ADAPTER_REGISTRATION_ATTRIBUTES   MiniportAdapterRegistrationAttributes
)
{
    PWIFI_ADAPTER adapter = NULL;
    NTSTATUS status = STATUS_UNSUCCESSFUL;
    ULONG wdiVersion = 0;
    ULONG ndisVersion = 0;
    INT errorCode = 0;
    INT errorValue = 0;
    ADAPTER_STATE_MACHINE stateSnapshot = { 0 };

    UNREFERENCED_PARAMETER(MiniportDriverContext);

    if (ShouldLog(4)) {
        LogSimple(GET_LOG_CTX(), 0x18, g_LogContext);
    }

    // 1. Reserva de recurso global inicial y conteo de instancias
    g_AdapterHandle = AllocInitialResource();
    g_AdapterCount++;

    wdiVersion = NdisWdiInitParameters->WdiVersion;

    // 2. Asignar el contexto principal del adaptador Wi-Fi
    status = AllocateAdapterContext(&adapter, NdisMiniportHandle);
    if (!NT_SUCCESS(status) || adapter == NULL) {
        adapter = NULL;
        goto Cleanup;
    }

    // 3. Fase 1: Inicialización base y detección de versión NDIS/WDI
    adapter->StateMachine.Count = 0;
    adapter->LargeZeroBuffer[0x1FC] = '1';
    RtlZeroMemory(adapter->LargeZeroBuffer + 0x200, 2000);

    SET_ADAPTER_STATE(adapter, 1);

    ndisVersion = NdisGetVersion();
    adapter->HalData->NdisVersionInitFlag |= 1;
    adapter->HalData->NdisVersion = ndisVersion;

    PVOID portCommon = *(PVOID*)(adapter->Pad_698 + 0x40);
    *(PVOID*)((PUCHAR)portCommon + 0xDF8) = NdisWdiInitParameters;

    if (wdiVersion < 0x10109 && ShouldLog(3)) {
        LogRich(GET_LOG_CTX(), 0x1A, g_LogContext, wdiVersion, 0x10109, 0);
    }

    *(ULONG*)((PUCHAR)portCommon + 0x1268) = wdiVersion;
    adapter->HalData->NdisVersion = 0x00060032; // NDIS 6.50
    adapter->MiniportAdapterHandle = NdisMiniportHandle;

    // 4. Obtener objetos de dispositivo PnP (PDO, FDO, NextDO) y crear WDFDEVICE Miniport
    NdisMGetDeviceProperty(
        NdisMiniportHandle,
        &adapter->PhysicalDeviceObject,
        &adapter->FunctionalDeviceObject,
        &adapter->NextDeviceObject,
        NULL,
        NULL
    );

    if (adapter->NextDeviceObject != NULL) {
        adapter->DeviceStackDepth = adapter->NextDeviceObject->StackSize + 1;
    }

    status = WdfDeviceMiniportCreate(
        WdfGetDriver(),
        WDF_NO_OBJECT_ATTRIBUTES,
        adapter->FunctionalDeviceObject,
        adapter->NextDeviceObject,
        adapter->PhysicalDeviceObject,
        &adapter->WdfDevice
    );
    if (!NT_SUCCESS(status)) {
        if (ShouldLog(2)) LogEventNoName(GET_LOG_CTX(), 0x1B, g_LogContext, status);
        goto Cleanup;
    }

    if (ShouldLog(4)) LogEventNoName(GET_LOG_CTX(), 0x1C, g_LogContext, status);

    // 5. Fase 3: Inicialización de subcomponentes y búsqueda de recursos PCI
    InitPostDeviceCreation(adapter);
    InitComponentA(adapter);
    InitComponentB(adapter);

    SET_ADAPTER_STATE(adapter, 3);

    status = InitHwStep1(adapter);
    if (!NT_SUCCESS(status)) {
        if (ShouldLog(2)) LogEventNoName(GET_LOG_CTX(), 0x1D, g_LogContext, status);
        goto Cleanup;
    }

    status = N6PciFindAdapter(
        adapter,
        MiniportInitParameters->AllocatedResources,
        &errorCode,
        &errorValue
    );
    if (!NT_SUCCESS(status)) {
        if (ShouldLog(2)) LogEventNoName(GET_LOG_CTX(), 0x1E, g_LogContext, status);
        goto Cleanup;
    }

    // 6. Fase 11 (0x0B): Validación de chip PCIe y disponibilidad de recursos
    SET_ADAPTER_STATE(adapter, 11);

    if (adapter->HardwareChipType == 0x39 && PciCheckDevice(&adapter->MiniportAdapterHandle) == TRUE) {
        if (ShouldLog(4)) LogSimple(GET_LOG_CTX(), 0x1F, g_LogContext);
        g_PciErrorFlags |= 0x10;
        status = NDIS_STATUS_ADAPTER_NOT_FOUND; // 0xC0010006
        goto Cleanup;
    }

    if (adapter->HalData->InterruptThreadEnableFlag != 0) {
        adapter->Pad_8181A4[0x128C] = 1;
        adapter->Pad_8181A4[0x12FC] = adapter->HalData->InterruptConfigByte;
    }

    if (CheckResourceAvailability(adapter, adapter->HardwareChipType) == TRUE) {
        if (ShouldLog(4)) LogSimple(GET_LOG_CTX(), 0x20, g_LogContext);
        status = NDIS_STATUS_RESOURCES; // 0xC000009A
        goto Cleanup;
    }

    // 7. Fase 4: Inicialización principal de Hardware (HAL / PHY / MAC)
    InitPreHw(adapter);
    Stub_DevicePnP_CancelOidHandler();
    InitPrePhy(adapter);

    SET_ADAPTER_STATE(adapter, 4);

    status = RtwInitHardwarePhase4(adapter);
    if (!NT_SUCCESS(status)) {
        if (ShouldLog(2)) LogEventNoName(GET_LOG_CTX(), 0x21, g_LogContext, status);
        goto Cleanup;
    }

    InitPhyMac(adapter);
    adapter->HalData->MagicValue_13DC = 0x926;

    InitComponentC(adapter);
    InitComponentD(adapter);
    InitComponentE(adapter);

    if (adapter->Pad_62CF00[0x2AF] != 0) {
        InitConditionalA(adapter);
    }
    if (adapter->Pad_62CF00[0x2B5] != 0 ||
        adapter->Pad_62CF00[0x2B6] != 0 ||
        adapter->Pad_62CF00[0x2B7] != 0) {
        InitConditionalB(adapter);
    }
    if (adapter->Pad_62CF00[0x2B1] != 0 ||
        adapter->Pad_62CF00[0x2B2] != 0) {
        InitConditionalC(adapter);
    }

    InitPrePciCheck(adapter);

    PVOID dot11dCtx = *(PVOID*)((PUCHAR)portCommon + 0x88C8);
    if (dot11dCtx != NULL && *(UCHAR*)((PUCHAR)dot11dCtx + 0x20) == 1 &&
        PciValidate(adapter) != 0) {
        if (ShouldLog(2)) {
            LogNamedEvent(GET_LOG_CTX(), 0x22, g_LogContext, "N6PciWdiAllocateAdapter");
        }
        status = STATUS_UNSUCCESSFUL;
        goto Cleanup;
    }

    InitComponentF(adapter);
    InitComponentG(adapter);
    InitComponentH(adapter);
    InitComponentI(adapter);
    InitComponentJ(adapter);
    InitComponentK(adapter);
    if (adapter->VirtualCallTable != NULL) {
        adapter->VirtualCallTable();
    }
    InitComponentL(adapter);

    // 8. Creación de hilos de trabajo (Rx e Interrupciones) y Timers de plataforma
    if (adapter->Pad_62CF00[600] != 0) {
        RtCreateWorkerThread(
            adapter,
            (PRTW_THREAD_CTX)(adapter->Pad_8181A4 + 0x122C),
            RxHandleInterruptThreadProc,
            "RxHandleInterruptThread",
            1,
            2000,
            NULL
        );
        SignalThreadA(adapter, (PRTW_THREAD_CTX)(adapter->Pad_8181A4 + 0x122C), 0, NULL);
    }

    if (adapter->Pad_8181A4[0x128C] != 0) {
        RtCreateWorkerThread(
            adapter,
            (PRTW_THREAD_CTX)(adapter->Pad_8181A4 + 0x1294),
            InterruptThreadProc,
            "InterruptThread",
            1,
            2000,
            NULL
        );
    }

    InitPlatformWorkItemsAndTimers(adapter);

    // 9. Fase 13 (0x0D): Post-inicialización final
    SET_ADAPTER_STATE(adapter, 13);
    PrePostInit(adapter);

    status = PostInitFinal(adapter);
    if (!NT_SUCCESS(status)) {
        if (ShouldLog(2)) LogSimple(GET_LOG_CTX(), 0x23, g_LogContext);
        goto Cleanup;
    }

    // 10. Fase 7: Verificación PnP y arranque de hilos WDI (Task y Property)
    SET_ADAPTER_STATE(adapter, 7);

    if (adapter->PnPFlag_ADD != 0) {
        if (ShouldLog(4)) LogSimple(GET_LOG_CTX(), 0x24, g_LogContext);
        status = NDIS_STATUS_ADAPTER_NOT_FOUND; // 0xC0010006
        goto Cleanup;
    }

    InitializePlatformWorkItem(
        adapter,
        (PRTW_WORK_ITEM_CTX)((PUCHAR)adapter + 0x314),
        (PVOID)(ULONG_PTR)PnpWorkItemCallback,
        adapter,
        "PnpWorkItem"
    );

    *(ULONG*)((PUCHAR)adapter + 0x3EC + 0x34) = 1;

    RtCreateWorkerThread(
        adapter,
        (PRTW_THREAD_CTX)((PUCHAR)portCommon + 0xE08),
        WdiTaskThreadProc,
        "TaskThread",
        1,
        0,
        NULL
    );
    SignalThreadB(adapter, (PRTW_THREAD_CTX)((PUCHAR)portCommon + 0xE08), 0, NULL);

    RtCreateWorkerThread(
        adapter,
        (PRTW_THREAD_CTX)((PUCHAR)portCommon + 0xE68),
        WdiPropertyThreadProc,
        "PropertyThread",
        1,
        0,
        NULL
    );
    SignalThreadB(adapter, (PRTW_THREAD_CTX)((PUCHAR)portCommon + 0xE68), 0, NULL);

    if (adapter->HalData->PostInitExtraFlag != 0) {
        InitConditionalD(adapter);
    }

    // 11. Registro de atributos del adaptador Miniport ante NDIS
    if (MiniportAdapterRegistrationAttributes != NULL) {
        RtlZeroMemory(
            MiniportAdapterRegistrationAttributes,
            sizeof(NDIS_MINIPORT_ADAPTER_REGISTRATION_ATTRIBUTES)
        );

        MiniportAdapterRegistrationAttributes->Header.Type =
            NDIS_OBJECT_TYPE_MINIPORT_ADAPTER_REGISTRATION_ATTRIBUTES;
        MiniportAdapterRegistrationAttributes->Header.Revision =
            NDIS_MINIPORT_ADAPTER_REGISTRATION_ATTRIBUTES_REVISION_2;
        MiniportAdapterRegistrationAttributes->Header.Size =
            NDIS_SIZEOF_MINIPORT_ADAPTER_REGISTRATION_ATTRIBUTES_REVISION_2;
        MiniportAdapterRegistrationAttributes->MiniportAdapterContext = (NDIS_HANDLE)adapter;
        MiniportAdapterRegistrationAttributes->AttributeFlags =
            NDIS_MINIPORT_ATTRIBUTES_HARDWARE_DEVICE |
            NDIS_MINIPORT_ATTRIBUTES_BUS_MASTER |
            NDIS_MINIPORT_ATTRIBUTES_SURPRISE_REMOVE_OK;
        MiniportAdapterRegistrationAttributes->CheckForHangTimeInSeconds = 2;
        MiniportAdapterRegistrationAttributes->InterfaceType = NdisInterfacePci;
    }

    // NdisWdiInitParameters->WdiDataApi ya contiene los callbacks de Windows (UE)
    // que el driver invocará luego (ej. OpenAdapterCompleteHandler). No se deben sobrescribir.

    adapter->IsActive_EEA = 1;

    if (ShouldLog(4)) {
        LogSimple(GET_LOG_CTX(), 0x25, g_LogContext);
    }
    return NDIS_STATUS_SUCCESS;

Cleanup:
    if (ShouldLog(2)) {
        LogEventNoName(GET_LOG_CTX(), 0x26, g_LogContext, status);
    }
    if (adapter != NULL) {
        RtlCopyMemory(&stateSnapshot, &adapter->StateMachine, sizeof(ADAPTER_STATE_MACHINE));
        RtRollbackAndCleanupAdapterResources(adapter, &stateSnapshot);
    }
    if (g_AdapterCount > 0) {
        g_AdapterCount--;
    }
    return status;
}
