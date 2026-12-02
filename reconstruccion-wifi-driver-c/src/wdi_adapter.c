// ================================================================
// wdi_adapter.c — Implementación del Handler WDI AllocateAdapter
// ================================================================

#include "include/driver.h"

// ================================================================
// Helpers locales
// ================================================================

// Macro para el State Machine usando la estructura tipada (sin cálculos manuales)
#define SET_ADAPTER_STATE(adapter, state) \
    do { \
        if ((adapter)->StateMachine.Count < 32) { \
            (adapter)->StateMachine.States[(adapter)->StateMachine.Count++] = (state); \
        } \
    } while (0)

#define GET_LOG_CTX() (GetLogContextPtr())

// ================================================================
// WdiAllocateAdapter
// ================================================================

NDIS_STATUS WdiAllocateAdapter(
    _In_ NDIS_HANDLE  MiniportAdapterHandle,
    _In_ PVOID        WdiParams,
    _In_ PVOID        WdiAdapterContext,
    _In_ PVOID        WdiCharacteristics,
    _Out_ PVOID       OutContext)
{
    PWIFI_ADAPTER adapter = NULL;
    NTSTATUS status = STATUS_UNSUCCESSFUL;
    ULONG wdiVersion = 0;
    ULONG ndisVersion = 0;
    UCHAR stateSnapshot[sizeof(ADAPTER_STATE_MACHINE)] = { 0 };

    UNREFERENCED_PARAMETER(WdiParams);

    // 1. Logging de inicio
    if (ShouldLog(4)) {
        LogSimple(GET_LOG_CTX(), 24, g_LogContext);
    }

    // 2. Allocar recurso inicial
    g_AdapterHandle = AllocInitialResource();
    g_AdapterCount++;

    wdiVersion = *(ULONG*)((PUCHAR)WdiCharacteristics + 4);

    // 3. Asignar contexto masivo
    status = AllocateAdapterContext((PVOID*)&adapter, MiniportAdapterHandle);
    if (status != STATUS_SUCCESS || adapter == NULL) {
        goto CLEANUP;
    }

    // 4. Fase 1: Inicialización base
    SET_ADAPTER_STATE(adapter, 1);

    RtlZeroMemory((PUCHAR)adapter + 0x8179D4, 2000);

    ndisVersion = NdisGetVersion();
    adapter->SubContext_0x648->NdisVersion = ndisVersion;

    if (wdiVersion < 0x10109) {
        if (ShouldLog(3)) {
            LogRich(GET_LOG_CTX(), 26, g_LogContext, wdiVersion, 65801, 0);
        }
    }

    adapter->PortCommonInfo->WdiVersion = wdiVersion;
    adapter->SubContext_0x648->NdisVersion = 0x60032;

    // 5. Obtener Device Objects
    adapter->MiniportAdapterHandle = MiniportAdapterHandle;
    NdisMGetDeviceProperty(
        MiniportAdapterHandle,
        &adapter->PhysicalDeviceObject,
        &adapter->FunctionalDeviceObject,
        &adapter->NextDeviceObject,
        NULL, NULL);

    if (adapter->NextDeviceObject != NULL) {
        adapter->DeviceStackDepth = adapter->NextDeviceObject->StackSize + 1;
    }

    status = STATUS_SUCCESS;

    if (status < 0) {
        if (ShouldLog(2)) LogEventNoName(GET_LOG_CTX(), 27, g_LogContext, status);
        goto CLEANUP;
    }
    if (ShouldLog(4)) LogEventNoName(GET_LOG_CTX(), 28, g_LogContext, status);

    // 6. Fase 3: Inits post-device creation
    SET_ADAPTER_STATE(adapter, 3);
    InitPostDeviceCreation();
    InitComponentA();
    InitComponentB();

    status = InitHwStep1();
    if (status != STATUS_SUCCESS) {
        if (ShouldLog(2)) LogEventNoName(GET_LOG_CTX(), 29, g_LogContext, status);
        goto CLEANUP;
    }

    status = ConfigAdapter(adapter, WdiAdapterContext, NULL, NULL);
    if (status != STATUS_SUCCESS) {
        if (ShouldLog(2)) LogEventNoName(GET_LOG_CTX(), 30, g_LogContext, status);
        goto CLEANUP;
    }

    // 7. Fase 11: Configuración y Checks PCI
    SET_ADAPTER_STATE(adapter, 11);

    if (adapter->HardwareChipType == 0x39 && PciCheckDevice() == TRUE) {
        if (ShouldLog(4)) LogSimple(GET_LOG_CTX(), 31, g_LogContext);
        g_PciErrorFlags |= 0x10;
        status = 0xC0010006;
        goto CLEANUP;
    }

    if (CheckResourceAvailability(adapter, adapter->PciDeviceId) == TRUE) {
        if (ShouldLog(4)) LogSimple(GET_LOG_CTX(), 32, g_LogContext);
        status = STATUS_INSUFFICIENT_RESOURCES;
        goto CLEANUP;
    }

    // 8. Fase 4: Inicialización principal de HW
    SET_ADAPTER_STATE(adapter, 4);

    InitPreHw();
    MiniportNoop(adapter);

    status = InitHwMain();
    if (status != STATUS_SUCCESS) {
        if (ShouldLog(2)) LogEventNoName(GET_LOG_CTX(), 33, g_LogContext, status);
        goto CLEANUP;
    }

    InitPhyMac(adapter, *(UCHAR*)((PUCHAR)adapter->SubContext_0x648 + 0x54));
    adapter->SubContext_0x648->MagicValue_0x13DC = 0x926;
    InitComponentC();
    InitComponentD();
    InitComponentE();

    if (*(UCHAR*)((PUCHAR)adapter + 0x62CFAF) != 0) {
        InitConditionalA();
    }
    if (*(UCHAR*)((PUCHAR)adapter + 0x62CFB5) != 0 ||
        *(UCHAR*)((PUCHAR)adapter + 0x62CFB6) != 0 ||
        *(UCHAR*)((PUCHAR)adapter + 0x62CFB7) != 0) {
        InitConditionalB();
    }
    if (*(UCHAR*)((PUCHAR)adapter + 0x62CFB1) != 0 ||
        *(UCHAR*)((PUCHAR)adapter + 0x62CFB2) != 0) {
        InitConditionalC();
    }

    InitPrePciCheck();

    if (adapter->PortCommonInfo != NULL && adapter->PortCommonInfo->Dot11dContext != NULL &&
        *(UCHAR*)((PUCHAR)adapter->PortCommonInfo->Dot11dContext + 0x20) == 1 &&
        PciValidate() != STATUS_SUCCESS) {
        if (ShouldLog(2)) {
            LogNamedEvent(GET_LOG_CTX(), 34, g_LogContext, "N6PciWdiAllocateAdapter");
        }
        status = STATUS_UNSUCCESSFUL;
        goto CLEANUP;
    }

    InitComponentF();
    InitComponentG();
    InitComponentH();
    InitComponentI();
    InitComponentJ();
    InitComponentK();
    InitComponentL();

    // 9. Creación de Threads
    if (*(UCHAR*)((PUCHAR)adapter + 0xC59EB) != 0) {
        CreateAdapterThread(adapter, (PUCHAR)adapter + 0x10323A, (PVOID)RxHandleInterruptThread,
            "RxHandleInterruptThread", 1, 2000, NULL);
        SignalThreadA(adapter, (PUCHAR)adapter + 0x10323A, 0, NULL);
    }

    if (*(UCHAR*)((PUCHAR)adapter + 0x103246) != 0) {
        CreateAdapterThread(adapter, (PUCHAR)adapter + 0x103248, (PVOID)InterruptThreadHandler,
            "InterruptThread", 1, 2000, NULL);
    }

    InitComponentM();

    // 10. Fase 13: Post-Init
    SET_ADAPTER_STATE(adapter, 13);
    PrePostInit();

    status = PostInitFinal();
    if (status != STATUS_SUCCESS) {
        if (ShouldLog(2)) LogSimple(GET_LOG_CTX(), 35, g_LogContext);
        goto CLEANUP;
    }

    // 11. Fase 7: Pre-PnP Check
    SET_ADAPTER_STATE(adapter, 7);

    if (*(UCHAR*)((PUCHAR)adapter + 0xADD) != 0) {
        if (ShouldLog(4)) LogSimple(GET_LOG_CTX(), 36, g_LogContext);
        status = 0xC0010006;
        goto CLEANUP;
    }

    // 12. ÉXITO
    CreateWorkItem(adapter, (PUCHAR)adapter->PortCommonInfo + 0x36C, (PVOID)PnpWorkItemHandler, adapter, "PnpWorkItem");
    *(ULONG*)((PUCHAR)adapter->PortCommonInfo + 0x3E8) = 1;

    CreateAdapterThread(adapter, (PUCHAR)adapter->PortCommonInfo + 0xEC8, (PVOID)TaskThreadHandler,
        "TaskThread", 1, 0, NULL);
    SignalThreadB(adapter, (PUCHAR)adapter->PortCommonInfo + 0xEC8, 0, NULL);

    CreateAdapterThread(adapter, (PUCHAR)adapter->PortCommonInfo + 0x1070, (PVOID)PropertyThreadHandler,
        "PropertyThread", 1, 0, NULL);
    SignalThreadB(adapter, (PUCHAR)adapter->PortCommonInfo + 0x1070, 0, NULL);

    if (adapter->SubContext_0x648->Flag_0x26F3 != 0) {
        InitConditionalD();
    }

    // Llenar contexto de salida
    PWDI_ADAPTER_CONTEXT outCtx = (PWDI_ADAPTER_CONTEXT)OutContext;
    outCtx->Header = 0x1C029E;
    outCtx->CapabilitiesSize = 0x140;
    outCtx->Version = 5;
    outCtx->Adapter = adapter;

    adapter->IsActive_EEA = 1;

    if (ShouldLog(4)) LogSimple(GET_LOG_CTX(), 37, g_LogContext);

    return STATUS_SUCCESS;

CLEANUP:
    if (ShouldLog(4)) LogSimple(GET_LOG_CTX(), 38, g_LogContext);

    if (adapter != NULL) {
        RtlCopyMemory(stateSnapshot, &adapter->StateMachine, sizeof(ADAPTER_STATE_MACHINE));
        SaveStateSnapshot(adapter, stateSnapshot);
    }

    return status;
}
