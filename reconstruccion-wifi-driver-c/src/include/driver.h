// ================================================================
// driver.h — Header maestro del driver reconstruido
// ================================================================

#ifndef DRIVER_H
#define DRIVER_H

#include <ntddk.h>
#include <ndis.h>
#include <ntstrsafe.h>

// Inclusión de cabeceras del proyecto
#include "wdf_types.h"
#include "registration.h"
#include "hooks.h"
#include "cleanup.h"
#include "work_queues.h"
#include "wdi_adapter.h"
#include "threading.h"

// ================================================================
// Declaraciones de variables globales (definidas en globals.c)
// ================================================================

// ── DriverEntry & WDF ──
extern UNICODE_STRING        DestinationString;
extern WCHAR                 RegistryPathBuffer[REGISTRY_PATH_BUF_SIZE];
extern PVOID                 pWdfGlobals;
extern PVOID                 g_DriverObject_Backup;
extern PDRIVER_UNLOAD        g_Original_DriverUnload;
extern PVOID                 g_Internal_Wifi_Callback;
extern PVOID                 g_Internal_Wifi_Callback_Backup;
extern WDF_BIND_INFO         g_WdfBindInfo;

extern UCHAR                 ClassBindTable_Header[16];
extern UCHAR                 ClassBindTable_Entries[WDF_CLASS_ENTRY_SIZE];
extern PVOID                 g_CurrentClassEntry;

extern WDF_OBJECT_CONTEXT_TYPE_INFO Phase2_Table_Start[1];
extern WDF_OBJECT_CONTEXT_TYPE_INFO Phase2_Table_End[1];

// ── Realtek Driver Main ──
extern PVOID                 g_DriverRegistryContext;
extern PVOID                 g_DeviceContext;
extern RTL_ETW_REGISTRATION_STATE g_EtwRegState;
extern ULONG                 g_OperationMode;

// ── Telemetría / TraceLogging ──
extern RTL_TRACE_PROVIDER    g_TraceProvider;

// ── Listas Globales ──
extern KSPIN_LOCK            g_DeviceListLock;
extern LIST_ENTRY            g_DeviceList;
extern LIST_ENTRY            g_CallbackList;
extern LIST_ENTRY            g_AdapterList;
extern LIST_ENTRY* g_DeviceListHead;
extern LIST_ENTRY* g_CallbackListHead;
extern LIST_ENTRY* g_AdapterListHead;
extern WCHAR                 RegistryPathBuffer2[260];

// ── ETW / Logging ──
extern REGHANDLE             g_EtwSystemRegHandle;
extern REGHANDLE             g_EtwRegHandle;
extern GUID                  g_EtwProviderGuid;
extern PVOID                 g_EtwCallbackContext;
extern PVOID                 g_LogContext;
extern PVOID                 g_LogContextPhase;
extern PVOID                 dword_140594EB9;
extern PVOID                 dword_140594F03;
extern PVOID                 dword_140594F38;
extern PVOID                 dword_140594AF8;

// ── NDIS ──
extern PVOID                 NdisMiniportDriverHandle;
extern PVOID                 NdisObjectHandle;
extern PVOID                 g_DriverObject2;

// ── WDF FuncTable ──
extern PVOID                 g_WdfDriverCreateFn;
extern PVOID                 g_WdfDeviceCreateFn;
extern PVOID                 g_DeviceRegisterFn;

// ── Logging dispatcher ──
extern PVOID                 g_LogDispatchFn;

// ── Debug ──
extern PVOID                 g_GlobalDebugContext;

// ── Work Queues ──
extern NAMED_QUEUE           g_NicQueue;
extern NAMED_QUEUE           g_MemoryQueue;
extern NAMED_QUEUE           g_WifiIdleQueue;
extern NAMED_QUEUE           g_WifiSystemQueue;
extern NAMED_QUEUE           g_TimerIdleQueue;
extern NAMED_QUEUE           g_TimerSystemQueue;
extern NAMED_QUEUE           g_GlobalThreadQueue;
extern NAMED_QUEUE           g_TraceQueue;

extern KSPIN_LOCK            g_MemoryQueueLock;
extern KSPIN_LOCK            g_WifiStateLock;
extern KSPIN_LOCK            g_TimerStateLock;

extern UCHAR                 g_WifiActiveFlag;
extern UCHAR                 g_TimerActiveFlag;
extern KIRQL                 g_WifiSavedIrql;
extern KIRQL                 g_TimerSavedIrql;
extern ULONG                 g_TimerActiveCount;

// ── WDI Adapter ──
extern ULONG                 g_AdapterCount;
extern PVOID                 g_AdapterHandle;
extern ULONG                 g_PciErrorFlags;

// ── Sub-component names ──
extern UCHAR                 g_SubCompName_DeviceExt[16];
extern UCHAR                 g_SubCompName_WcbQueue[16];
extern UCHAR                 g_SubCompName_DevQueue[16];
extern UCHAR                 g_SubCompName_Dpc[16];
extern UCHAR                 g_SubCompName_Reserved[16];
extern UCHAR                 g_SubCompName_Terminator[16];

// ================================================================
// Declaraciones de funciones de Logging y Driver Main
// ================================================================
extern RTL_TRACE_PROVIDER g_TraceProvider;

// Prototipos de funciones (definidas en logging.c y stubs.c)
PVOID GetLogContextPtr(VOID);
BOOLEAN ShouldLog(UCHAR MinLevel);
NTSTATUS RealtekDriverMain(PDRIVER_OBJECT DriverObject, PCUNICODE_STRING RegistryPath);

#endif // DRIVER_H