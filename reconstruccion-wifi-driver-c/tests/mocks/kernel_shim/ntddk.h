#ifndef NTDDK_SHIM_H
#define NTDDK_SHIM_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#ifdef _MSC_VER
#include <sal.h>
#define NTAPI __stdcall
#define WINAPI __stdcall
#else
#define _In_
#define _Out_
#define _Inout_
#define _In_opt_
#define _Out_opt_
#define NTAPI
#define WINAPI
typedef long long __int64;
#endif

typedef void VOID, * PVOID, * HANDLE;
typedef char CHAR, * PSTR;
typedef const char* PCSTR;
typedef uint8_t UCHAR, * PUCHAR, BOOLEAN, KIRQL;
typedef uint16_t USHORT, * PUSHORT, WCHAR, * PWSTR;
typedef const WCHAR* PCWSTR;
typedef uint32_t ULONG, * PULONG;
typedef int32_t LONG, NTSTATUS;
typedef uint64_t ULONGLONG, ULONG64, ULONG_PTR, REGHANDLE, * PREGHANDLE;
typedef int64_t LONGLONG, LONG_PTR;
typedef size_t SIZE_T;
typedef ULONG_PTR KSPIN_LOCK, * PKSPIN_LOCK;

#define TRUE  1
#define FALSE 0

#define STATUS_SUCCESS                ((NTSTATUS)0x00000000L)
#define STATUS_UNSUCCESSFUL           ((NTSTATUS)0xC0000001L)
#define STATUS_INSUFFICIENT_RESOURCES ((NTSTATUS)0xC000009AL)
#define STATUS_INVALID_PARAMETER      ((NTSTATUS)0xC000000DL)

#define FIELD_OFFSET(type, field) ((ULONG)offsetof(type, field))
#define C_ASSERT(e) extern char __C_ASSERT__[(e) ? 1 : -1]
#define UNREFERENCED_PARAMETER(P) ((void)(P))

typedef struct _GUID {
    ULONG  Data1;
    USHORT Data2;
    USHORT Data3;
    UCHAR  Data4[8];
} GUID, * LPGUID;
typedef const GUID* LPCGUID;

typedef struct _LIST_ENTRY {
    struct _LIST_ENTRY* Flink;
    struct _LIST_ENTRY* Blink;
} LIST_ENTRY, * PLIST_ENTRY;

typedef struct _UNICODE_STRING {
    USHORT Length;
    USHORT MaximumLength;
    PWSTR  Buffer;
} UNICODE_STRING, * PUNICODE_STRING;
typedef const UNICODE_STRING* PCUNICODE_STRING;

typedef struct _LARGE_INTEGER {
    LONGLONG QuadPart;
} LARGE_INTEGER, * PLARGE_INTEGER;

typedef struct _KEVENT {
    UCHAR Reserved[0x18];
} KEVENT, * PKEVENT;

typedef struct _DEVICE_OBJECT {
    ULONG Dummy;
} DEVICE_OBJECT, * PDEVICE_OBJECT;

struct _DRIVER_OBJECT;
typedef VOID(*PDRIVER_UNLOAD)(struct _DRIVER_OBJECT* DriverObject);

typedef struct _DRIVER_OBJECT {
    PDRIVER_UNLOAD DriverUnload;
} DRIVER_OBJECT, * PDRIVER_OBJECT;

typedef struct _IRP {
    ULONG Dummy;
} IRP, * PIRP;

typedef VOID(*PKSTART_ROUTINE)(PVOID StartContext);

typedef struct _EVENT_DATA_DESCRIPTOR {
    ULONGLONG Ptr;
    ULONG     Size;
    ULONG     Reserved;
} EVENT_DATA_DESCRIPTOR, * PEVENT_DATA_DESCRIPTOR;

typedef struct _EVENT_FILTER_DESCRIPTOR {
    ULONGLONG Ptr;
    ULONG     Size;
    ULONG     Type;
} EVENT_FILTER_DESCRIPTOR, * PEVENT_FILTER_DESCRIPTOR;

typedef ULONG(NTAPI* PETWENABLECALLBACK)(
    _In_ LPCGUID SourceId,
    _In_ ULONG IsEnabled,
    _In_ UCHAR Level,
    _In_ ULONGLONG MatchAnyKeyword,
    _In_ ULONGLONG MatchAllKeyword,
    _In_opt_ PEVENT_FILTER_DESCRIPTOR FilterData,
    _Inout_opt_ PVOID CallbackContext
    );
typedef PETWENABLECALLBACK PENABLECALLBACK;

static inline VOID RtlCopyUnicodeString(
    PUNICODE_STRING DestinationString,
    PCUNICODE_STRING SourceString
) {
    if (DestinationString == NULL) {
        return;
    }
    if (SourceString == NULL || SourceString->Buffer == NULL || SourceString->Length == 0) {
        DestinationString->Length = 0;
        return;
    }
    USHORT bytesToCopy = SourceString->Length;
    if (bytesToCopy > DestinationString->MaximumLength) {
        bytesToCopy = DestinationString->MaximumLength;
    }
    memcpy(DestinationString->Buffer, SourceString->Buffer, bytesToCopy);
    DestinationString->Length = bytesToCopy;
}

#endif