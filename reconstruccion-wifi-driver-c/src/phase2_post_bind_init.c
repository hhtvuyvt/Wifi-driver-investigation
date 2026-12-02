// ================================================================
// Phase2_PostBindInit — Gate 2 de DriverEntry
// Documentacion: docs/Phase2_PostBindInit.md
// Direccion original: 0x14007BF30
// ================================================================

#include "include/driver.h"

NTSTATUS Phase2_PostBindInit(VOID)
{
    // Empezamos en el primer elemento de la tabla
    PPHASE2_ENTRY entry = Phase2_Table;

    // Recorremos la tabla hasta encontrar el centinela (Size == 0)
    while (entry != NULL && entry->Size != 0) {

        // Validar magic del entry [HECHO]
        if (entry->Size != PHASE2_ENTRY_SIZE) {
            return STATUS_INFO_LENGTH_MISMATCH;
        }

        // Invocar InitFn si existe [HECHO]
        // Sin error check: tolerancia a fallos
        if (entry->InitFn != NULL) {
            entry->InitResult = entry->InitFn();
        }

        // Avanzar al siguiente entry
        entry++;
    }

    return STATUS_SUCCESS;
}