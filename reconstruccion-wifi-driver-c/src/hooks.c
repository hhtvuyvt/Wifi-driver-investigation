#include "include/driver.h"

// ================================================================
// FxStubDriverUnload
// ================================================================
VOID FxStubDriverUnload(_In_ PDRIVER_OBJECT DriverObject)
{
    // 1. Llamar al unload original si existe y no somos nosotros mismos (evita recursión infinita)
    if (g_Original_DriverUnload != NULL && g_Original_DriverUnload != (PDRIVER_UNLOAD)FxStubDriverUnload) {
        g_Original_DriverUnload(DriverObject);
    }

    // 2. Ejecutar la limpieza personalizada del driver (unbind de clases WDF, etc.)
    EvtDriverCleanup_Or_Destructor();
}

// ================================================================
// j_EvtDriverCleanup
// ================================================================
__int64 j_EvtDriverCleanup(VOID)
{
    // El NTSTATUS (32 bits) se extiende a 64 bits por convención de llamada x64
    return (__int64)EvtDriverCleanup_Or_Destructor();
}