// ================================================================
// globals.c — Definición de variables globales del driver (espejo de driver.h)
// ================================================================

#include "include/driver.h"

// ── Estructuras de límites de tablas internas (Phase 2) ──
PHASE2_TABLE_BOUNDARIES    g_Phase2TableBoundaries = { 0 };

// ── Contexto Global y Estado ETW ──────────────────────────
PVOID                      g_DriverRegistryContext = NULL;
RTW_DEVICE_CONTEXT         g_DeviceContext = { 0 };
RTL_ETW_REGISTRATION_STATE g_EtwRegState = { 0 };
ULONG                      g_OperationMode = 0;
WCHAR                      RegistryPathBuffer2[260] = { 0 };
RTW_GLOBAL_DRIVER_CONTEXT  g_GlobalDriverState = { 0 };

// ── Telemetría / TraceLogging / ETW ───────────────────────
RTL_TRACE_PROVIDER         g_TraceProvider = { 0 };
REGHANDLE                  g_EtwSystemRegHandle = 0;
REGHANDLE                  g_EtwRegHandle = 0;
GUID                       g_EtwProviderGuid = { 0 };
PVOID                      g_EtwCallbackContext = NULL;
PVOID                      g_LogContext = NULL;
PVOID                      g_LogContextPhase = NULL;
PVOID                      dword_140594EB9 = NULL;
PVOID                      dword_140594F03 = NULL;
PVOID                      dword_140594F38 = NULL;
PVOID                      dword_140594AF8 = NULL;
const GUID                 WPP_Queue_TraceGuid = { 0x11111111, 0x2222, 0x3333,{ 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xAA, 0xBB } };
const GUID                 WPP_Thread_TraceGuid = { 0x22222222, 0x3333, 0x4444,{ 0x55, 0x66, 0x77, 0x88, 0x99, 0xAA, 0xBB, 0xCC } };
PVOID                      g_LogDispatchFn = NULL;
PRTW_GLOBAL_DEBUG_CONTEXT g_GlobalDebugContext = NULL;
RTW_GLOBAL_DRIVER_CONFIG  g_GlobalRegDefaults = { 0 };
UCHAR                     g_GlobalHalSharedBuffer[0x1000] = { 0 };
RTW_SUBMODULE_DEBUG_TABLE g_SubModuleDebugTable = { 0 };
RTW_GLOBAL_LOCK_CONTEXT   g_GlobalLockCtx_B = { 0 };

// ── Listas Globales y Sincronización ──────────────────────
KSPIN_LOCK                 g_DeviceListLock = 0;
LIST_ENTRY                 g_DeviceList = { 0 };
LIST_ENTRY                 g_CallbackList = { 0 };
LIST_ENTRY                 g_AdapterList = { 0 };
LIST_ENTRY                 g_DeviceListHead = { 0 };
LIST_ENTRY                 g_CallbackListHead = { 0 };
LIST_ENTRY                 g_MiniportAdapterListHead = { 0 };
LIST_ENTRY* g_AdapterListHead = NULL;

// ── NDIS / WDI ────────────────────────────────────────────
NDIS_HANDLE                NdisMiniportDriverHandle = NULL;
NDIS_HANDLE                NdisObjectHandle = NULL;
PVOID                      g_DriverObject2 = NULL;
PVOID                      g_DeviceRegisterFn = NULL;

// ── Work Queues ───────────────────────────────────────────
NAMED_QUEUE                g_NicQueue = { 0 };
NAMED_QUEUE                g_MemoryQueue = { 0 };
NAMED_QUEUE                g_WifiIdleQueue = { 0 };
NAMED_QUEUE                g_WifiSystemQueue = { 0 };
NAMED_QUEUE                g_TimerIdleQueue = { 0 };
NAMED_QUEUE                g_TimerSystemQueue = { 0 };
NAMED_QUEUE                g_GlobalThreadQueue = { 0 };
NAMED_QUEUE                g_TraceQueue = { 0 };

KSPIN_LOCK                 g_MemoryQueueLock = 0;
KSPIN_LOCK                 g_WifiStateLock = 0;
KSPIN_LOCK                 g_TimerStateLock = 0;

UCHAR                      g_WifiActiveFlag = 0;
UCHAR                      g_TimerActiveFlag = 0;
KIRQL                      g_WifiSavedIrql = 0;
KIRQL                      g_TimerSavedIrql = 0;
ULONG                      g_TimerActiveCount = 0;

// ── WDI Adapter ───────────────────────────────────────────
ULONG                      g_AdapterCount = 0;
PVOID                      g_AdapterHandle = NULL;
ULONG                      g_PciErrorFlags = 0;

// ── Sub-component names ──────────────────────────────────
UCHAR                      g_SubCompName_DeviceExt[16] = { 0 };
UCHAR                      g_SubCompName_WcbQueue[16] = { 0 };
UCHAR                      g_SubCompName_DevQueue[16] = { 0 };
UCHAR                      g_SubCompName_Dpc[16] = { 0 };
UCHAR                      g_SubCompName_Reserved[16] = { 0 };
UCHAR                      g_SubCompName_Terminator[16] = { 0 };

// ── Estadísticas de Memoria Rastreada (memory.c) ──────────
ULONG     g_AllocCount = 0;
ULONGLONG g_TotalAllocatedBytes = 0;
ULONG     g_FreeCount = 0;
ULONGLONG g_TotalFreedBytes = 0;
