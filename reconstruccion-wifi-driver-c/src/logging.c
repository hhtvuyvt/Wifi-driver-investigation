// ================================================================
// logging.c — Sistema de logging WPP / TraceLogging del driver
// ================================================================

#include "include/driver.h"

// Flags WPP: SEQUENCE (0x01) | GUID (0x02) | TIMESTAMP (0x08) | SYSTEMINFO (0x20) = 0x2B (43)
#define WPP_TRACE_FLAGS_DEFAULT 0x2B

typedef NTSTATUS(*PFN_WMI_TRACE_MESSAGE)(
    _In_ TRACEHANDLE LoggerHandle,
    _In_ ULONG       MessageFlags,
    _In_ LPCGUID     MessageGuid,
    _In_ USHORT      MessageNumber,
    ...
    );

// ================================================================
// LogSimple (0x1400023C4)
// ================================================================
NTSTATUS LogSimple(
    _In_ PVOID   ContextPtr,
    _In_ ULONG   Tag,
    _In_ const VOID* LogData
)
{
    PFN_WMI_TRACE_MESSAGE traceFn = (PFN_WMI_TRACE_MESSAGE)g_LogDispatchFn;
    if (traceFn == NULL) {
        return STATUS_SUCCESS;
    }

    return traceFn(
        (TRACEHANDLE)ContextPtr,
        WPP_TRACE_FLAGS_DEFAULT,
        (LPCGUID)LogData,
        (USHORT)Tag,
        NULL
    );
}

// ================================================================
// LogEventNoName (0x1400023EC)
// ================================================================
NTSTATUS LogEventNoName(
    _In_ PVOID   ContextPtr,
    _In_ ULONG   Tag,
    _In_ const VOID* LogData,
    _In_ ULONG   ErrorCode
){
    ULONG errorOnStack = ErrorCode;
    PFN_WMI_TRACE_MESSAGE traceFn = (PFN_WMI_TRACE_MESSAGE)g_LogDispatchFn;

    if (traceFn == NULL) {
        return STATUS_SUCCESS;
    }

    return traceFn(
        (TRACEHANDLE)ContextPtr,
        WPP_TRACE_FLAGS_DEFAULT,
        (LPCGUID)LogData,
        (USHORT)Tag,
        &errorOnStack,
        sizeof(ULONG),
        NULL
    );
}

// ================================================================
// LogRich (0x14000F1C4)
// ================================================================
NTSTATUS LogRich(
    _In_ PVOID   ContextPtr,
    _In_ ULONG   Tag,
    _In_ const VOID* LogData,
    _In_ ULONG   Param1,
    _In_ ULONG   Param2,
    _In_ ULONG   Param3
)
{
    ULONG x = Param1;
    ULONG y = Param2;
    ULONG z = Param3;
    PFN_WMI_TRACE_MESSAGE traceFn = (PFN_WMI_TRACE_MESSAGE)g_LogDispatchFn;

    if (traceFn == NULL) {
        return STATUS_SUCCESS;
    }

    return traceFn(
        (TRACEHANDLE)ContextPtr,
        WPP_TRACE_FLAGS_DEFAULT,
        (LPCGUID)LogData,
        (USHORT)Tag,
        &x, sizeof(ULONG),
        &y, sizeof(ULONG),
        &z, sizeof(ULONG),
        NULL
    );
}

// ================================================================
// LogNamedEvent (0x14000F464)
// ================================================================
NTSTATUS LogNamedEvent(
    _In_     PVOID       ContextPtr,
    _In_     ULONG       Tag,
    _In_     const VOID* LogData,
    _In_opt_ const char* Name
)
{
    SIZE_T length;
    const char* safeName;
    PFN_WMI_TRACE_MESSAGE traceFn = (PFN_WMI_TRACE_MESSAGE)g_LogDispatchFn;

    if (traceFn == NULL) {
        return STATUS_SUCCESS;
    }

    if (Name != NULL) {
        length = strlen(Name) + 1;
        safeName = Name;
    }
    else {
        length = 5; // "NULL\0"
        safeName = "NULL";
    }

    return traceFn(
        (TRACEHANDLE)ContextPtr,
        WPP_TRACE_FLAGS_DEFAULT,
        (LPCGUID)LogData,
        (USHORT)Tag,
        (PVOID)safeName,
        (ULONG)length,
        NULL
    );
}

// ================================================================
// EtwWriteWrapper (0x140001000 — TraceLogging _tlgWriteTransfer_EtwWriteTransfer)
// ================================================================
NTSTATUS EtwWriteWrapper(
    _In_     __int64                ProviderContext,
    _In_     const UCHAR* EventMetadata,
    _In_opt_ LPCGUID                ActivityId,
    _In_opt_ LPCGUID                RelatedActivityId,
    _In_     ULONG                  UserDataCount,
    _Inout_  PEVENT_DATA_DESCRIPTOR UserData
)
{
    EVENT_DESCRIPTOR eventDescriptor;
    REGHANDLE regHandle;

    if (ProviderContext == 0 || EventMetadata == NULL || UserData == NULL || UserDataCount < 2) {
        return STATUS_INVALID_PARAMETER;
    }

    regHandle = *(REGHANDLE*)(ProviderContext + 32);
    if (regHandle == 0) {
        return STATUS_SUCCESS;
    }

    RtlZeroMemory(&eventDescriptor, sizeof(eventDescriptor));
    *(DWORD*)&eventDescriptor.Id = (DWORD)(*EventMetadata) << 24;
    *(DWORD*)&eventDescriptor.Level = *(const USHORT*)(EventMetadata + 1);
    eventDescriptor.Keyword = *(const ULONGLONG*)(EventMetadata + 3);

    // Descriptor 0: Metadatos del proveedor TraceLogging
    UserData[0].Ptr = *(ULONGLONG*)(ProviderContext + 8);
    UserData[0].Size = **(USHORT**)(ProviderContext + 8);
    UserData[0].Reserved = EVENT_DATA_DESCRIPTOR_TYPE_PROVIDER_METADATA; // 2

    // Descriptor 1: Metadatos del evento TraceLogging
    UserData[1].Ptr = (ULONGLONG)(EventMetadata + 11);
    UserData[1].Size = *(const USHORT*)(EventMetadata + 11);
    UserData[1].Reserved = EVENT_DATA_DESCRIPTOR_TYPE_EVENT_METADATA; // 1

    return EtwWriteTransfer(
        regHandle,
        &eventDescriptor,
        ActivityId,
        RelatedActivityId,
        UserDataCount,
        UserData
    );
}

// ================================================================
// Helpers de consulta de nivel WPP
// ================================================================
BOOLEAN ShouldLog(_In_ UCHAR MinLevel)
{
    if (g_TraceProvider.Enabled == 0 || g_TraceProvider.Level < MinLevel) {
        return FALSE;
    }
    return ((g_TraceProvider.KeywordMask & 0x02) != 0) ? TRUE : FALSE;
}

PVOID GetLogContextPtr(VOID)
{
    return g_TraceProvider.ContextPtr;
}

BOOLEAN ShouldLogVerbose(VOID)
{
    return (g_TraceProvider.Enabled != 0 && g_TraceProvider.Level > 4) ? TRUE : FALSE;
}
