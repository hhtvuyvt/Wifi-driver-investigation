#ifndef CLEANUP_H
#define CLEANUP_H

#include "wdf_types.h"

// CORREGIDO: Retorno cambió de VOID a NTSTATUS
NTSTATUS EvtDriverCleanup_Or_Destructor(VOID);
NTSTATUS FxStubUnbindClasses(PWDF_BIND_INFO BindInfo);

#endif // CLEANUP_H