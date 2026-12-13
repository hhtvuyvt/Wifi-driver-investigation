#ifndef REGISTRATION_H
#define REGISTRATION_H

#include <ntddk.h>
#include <ndis.h>
#include <dot11wdi.h>
#include "rtw_types.h"

NDIS_STATUS RtwRegisterMiniportWrapper(
    _In_    PDRIVER_OBJECT                        DriverObject,
    _In_    PCUNICODE_STRING                      RegistryPath,
    _Inout_ PNDIS_MINIPORT_DRIVER_CHARACTERISTICS NdisChars
);

NDIS_STATUS RtwInternalRegisterWdiMiniport(
    _In_  PRTW_GLOBAL_DRIVER_CONTEXT                GlobalContext,
    _In_  PNDIS_MINIPORT_DRIVER_CHARACTERISTICS     NdisChars,
    _In_  PNDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS WdiChars,
    _Out_ PNDIS_HANDLE                              NdisDriverHandle
);

#endif // REGISTRATION_H
