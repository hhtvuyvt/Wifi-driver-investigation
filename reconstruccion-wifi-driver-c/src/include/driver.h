// ================================================================
// driver.h — Header maestro del driver reconstruido (NDIS 6.50 / WDI 1.1.9)
// ================================================================

#ifndef DRIVER_H
#define DRIVER_H

#pragma warning(disable: 4201)

// 1. Macros obligatorias del preprocesador para NDIS 6.x Miniport + WDM
#ifndef NDIS_MINIPORT_DRIVER
#define NDIS_MINIPORT_DRIVER 1
#endif

#ifndef NDIS_WDM
#define NDIS_WDM 1
#endif

#ifndef NDIS_SUPPORT_NDIS6
#define NDIS_SUPPORT_NDIS6 1
#endif

#ifndef NDIS650
#define NDIS650 1
#endif

#ifndef NDIS650_MINIPORT
#define NDIS650_MINIPORT 1
#endif

#ifndef NDIS_SUPPORT_NDIS650
#define NDIS_SUPPORT_NDIS650 1
#endif

#ifndef NDIS_SUPPORT_NDIS680
#define NDIS_SUPPORT_NDIS680 1
#endif

// 2. Cabeceras del WDK en orden estricto de dependencias
#include <ntddk.h>
#include <ndis.h>
#include <dot11wdi.h>
#include <wdf.h>
#include <wdfminiport.h>
#include <ntstrsafe.h>

// 3. Cabeceras propias del proyecto
#include "rtw_types.h"
#include "registration.h"
#include "cleanup.h"
#include "work_queues.h"
#include "wdi_adapter.h"
#include "threading.h"

// ================================================================
// Macros compartidas
// ================================================================
#ifndef SET_ADAPTER_STATE
#define SET_ADAPTER_STATE(adapter, state) \
    do { \
        if ((adapter) != NULL && (adapter)->StateMachine.Count < 32) { \
            (adapter)->StateMachine.States[(adapter)->StateMachine.Count++] = (state); \
        } \
    } while (0)
#endif

// ================================================================
// Estructuras de límites de tablas internas (Phase 2)
// ================================================================
typedef struct _PHASE2_TABLE_BOUNDARIES {
    UCHAR Start[0x10];
    UCHAR End;
} PHASE2_TABLE_BOUNDARIES;

C_ASSERT(FIELD_OFFSET(PHASE2_TABLE_BOUNDARIES, End) == 0x10);
extern PHASE2_TABLE_BOUNDARIES g_Phase2TableBoundaries;

// ================================================================
// Declaraciones de variables globales de Realtek (globals.c)
// ================================================================

// ── Contexto Global y Estado ETW ──
extern PVOID                      g_DriverRegistryContext;
extern RTW_DEVICE_CONTEXT         g_DeviceContext;
extern RTL_ETW_REGISTRATION_STATE g_EtwRegState;
extern ULONG                      g_OperationMode;
extern WCHAR                      RegistryPathBuffer2[260];
extern RTW_GLOBAL_DRIVER_CONTEXT  g_GlobalDriverState;

// ── Telemetría / TraceLogging / ETW ──
extern RTL_TRACE_PROVIDER         g_TraceProvider;
extern REGHANDLE                  g_EtwSystemRegHandle;
extern REGHANDLE                  g_EtwRegHandle;
extern GUID                       g_EtwProviderGuid;
extern PVOID                      g_EtwCallbackContext;
extern PVOID                      g_LogContext;
extern PVOID                      g_LogContextPhase;
extern PVOID                      dword_140594EB9;
extern PVOID                      dword_140594F03;
extern PVOID                      dword_140594F38;
extern const GUID                 WPP_Queue_TraceGuid;
extern const GUID                 WPP_Thread_TraceGuid;
extern PVOID                      g_LogDispatchFn;
extern PRTW_GLOBAL_DEBUG_CONTEXT  g_GlobalDebugContext;
extern RTW_GLOBAL_DRIVER_CONFIG   g_GlobalRegDefaults;
extern UCHAR                      g_GlobalHalSharedBuffer[0x1000];
extern RTW_SUBMODULE_DEBUG_TABLE  g_SubModuleDebugTable;
extern RTW_GLOBAL_LOCK_CONTEXT    g_GlobalLockCtx_B;

// Prototipos de inicialización temprana (driver_init_helpers.c)
LPCGUID  InitDeviceContext(_Out_ PDEVICE_SUB_COMPONENT SubComponentTable);
VOID     LogEventInit(VOID);
VOID     RegisterDevicesOrWmi(VOID);
NTSTATUS EtwRegisterIfNotRegistered(
    _In_     LPCGUID            ProviderId,
    _In_opt_ PETWENABLECALLBACK EnableCallback,
    _In_opt_ PVOID              CallbackContext,
    _Out_    PREGHANDLE         RegHandle
);
VOID     InitModuleA(VOID);
VOID     InitModuleB(VOID);
VOID     InitModuleC(VOID);
VOID     InitGlobalDebugContext(VOID);
VOID     CleanupGlobalDebugContext(VOID);

// ── Listas Globales y Sincronización ──
extern KSPIN_LOCK                 g_DeviceListLock;
extern LIST_ENTRY                 g_DeviceList;
extern LIST_ENTRY                 g_CallbackList;
extern LIST_ENTRY                 g_AdapterList;
extern LIST_ENTRY                 g_DeviceListHead;
extern LIST_ENTRY                 g_CallbackListHead;
extern LIST_ENTRY                 g_MiniportAdapterListHead;
extern LIST_ENTRY* g_AdapterListHead;

// ── NDIS / WDI ──
extern NDIS_HANDLE                NdisMiniportDriverHandle;
extern NDIS_HANDLE                NdisObjectHandle;
extern PVOID                      g_DriverObject2;
extern PVOID                      g_DeviceRegisterFn;

// ── Work Queues ──
extern NAMED_QUEUE                g_NicQueue;
extern NAMED_QUEUE                g_MemoryQueue;
extern NAMED_QUEUE                g_WifiIdleQueue;
extern NAMED_QUEUE                g_WifiSystemQueue;
extern NAMED_QUEUE                g_TimerIdleQueue;
extern NAMED_QUEUE                g_TimerSystemQueue;
extern NAMED_QUEUE                g_GlobalThreadQueue;
extern NAMED_QUEUE                g_TraceQueue;

extern KSPIN_LOCK                 g_MemoryQueueLock;
extern KSPIN_LOCK                 g_WifiStateLock;
extern KSPIN_LOCK                 g_TimerStateLock;

extern UCHAR                      g_WifiActiveFlag;
extern UCHAR                      g_TimerActiveFlag;
extern KIRQL                      g_WifiSavedIrql;
extern KIRQL                      g_TimerSavedIrql;
extern ULONG                      g_TimerActiveCount;

// ── WDI Adapter ──
extern ULONG                      g_AdapterCount;
extern PVOID                      g_AdapterHandle;
extern ULONG                      g_PciErrorFlags;

// ── Sub-component names ──
extern UCHAR                      g_SubCompName_DeviceExt[16];
extern UCHAR                      g_SubCompName_WcbQueue[16];
extern UCHAR                      g_SubCompName_DevQueue[16];
extern UCHAR                      g_SubCompName_Dpc[16];
extern UCHAR                      g_SubCompName_Reserved[16];
extern UCHAR                      g_SubCompName_Terminator[16];

// ================================================================
// Prototipos de funciones de Logging
// ================================================================
PVOID   GetLogContextPtr(VOID);
BOOLEAN ShouldLog(UCHAR MinLevel);
BOOLEAN ShouldLogVerbose(VOID);

// En src/include/driver.h: Declara las variables globales y los prototipos del gestor de memoria:

extern ULONG     g_AllocCount;
extern ULONGLONG g_TotalAllocatedBytes;
extern ULONG     g_FreeCount;
extern ULONGLONG g_TotalFreedBytes;

ULONG LookupNamedResource(_In_ PCSTR ResourceName);
ULONG AllocateTrackedMemory(_In_opt_ PWIFI_ADAPTER Adapter, _In_ ULONG Tag, _Out_ PVOID* OutBuffer, _In_ SIZE_T Size);
VOID  FreeTrackedMemory(_In_opt_ PVOID Buffer, _In_ SIZE_T Size);


#endif // DRIVER_H
