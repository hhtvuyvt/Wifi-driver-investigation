// ================================================================
// wdi_open_worker.c — Implementación de FUN_1400579A4
// Worker real de WdiOpenAdapter
// ================================================================

#include "include/driver.h"

// Prototipos de funciones externas (stubs)
extern NTSTATUS InitDmaScatterGather(PVOID Adapter, PULONG OutErr, PULONG OutDetail);
extern NTSTATUS FUN_1400F6F30(PVOID Adapter);
extern NTSTATUS FUN_140042690(PVOID Adapter);
extern NTSTATUS FUN_140045694(PVOID Adapter, PVOID Out1, PVOID Out2);
extern NTSTATUS WaitFirmwareResponse(PWIFI_ADAPTER Adapter, PULONG OutErr, PULONG OutDetail, ULONG Flags);
extern VOID FUN_140032964(ULONG Microseconds);
extern VOID FUN_1400F803C(PVOID Adapter);
extern ULONG NTAPI FUN_140045010(LPCGUID Guid, ULONG Enabled, UCHAR Level, ULONGLONG Any, ULONGLONG All, PEVENT_FILTER_DESCRIPTOR Filter, PVOID Context);
extern ULONG NTAPI FUN_140046C30(LPCGUID Guid, ULONG Enabled, UCHAR Level, ULONGLONG Any, ULONGLONG All, PEVENT_FILTER_DESCRIPTOR Filter, PVOID Context);
extern VOID FUN_1400EA88C(PVOID Adapter, PVOID Param);
extern NTSTATUS FUN_1400338A4(PVOID Adapter, PVOID Handle);
extern VOID FUN_1401A5E08(PVOID Context);
extern VOID FUN_14003D484(PVOID Adapter);
extern NTSTATUS FUN_14015AA70(PVOID Adapter);
extern NTSTATUS FUN_140008F4C(PVOID Adapter);
extern VOID FUN_140479DE0(VOID);
extern VOID FUN_14005DE40(PVOID Adapter, PVOID Context, ULONG Arg3, ULONG Arg4);
extern VOID RtSignalWdiTaskCompleted(PVOID Adapter, ULONG TaskId);

// GUIDs de Power Settings (extraídos del ensamblador)
static const GUID GUID_POWER_SETTING_1 = { 0x31f9f286, 0x42fe, 0x5084,{ 0x02, 0x2b, 0x20, 0xb7, 0x63, 0x37, 0x99, 0x64 } };
static const GUID GUID_POWER_SETTING_2 = { 0x12bbebe6, 0x4636, 0x58d6,{ 0x17, 0x32, 0xbb, 0x95, 0x1a, 0x7c, 0x86, 0xef } };

// ================================================================
// WdiOpenAdapterWorker (FUN_1400579A4)
// ================================================================

NTSTATUS WdiOpenAdapterWorker(
    _In_ PWIFI_ADAPTER Adapter,
    _In_ NDIS_HANDLE NdisMiniportHandle,
    _In_ PVOID OpenContext,
    _In_ ULONG Flags)
{
    NTSTATUS status = STATUS_UNSUCCESSFUL;
    ULONG outErr = 0, outDetail = 0;
    ULONG retryCount = 0;
    NTSTATUS fwStatus;
    PVOID powerHandle1 = NULL;
    PVOID powerHandle2 = NULL;
    PPORT_COMMON_INFO portInfo = Adapter->PortCommonInfo;
    PWIFI_ADAPTER_SUB_648 sub648 = Adapter->SubContext_0x648;

    // 1. Inicialización DMA
    status = InitDmaScatterGather(Adapter, &outErr, &outDetail);
    if (status != STATUS_SUCCESS) {
        if (ShouldLog(2)) LogEventNoName(GetLogContextPtr(), 0x2C, g_LogContext, status);
        goto CLEANUP;
    }

    // 2. Autenticación y Configuración
    SET_ADAPTER_STATE(Adapter, 8);
    status = FUN_1400F6F30(Adapter);
    if (status != STATUS_SUCCESS) {
        if (ShouldLog(2)) LogEventNoName(GetLogContextPtr(), 0x2D, g_LogContext, status);
        goto CLEANUP;
    }

    SET_ADAPTER_STATE(Adapter, 5);
    FUN_140042690(Adapter);

    status = FUN_140045694(Adapter, NULL, NULL);
    if (status != STATUS_SUCCESS) {
        if (ShouldLog(2)) LogEventNoName(GetLogContextPtr(), 0x2E, g_LogContext, status);
        goto CLEANUP;
    }

    // 3. Loop de Espera al Firmware (10 intentos, 1 seg cada uno)
    SET_ADAPTER_STATE(Adapter, 10);
    Adapter->Pad3[0] |= 0x08; // Flags_0x48 |= 0x8 (simplificado por padding)
    // LOCK(Adapter->Flags_0x818454 |= 0x1); // Omitido por simplicidad del stub, usar InterlockedOr en prod

    do {
        fwStatus = WaitFirmwareResponse(Adapter, &outErr, &outDetail, Flags);
        if (fwStatus == STATUS_SUCCESS) break;

        if (Adapter->PnPFlag_0xADD != 0) {
            if (ShouldLog(4)) LogSimple(GetLogContextPtr(), 0x2F, g_LogContext);
            status = 0xC0000001;
            goto FAIL;
        }

        FUN_140032964(1000000); // Sleep 1 segundo
        FUN_1400F803C(Adapter);

        if (ShouldLog(2)) LogEventNoName(GetLogContextPtr(), 0x30, g_LogContext, fwStatus);
        retryCount++;
    } while (retryCount < 10);

    // UNLOCK(Adapter->Flags_0x818454 &= ~0x1);

    if (fwStatus != STATUS_SUCCESS) {
        if (ShouldLog(2)) LogEventNoName(GetLogContextPtr(), 0x31, g_LogContext, fwStatus);
        status = 0xC0000001;
        goto CLEANUP;
    }

    // 4. Registro de Power Callbacks
    status = PoRegisterPowerSettingCallback(NULL, &GUID_POWER_SETTING_1, (PVOID)FUN_140045010, Adapter, &powerHandle1);
    if (status != STATUS_SUCCESS) {
        if (ShouldLog(2)) LogEventNoName(GetLogContextPtr(), 0x32, g_LogContext, status);
        goto CLEANUP;
    }
    sub648->PowerCallbackHandle1 = powerHandle1;

    status = PoRegisterPowerSettingCallback(NULL, &GUID_POWER_SETTING_2, (PVOID)FUN_140046C30, Adapter, &powerHandle2);
    if (status != STATUS_SUCCESS) {
        if (ShouldLog(2)) LogEventNoName(GetLogContextPtr(), 0x33, g_LogContext, status);
        goto CLEANUP;
    }
    sub648->PowerCallbackHandle2 = powerHandle2;

    // 5. Inicializaciones Post-Power
    if (sub648->Flag_0x26F3 != 0) { // Asumiendo offset basado en análisis previo
        FUN_1400EA88C(Adapter, (PUCHAR)sub648 + 0x135C);
    }

    status = FUN_1400338A4(Adapter, Adapter->MiniportAdapterHandle);
    if (status != STATUS_SUCCESS && ShouldLog(2)) {
        LogSimple(GetLogContextPtr(), 0x34, g_LogContext);
    }

    SET_ADAPTER_STATE(Adapter, 9);
    FUN_1401A5E08((PUCHAR)Adapter->CommandContext_0xE70 + 0x777C20);

    // 6. Capability Flags
    if (*((PUCHAR)Adapter + 0x5B86AC) & 0x40) {
        FUN_14003D484(Adapter);
        *((PULONG)((PUCHAR)Adapter + 0x5B86A8)) |= 0x40;
    }

    FUN_14015AA70(Adapter);
    MiniportNoop(Adapter); // Stub_DevicePnP_CancelOidHandler

    // 7. Inserción en Lista Global
    KIRQL oldIrql = KeAcquireSpinLockRaiseToDpc(&g_DeviceListLock);

    PLIST_ENTRY adapterEntry = (PLIST_ENTRY)((PUCHAR)Adapter + 0x819AE8);
    adapterEntry->Flink = &g_DeviceList;
    adapterEntry->Blink = g_DeviceListHead;
    if (g_DeviceListHead != NULL) {
        g_DeviceListHead->Blink = adapterEntry;
    }
    g_DeviceListHead = adapterEntry;

    KeReleaseSpinLock(&g_DeviceListLock, oldIrql);

    status = FUN_140008F4C(Adapter);
    if (status != STATUS_SUCCESS && ShouldLog(4)) {
        LogEventNoName(GetLogContextPtr(), 0x35, g_LogContext, status);
    }

    sub648->Status_0x60 = 1; // Marcado como abierto exitosamente

    // 8. Señalización de Threads
    if (*((PUCHAR)portInfo + 0xFD8) & 0x02) {
        RtSignalWdiTaskCompleted(Adapter, 1);
    }
    else {
        FUN_14005DE40(Adapter, (PUCHAR)portInfo + 0xEC8, 1, 0);
    }

    if (*((PUCHAR)portInfo + 0x1180) & 0x02) {
        RtSignalWdiTaskCompleted(Adapter, 2);
    }
    else {
        FUN_14005DE40(Adapter, (PUCHAR)portInfo + 0x1070, 1, 0);
    }

    if (ShouldLog(4)) LogSimple(GetLogContextPtr(), 0x36, g_LogContext);
    return STATUS_SUCCESS;

FAIL:
    status = 0xC0000001;

CLEANUP:
    if (powerHandle1 != NULL) PoUnregisterPowerSettingCallback(powerHandle1);
    if (powerHandle2 != NULL) PoUnregisterPowerSettingCallback(powerHandle2);

    FUN_140479DE0();
    Adapter->FailedFlag_0xADC = 1;
    sub648->Status_0x60 = 0;

    // Señalización de threads incluso en cleanup
    if (*((PUCHAR)portInfo + 0xFD8) & 0x02) {
        RtSignalWdiTaskCompleted(Adapter, 1);
    }
    else {
        FUN_14005DE40(Adapter, (PUCHAR)portInfo + 0xEC8, 1, 0);
    }

    if (*((PUCHAR)portInfo + 0x1180) & 0x02) {
        RtSignalWdiTaskCompleted(Adapter, 2);
    }
    else {
        FUN_14005DE40(Adapter, (PUCHAR)portInfo + 0x1070, 1, 0);
    }

    return status;
}