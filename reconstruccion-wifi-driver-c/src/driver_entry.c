#include "include/driver.h"

// Prototipos de funciones internas del framework WDF
extern NTSTATUS WdfVersionBind(PDRIVER_OBJECT, PUNICODE_STRING, PWDF_BIND_INFO, PVOID*);
extern NTSTATUS WdfBindClassTable(PWDF_BIND_INFO);
extern NTSTATUS Phase2_PostBindInit(VOID);

// Estructura para evitar "magic numbers" en los offsets de pWdfGlobals
typedef struct _WDF_GLOBALS_CUSTOM {
    UCHAR  Unknown1[0x08];
    ULONG  Flags;               // +0x08: bit 1 (0x2) = usar Hook B
    UCHAR  Unknown2[0x24];
    UCHAR  UseDriverUnloadHook; // +0x30: != 0 = usar Hook A
} WDF_GLOBALS_CUSTOM, * PWDF_GLOBALS_CUSTOM;

NTSTATUS DriverEntry(
    _In_ PDRIVER_OBJECT  DriverObject,
    _In_ PUNICODE_STRING RegistryPath
)
{
    NTSTATUS status;
    PWDF_GLOBALS_CUSTOM wdfGlobals;

    // 1. Respaldo del objeto driver
    g_DriverObject_Backup = DriverObject;

    // 2. Copia segura del RegistryPath
    DestinationString.Buffer = RegistryPathBuffer;
    DestinationString.Length = 0;
    DestinationString.MaximumLength = REGISTRY_PATH_BUF_SIZE;
    RtlCopyUnicodeString(&DestinationString, RegistryPath);

    // 3. Bind con WDF
    status = WdfVersionBind(DriverObject, &DestinationString, &g_WdfBindInfo, (PVOID*)&pWdfGlobals);
    if (status < 0) {
        return status;
    }

    // 4. Cadena de inicialización con rollback automático
    if ((status = WdfBindClassTable(&g_WdfBindInfo)) < 0 ||
        (status = Phase2_PostBindInit()) < 0 ||
        (status = (NTSTATUS)RealtekDriverMain(DriverObject, RegistryPath)) < 0)
    {
        EvtDriverCleanup_Or_Destructor();
        return status;
    }

    // 5. Hooking condicional basado en flags internos de WDF
    wdfGlobals = (PWDF_GLOBALS_CUSTOM)pWdfGlobals;

    if (wdfGlobals->UseDriverUnloadHook != 0) {
        // Hook A: Interceptamos el unload del driver
        if (DriverObject->DriverUnload != NULL) {
            g_Original_DriverUnload = DriverObject->DriverUnload;
        }
        DriverObject->DriverUnload = Custom_Realtek_DriverUnload;
    }
    else if (wdfGlobals->Flags & 0x2) {
        // Hook B: Interceptamos el callback interno de limpieza
        g_Internal_Wifi_Callback_Backup = g_Internal_Wifi_Callback;
        g_Internal_Wifi_Callback = (PVOID)EvtDriverCleanup_Or_Destructor;
    }

    return STATUS_SUCCESS;
}