// ================================================================
// driver_entry.c — Punto de entrada real del controlador (NDIS 6.50 / WDI 1.1.9)
// ================================================================

#include "include/driver.h"

#define RTW_MIN_NDIS_VERSION 0x00060032

// Prototipo del callback de habilitación ETW (definido en stubs.c / logging.c)
extern VOID NTAPI EtwEnableCallback(
    _In_ LPCGUID SourceId,
    _In_ ULONG ControlCode,
    _In_ UCHAR Level,
    _In_ ULONGLONG MatchAnyKeyword,
    _In_ ULONGLONG MatchAllKeyword,
    _In_opt_ PEVENT_FILTER_DESCRIPTOR FilterData,
    _In_opt_ PVOID CallbackContext
);

NTSTATUS DriverEntry(
    _In_ PDRIVER_OBJECT  DriverObject,
    _In_ PUNICODE_STRING RegistryPath
)
{
    NTSTATUS status;
    ULONG ndisVersion;
    WDF_DRIVER_CONFIG wdfConfig;
    NDIS_MINIPORT_DRIVER_CHARACTERISTICS ndisChars;
    UNICODE_STRING savedRegPath;

    // 1. Inicialización del contexto de dispositivo y trazas ETW / WPP
    InitDeviceContext(g_DeviceContext.SubComponents);
    LogEventInit();
    g_DeviceContext.CurrentIrp = NULL;
    RegisterDevicesOrWmi();
    InitCallbackState(&g_EtwRegState, 0, 0);
    EtwRegisterIfNotRegistered(
        &g_EtwProviderGuid,
        EtwEnableCallback,
        &g_EtwCallbackContext,
        &g_EtwRegHandle
    );

    // 2. Inicialización de subsistemas internos y listas globales
    InitModuleA();
    InitModuleB();

    KeInitializeSpinLock(&g_DeviceListLock);
    InitializeListHead(&g_DeviceListHead);
    InitializeListHead(&g_CallbackListHead);

    // 3. Respaldo interno de DriverObject y RegistryPath
    g_GlobalDriverState.DriverObject = DriverObject;

    savedRegPath.Length = 0;
    savedRegPath.MaximumLength = sizeof(g_GlobalDriverState.RegistryPathBuffer);
    savedRegPath.Buffer = g_GlobalDriverState.RegistryPathBuffer;
    RtlCopyUnicodeString(&savedRegPath, RegistryPath);

    InitModuleC();

    // 4. Creación del objeto WDFDRIVER en modo Miniport (sin interceptar IRPs de NDIS)
    WDF_DRIVER_CONFIG_INIT(&wdfConfig, WDF_NO_EVENT_CALLBACK);
    wdfConfig.DriverInitFlags |= WdfDriverInitNoDispatchOverride;

    status = WdfDriverCreate(
        DriverObject,
        RegistryPath,
        WDF_NO_OBJECT_ATTRIBUTES,
        &wdfConfig,
        WDF_NO_HANDLE
    );
    if (!NT_SUCCESS(status)) {
        status = STATUS_UNSUCCESSFUL;
        goto Cleanup;
    }

    // 5. Verificación de versión de NDIS (requiere NDIS 6.50+ para WDI)
    ndisVersion = NdisGetVersion();
    if (ndisVersion < RTW_MIN_NDIS_VERSION) {
        status = STATUS_UNSUCCESSFUL;
        goto Cleanup;
    }

    // 6. Configuración base y registro del Miniport NDIS/WDI
    RtlZeroMemory(&ndisChars, sizeof(ndisChars));
    ndisChars.Header.Type = NDIS_OBJECT_TYPE_MINIPORT_DRIVER_CHARACTERISTICS;
    ndisChars.Header.Revision = NDIS_MINIPORT_DRIVER_CHARACTERISTICS_REVISION_2;
    ndisChars.Header.Size = sizeof(NDIS_MINIPORT_DRIVER_CHARACTERISTICS);
    ndisChars.MajorNdisVersion = (UCHAR)(ndisVersion >> 16);
    ndisChars.MinorNdisVersion = (UCHAR)(ndisVersion & 0xFF);

    status = RtwRegisterMiniportWrapper(DriverObject, RegistryPath, &ndisChars);
    if (!NT_SUCCESS(status)) {
        goto Cleanup;
    }

    InitializeListHead(&g_MiniportAdapterListHead);

    // 7. Registro de manejadores opcionales y colas OSAL
    NdisSetupCallbacks(DriverObject, NdisMiniportDriverHandle);

    InitGlobalDebugContext();
    return STATUS_SUCCESS;

Cleanup:
    if (NdisMiniportDriverHandle != NULL) {
        NdisMDeregisterWdiMiniportDriver(NdisMiniportDriverHandle);
        NdisMiniportDriverHandle = NULL;
    }

    if (g_EtwRegHandle != 0) {
        REGHANDLE savedHandle = g_EtwRegHandle;
        g_EtwRegHandle = 0;
        g_EtwRegState.State = 0;
        EtwUnregister(savedHandle);
    }

    CleanupCallbackState();
    InitGlobalDebugContext();
    return status;
}
