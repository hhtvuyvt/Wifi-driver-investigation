#include "include/driver.h"

// CORREGIDO: Firma real de WdfVersionUnbind (PDRIVER_OBJECT, no PUNICODE_STRING)
extern NTSTATUS WdfVersionUnbind(PDRIVER_OBJECT DriverObject, PWDF_BIND_INFO BindInfo, PVOID WdfGlobals);
extern NTSTATUS WdfVersionUnbindClass(PWDF_BIND_INFO BindInfo, PVOID WdfGlobals, PWDF_CLASS_BIND_ENTRY ClassEntry);

// ================================================================
// FxStubUnbindClasses (FxStubUnbindClasses)
// Función estándar del stub KMDF para desvincular clases WDF
// ================================================================
NTSTATUS FxStubUnbindClasses(PWDF_BIND_INFO BindInfo)
{
    PWDF_CLASS_BIND_ENTRY entry;
    NTSTATUS status = STATUS_SUCCESS;

    // Si no hay entradas procesadas o el puntero es inválido, salir
    if (g_CurrentClassEntry == (PVOID)&ClassBindTable_Header ||
        (ULONG_PTR)g_CurrentClassEntry <= (ULONG_PTR)&ClassBindTable_Entries) {
        return STATUS_SUCCESS;
    }

    // Iterar desde el INICIO de la tabla hasta g_CurrentClassEntry
    entry = (PWDF_CLASS_BIND_ENTRY)&ClassBindTable_Entries;

    do {
        if (entry->CustomUnbindFn == NULL) {
            // Sin callback personalizado: usar el unbind estándar de WDF
            status = WdfVersionUnbindClass(BindInfo, pWdfGlobals, entry);
        }
        else {
            // Con callback personalizado: invocarlo
            PFN_CUSTOM_CLASS_UNBIND fn = (PFN_CUSTOM_CLASS_UNBIND)entry->CustomUnbindFn;
            status = fn((PVOID)WdfVersionUnbindClass, BindInfo, pWdfGlobals, entry);
        }

        // Avanzar al siguiente entry (0x50 bytes = WDF_CLASS_ENTRY_SIZE)
        entry = (PWDF_CLASS_BIND_ENTRY)((PUCHAR)entry + WDF_CLASS_ENTRY_SIZE);

    } while ((PVOID)entry <= g_CurrentClassEntry);

    return status;
}

// ================================================================
// EvtDriverCleanup_Or_Destructor
// ================================================================
NTSTATUS EvtDriverCleanup_Or_Destructor(VOID)
{
    NTSTATUS status;

    // 1. Desvincular todas las clases WDF registradas
    status = FxStubUnbindClasses(&g_WdfBindInfo);

    // 2. CORREGIDO: Pasar el DriverObject real, no DestinationString
    if (NT_SUCCESS(status)) {
        status = WdfVersionUnbind((PDRIVER_OBJECT)g_DriverObject_Backup, &g_WdfBindInfo, pWdfGlobals);
    }

    return status;
}