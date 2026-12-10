// ================================================================
// wdi_open_worker.c — Implementación de FUN_1400579A4
// Worker real de WdiOpenAdapter
// ================================================================

#include "include/driver.h"

// Prototipos de subrutinas internas de Realtek
extern NTSTATUS InitDmaScatterGather(PWIFI_ADAPTER Adapter, PULONG OutErr, PULONG OutDetail);
extern NTSTATUS FUN_1400F6F30(PWIFI_ADAPTER Adapter);
extern VOID     FUN_140042690(PWIFI_ADAPTER Adapter);
extern NTSTATUS FUN_140045694(PWIFI_ADAPTER Adapter, PULONG OutErr, PULONG OutDetail);
extern NTSTATUS WaitFirmwareResponse(PWIFI_ADAPTER Adapter);
extern VOID     FUN_140032964(ULONG Microseconds);
extern VOID     FUN_1400F803C(PWIFI_ADAPTER Adapter);
extern POWER_SETTING_CALLBACK FUN_140045010;
extern POWER_SETTING_CALLBACK FUN_140046C30;
extern VOID     FUN_1400EA88C(PWIFI_ADAPTER Adapter, PVOID Param);
extern NTSTATUS FUN_1400338A4(PWIFI_ADAPTER Adapter, NDIS_HANDLE MiniportHandle);
extern VOID     FUN_1401A5E08(PVOID Context);
extern VOID     FUN_14003D484(PWIFI_ADAPTER Adapter);
extern NTSTATUS FUN_14015AA70(PWIFI_ADAPTER Adapter);
extern NTSTATUS FUN_140008F4C(PWIFI_ADAPTER Adapter);
extern VOID     FUN_140479DE0(VOID);
extern VOID     FUN_14005DE40(PWIFI_ADAPTER Adapter, PVOID Context, ULONG Arg3, UCHAR Arg4);
extern VOID     RtSignalWdiTaskCompleted(PWIFI_ADAPTER Adapter, ULONG TaskId);

// GUIDs de Power Settings (GUID_LIDSWITCH_STATE_CHANGE y GUID_CONSOLE_DISPLAY_STATE)
static const GUID GUID_POWER_SETTING_1 = { 0x31f9f286, 0x42fe, 0x5084,{ 0x02, 0x2b, 0x20, 0xb7, 0x63, 0x37, 0x99, 0x64 } };
static const GUID GUID_POWER_SETTING_2 = { 0x12bbebe6, 0x4636, 0x58d6,{ 0x17, 0x32, 0xbb, 0x95, 0x1a, 0x7c, 0x86, 0xef } };

// ================================================================
// WdiOpenAdapterWorker (FUN_1400579A4)
// ================================================================
NTSTATUS WdiOpenAdapterWorker(
    _In_ PWIFI_ADAPTER Adapter
)
{
    NTSTATUS status = STATUS_UNSUCCESSFUL;
    NTSTATUS fwStatus = STATUS_UNSUCCESSFUL;
    ULONG outErr = 0;
    ULONG outDetail = 0;
    UCHAR retryCount = 0;

    PWIFI_ADAPTER_SUB_648 sub648 = Adapter->HalData; // param_1[0xc9]
    PPORT_COMMON_INFO portInfo = *(PPORT_COMMON_INFO*)((PUCHAR)Adapter + 0x6D8); // param_1[0xdb]

    if (ShouldLog(4)) {
        LogSimple(GetLogContextPtr(), 0x2B, g_LogContext);
    }

    // 1. Inicialización de DMA Scatter/Gather (FUN_14004416c)
    status = InitDmaScatterGather(Adapter, &outErr, &outDetail);
    if (!NT_SUCCESS(status)) {
        if (ShouldLog(2)) LogEventNoName(GetLogContextPtr(), 0x2C, g_LogContext, status);
        goto Cleanup;
    }

    // 2. Fase 8 y Fase 5: Autenticación y preparación previa al firmware
    SET_ADAPTER_STATE(Adapter, 8);
    status = FUN_1400F6F30(Adapter);
    if (!NT_SUCCESS(status)) {
        if (ShouldLog(2)) LogEventNoName(GetLogContextPtr(), 0x2D, g_LogContext, status);
        status = STATUS_UNSUCCESSFUL;
        goto Cleanup;
    }

    SET_ADAPTER_STATE(Adapter, 5);
    FUN_140042690(Adapter);

    status = FUN_140045694(Adapter, &outErr, &outDetail);
    if (!NT_SUCCESS(status)) {
        if (ShouldLog(2)) LogEventNoName(GetLogContextPtr(), 0x2E, g_LogContext, status);
        goto Cleanup;
    }

    // 3. Fase 10: Espera activa de respuesta del Firmware (máx. 10 intentos x 1s)
    SET_ADAPTER_STATE(Adapter, 10);
    *(PULONG)((PUCHAR)Adapter + 0x48) |= 0x08;
    InterlockedOr((volatile LONG*)((PUCHAR)Adapter + 0x818454), 1);

    do {
        fwStatus = WaitFirmwareResponse(Adapter);
        if (fwStatus == STATUS_SUCCESS) {
            break;
        }

        if (Adapter->PnPFlag_ADD != 0) {
            if (ShouldLog(4)) LogSimple(GetLogContextPtr(), 0x2F, g_LogContext);
            fwStatus = STATUS_UNSUCCESSFUL;
            break;
        }

        FUN_140032964(1000000); // Delay de 1 segundo
        FUN_1400F803C(Adapter);

        if (ShouldLog(2)) LogEventNoName(GetLogContextPtr(), 0x30, g_LogContext, fwStatus);
        retryCount++;
    } while (retryCount < 10);

    InterlockedAnd((volatile LONG*)((PUCHAR)Adapter + 0x818454), ~1L);

    if (fwStatus != STATUS_SUCCESS) {
        if (ShouldLog(2)) LogEventNoName(GetLogContextPtr(), 0x31, g_LogContext, fwStatus);
        status = STATUS_UNSUCCESSFUL;
        goto Cleanup;
    }

    // 4. Registro de notificaciones de energía (Tapa / Pantalla)
    status = PoRegisterPowerSettingCallback(
        NULL,
        &GUID_POWER_SETTING_1,
        FUN_140045010,
        Adapter,
        &sub648->PowerCallbackHandle1
    );
    if (!NT_SUCCESS(status)) {
        if (ShouldLog(2)) LogEventNoName(GetLogContextPtr(), 0x32, g_LogContext, status);
        goto Cleanup;
    }

    status = PoRegisterPowerSettingCallback(
        NULL,
        &GUID_POWER_SETTING_2,
        FUN_140046C30,
        Adapter,
        &sub648->PowerCallbackHandle2
    );
    if (!NT_SUCCESS(status)) {
        if (ShouldLog(2)) LogEventNoName(GetLogContextPtr(), 0x33, g_LogContext, status);
        goto Cleanup;
    }

    // 5. Inicializaciones Post-Power y Fase 9
    if (*(UCHAR*)((PUCHAR)sub648 + 0x1362) != 0) {
        FUN_1400EA88C(Adapter, (PUCHAR)sub648 + 0x135C);
    }

    status = FUN_1400338A4(Adapter, Adapter->MiniportAdapterHandle);
    if (NT_SUCCESS(status)) {
        PVOID cmdCtx = *(PVOID*)((PUCHAR)Adapter + 0xE70); // param_1[0x1ce]
        FUN_1401A5E08((PUCHAR)cmdCtx + 0x777C20);
        SET_ADAPTER_STATE(Adapter, 9);
    }
    else if (ShouldLog(2)) {
        LogSimple(GetLogContextPtr(), 0x34, g_LogContext);
    }

    *((PUCHAR)Adapter + 0xEE9) = 1;

    // 6. Flags de capacidades
    if ((*(PULONG)((PUCHAR)Adapter + 0x5B86AC) & 0x40) != 0) {
        FUN_14003D484(Adapter);
        *(PULONG)((PUCHAR)Adapter + 0x5B86A8) |= 0x40;
    }

    FUN_14015AA70(Adapter);
    Stub_DevicePnP_CancelOidHandler();

    // 7. Inserción segura en la lista global de dispositivos activos
    KIRQL oldIrql = KeAcquireSpinLockRaiseToDpc(&g_DeviceListLock);
    PLIST_ENTRY adapterEntry = (PLIST_ENTRY)((PUCHAR)Adapter + 0x819AE8);
    InsertTailList(&g_DeviceList, adapterEntry);
    KeReleaseSpinLock(&g_DeviceListLock, oldIrql);

    NTSTATUS postStatus = FUN_140008F4C(Adapter);
    if (postStatus != STATUS_SUCCESS && ShouldLog(4)) {
        LogEventNoName(GetLogContextPtr(), 0x35, g_LogContext, postStatus);
    }

    sub648->Status_0x60 = 1; // Adaptador abierto exitosamente
    status = STATUS_SUCCESS;
    goto Exit; // Salta directo a LAB_140057f6c sin abortar las tareas WDI

Cleanup:
    // Solo se ejecuta en caso de fallo en cualquiera de los pasos anteriores
    if (sub648->PowerCallbackHandle1 != NULL) {
        PoUnregisterPowerSettingCallback(sub648->PowerCallbackHandle1);
        sub648->PowerCallbackHandle1 = NULL;
    }
    if (sub648->PowerCallbackHandle2 != NULL) {
        PoUnregisterPowerSettingCallback(sub648->PowerCallbackHandle2);
        sub648->PowerCallbackHandle2 = NULL;
    }

    FUN_140479DE0();
    Adapter->FailedFlag_0xADC = 1;
    sub648->Status_0x60 = 0;

    // Completar / abortar las tareas pendientes en los hilos WDI 1 y 2
    if ((*((PUCHAR)portInfo + 0xFD8) & 0x02) != 0) {
        RtSignalWdiTaskCompleted(Adapter, 1);
    }
    else {
        FUN_14005DE40(Adapter, (PUCHAR)portInfo + 0xEC8, 1, 0);
    }

    if ((*((PUCHAR)portInfo + 0x1180) & 0x02) != 0) {
        RtSignalWdiTaskCompleted(Adapter, 2);
    }
    else {
        FUN_14005DE40(Adapter, (PUCHAR)portInfo + 0x1070, 1, 0);
    }

Exit:
    if (ShouldLog(4)) {
        LogSimple(GetLogContextPtr(), 0x36, g_LogContext);
    }

    return status;
}
