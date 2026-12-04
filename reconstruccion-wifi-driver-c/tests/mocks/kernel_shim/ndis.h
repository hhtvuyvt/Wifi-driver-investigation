#ifndef NDIS_SHIM_H
#define NDIS_SHIM_H

#include "ntddk.h"

typedef PVOID NDIS_HANDLE, * PNDIS_HANDLE;
typedef NTSTATUS NDIS_STATUS;

typedef struct _NDIS_OBJECT_HEADER {
    UCHAR  Type;
    UCHAR  Revision;
    USHORT Size;
} NDIS_OBJECT_HEADER, * PNDIS_OBJECT_HEADER;

typedef struct _NDIS_EVENT {
    KEVENT Event;
} NDIS_EVENT, * PNDIS_EVENT;

typedef struct _NDIS_MINIPORT_DRIVER_CHARACTERISTICS {
    NDIS_OBJECT_HEADER Header;
    UCHAR MajorNdisVersion;
    UCHAR MinorNdisVersion;
    UCHAR MajorDriverVersion;
    UCHAR MinorDriverVersion;
    ULONG Flags;
    PVOID SetOptionsHandler;
    PVOID InitializeHandlerEx;
    PVOID HaltHandlerEx;
    PVOID UnloadHandler;
    PVOID PauseHandler;
    PVOID RestartHandler;
    PVOID OidRequestHandler;
    PVOID SendNetBufferListsHandler;
    PVOID ReturnNetBufferListsHandler;
    PVOID CancelSendHandler;
    PVOID CheckForHangHandlerEx;
    PVOID ResetHandlerEx;
    PVOID DevicePnPEventNotifyHandler;
    PVOID ShutdownHandlerEx;
    PVOID CancelOidRequestHandler;
    PVOID DirectOidRequestHandler;
    PVOID CancelDirectOidRequestHandler;
    PVOID SynchronousOidRequestHandler;
    PVOID CancelSynchronousOidRequestHandler;
} NDIS_MINIPORT_DRIVER_CHARACTERISTICS, * PNDIS_MINIPORT_DRIVER_CHARACTERISTICS;

#endif