// ================================================================
// init_callback_state.c — Registro de proveedor TraceLogging ETW (sub_140AD2000)
// ================================================================

#include "include/driver.h"
#include <evntrace.h>

// ================================================================
// InitCallbackState
// ================================================================
ULONG NTAPI InitCallbackState(
    _Inout_  PRTL_ETW_REGISTRATION_STATE Context,
    _In_opt_ PWSTR                       ProviderName,
    _In_opt_ PWSTR                       GroupName
)
{
    GUID providerGuid;
    NTSTATUS status;
    PRTL_ETW_PROVIDER_TRAITS traits;

    if (Context == NULL || Context->TraitsDataPtr == NULL) {
        return (ULONG)STATUS_INVALID_PARAMETER;
    }

    // Context->TraitsDataPtr apunta al campo TraitsSize (+0x10).
    // Restamos sizeof(GUID) (16 bytes) para llegar al inicio de la estructura.
    traits = (PRTL_ETW_PROVIDER_TRAITS)((PUCHAR)Context->TraitsDataPtr - sizeof(GUID));
    providerGuid = traits->ProviderGuid;

    Context->ProviderName = ProviderName;
    Context->GroupName = GroupName;

    status = EtwRegister(
        &providerGuid,
        EtwEnableCallback,
        Context,
        &Context->RegHandle
    );

    if (NT_SUCCESS(status)) {
        status = EtwSetInformation(
            Context->RegHandle,
            EventProviderSetTraits,
            Context->TraitsDataPtr,
            traits->TraitsSize
        );
    }

    return (ULONG)status;
}
