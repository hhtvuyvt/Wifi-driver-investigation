// ================================================================
// init_callback_state.c
// Implementación de la inicialización del proveedor ETW del driver.
// Basado en el análisis de sub_140AD2000 (rtwlane.sys)
// ================================================================

#include "include/registration.h"
#include "include/wdf_types.h"
#include <evntrace.h>
#include <ntddk.h>

// ================================================================
// InitCallbackState
// ================================================================
ULONG NTAPI InitCallbackState(
	_Inout_ PRTL_ETW_REGISTRATION_STATE Context,
	_In_ PWSTR ProviderName,
	_In_ PWSTR GroupName)
{
	GUID providerGuid;
	NTSTATUS status;

	// 1. Calcular la dirección base de la estructura de traits.
	// Context->TraitsDataPtr apunta al campo TraitsSize (offset 0x10).
	// Restamos sizeof(GUID) (16 bytes) para llegar al inicio de la estructura.
	PRTL_ETW_PROVIDER_TRAITS traits =
		(PRTL_ETW_PROVIDER_TRAITS)((PUCHAR)Context->TraitsDataPtr - sizeof(GUID));

	// 2. Extraer el GUID para el registro
	providerGuid = traits->ProviderGuid;

	// 3. Guardar los punteros a las cadenas en el contexto para uso futuro
	Context->ProviderName = ProviderName;
	Context->GroupName = GroupName;

	// 4. Registrar el proveedor ETW en el sistema
	// NOTA: EtwEnableCallback está definido en stubs.c (sub_140041BF0)
	status = EtwRegister(
		&providerGuid,
		(PETWENABLECALLBACK)EtwEnableCallback,
		Context,
		&Context->RegHandle
	);

	// 5. Si el registro fue exitoso, configurar los metadatos (traits)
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