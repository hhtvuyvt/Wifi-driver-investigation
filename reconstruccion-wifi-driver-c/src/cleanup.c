// ================================================================
// cleanup.c — Descarga del Miniport NDIS/WDI y limpieza global de Realtek
// ================================================================

#include "include/driver.h"

// ================================================================
// MiniportDriverUnload (NdisChars->UnloadHandler)
// Ejecutado por NDIS cuando el sistema descarga el controlador
// ================================================================
VOID MiniportDriverUnload(
    _In_ PDRIVER_OBJECT DriverObject
)
{
    UNREFERENCED_PARAMETER(DriverObject);

    // 1. Desregistrar el Miniport WDI ante NDIS
    if (NdisMiniportDriverHandle != NULL) {
        NdisMDeregisterWdiMiniportDriver(NdisMiniportDriverHandle);
        NdisMiniportDriverHandle = NULL;
    }

    // 2. Desregistrar proveedores ETW / WPP Tracing
    if (g_EtwRegHandle != 0) {
        REGHANDLE savedHandle = g_EtwRegHandle;
        g_EtwRegHandle = 0;
        g_EtwRegState.State = 0;
        EtwUnregister(savedHandle);
    }

    // 3. Limpieza de estados internos de Realtek (listas, callbacks, debug)
    CleanupCallbackState();
    InitGlobalDebugContext();

    // Nota: Al retornar esta función, el stub de WdfDriverEntry.lib ejecutará
    // automáticamente WdfVersionUnbind para destruir el objeto WDFDRIVER.
}
