// ================================================================
// phase2_post_bind_init.c — Implementación de FxStubInitTypes
// Función estándar del stub de KMDF para inicializar contextos WDF
// Dirección original: 0x14007BF30
// ================================================================

#include "include/driver.h"

// Declaraciones externas de la tabla de tipos (definidas en globals.c)
extern WDF_OBJECT_CONTEXT_TYPE_INFO Phase2_Table_Start[];
extern WDF_OBJECT_CONTEXT_TYPE_INFO Phase2_Table_End[];

// ================================================================
// FxStubInitTypes
// ================================================================

NTSTATUS FxStubInitTypes(VOID)
{
    PWDF_OBJECT_CONTEXT_TYPE_INFO currentTypeInfo;

    // 1. Verificación anti-tamper: start <= end
    if (Phase2_Table_Start > Phase2_Table_End) {
        return STATUS_INVALID_IMAGE_FORMAT; // 0xC000007B
    }

    // 2. Recorrer la tabla de tipos de contexto
    currentTypeInfo = Phase2_Table_Start;

    while (currentTypeInfo < Phase2_Table_End) {
        // 3. Verificar que el tamaño de la estructura sea correcto (0x28 = 40 bytes)
        if (currentTypeInfo->Size != 0x28) {
            return STATUS_INFO_LENGTH_MISMATCH; // 0xC0000004
        }

        // 4. Si hay una función de resolución de tipo único, llamarla y guardar el resultado
        if (currentTypeInfo->EvtDriverGetUniqueContextType != NULL) {
            currentTypeInfo->UniqueType = currentTypeInfo->EvtDriverGetUniqueContextType();
        }

        // 5. Avanzar al siguiente elemento de la tabla (0x28 bytes)
        currentTypeInfo = (PWDF_OBJECT_CONTEXT_TYPE_INFO)((PUCHAR)currentTypeInfo + 0x28);
    }

    // 6. Éxito
    return STATUS_SUCCESS;
}