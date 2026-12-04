#ifndef HOOKS_H
#define HOOKS_H

#include "wdf_types.h"

// FxStubDriverUnload (anteriormente Custom_Realtek_DriverUnload)
// Intercepta el DriverUnload del sistema para ejecutar nuestra limpieza segura
VOID FxStubDriverUnload(_In_ PDRIVER_OBJECT DriverObject);

// Thunk wrapper para contextos que esperan un retorno de 64 bits (__int64)
__int64 j_EvtDriverCleanup(VOID);

#endif // HOOKS_H