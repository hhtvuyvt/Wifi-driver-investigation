// ================================================================
// wdf_types.h — Tipos custom del driver
// Única fuente de verdad para todos los tipos custom.
// NO redefine tipos del WDK.
// ================================================================

#ifndef WDF_TYPES_H
#define WDF_TYPES_H

#pragma warning(push)
#pragma warning(disable : 4201)
#include <ndis.h>
#include <ntddk.h>
#include <ntstrsafe.h>
#pragma warning(pop)

// ================================================================
// Constantes
// ================================================================

#define REGISTRY_PATH_BUF_SIZE 0x208
#define WDF_CLASS_ENTRY_SIZE 0x50

// ================================================================
// WDF_VERSION
// ================================================================

typedef struct _WDF_VERSION {
  ULONG Major;
  ULONG Minor;
  ULONG Build;
} WDF_VERSION;

// ================================================================
// WDF_BIND_INFO
// ================================================================

typedef struct _WDF_BIND_INFO {
  ULONG Size;
  const char *ComponentName;
  WDF_VERSION Version;
  ULONG FuncCount;
  PVOID FuncTable;
  PVOID Out0;
} WDF_BIND_INFO, *PWDF_BIND_INFO;

// ================================================================
// DRV_WDF_CONFIG — nuestra versión del config WDF
// (el WDK tiene WDF_DRIVER_CONFIG con campos diferentes)
// ================================================================

typedef struct _DRV_WDF_CONFIG {
  ULONG Size;
  PVOID EvtDriverUnload;
  ULONG Flags;
} DRV_WDF_CONFIG;

// ================================================================
// WDF_CLASS_BIND_ENTRY (0x50 bytes)
// ================================================================

typedef NTSTATUS (*PFN_CUSTOM_CLASS_BIND)(PVOID, PWDF_BIND_INFO, PVOID, PVOID);
typedef NTSTATUS (*PFN_CUSTOM_CLASS_UNBIND)(PVOID, PWDF_BIND_INFO, PVOID,
                                            PVOID);

typedef struct _WDF_CLASS_BIND_ENTRY {
  ULONG Size;
  UCHAR Reserved1[0x34];
  PVOID CustomBindFn;
  PVOID CustomUnbindFn;
  UCHAR Reserved2[0x08];
} WDF_CLASS_BIND_ENTRY, *PWDF_CLASS_BIND_ENTRY;

// ================================================================
// DEVICE_LIST_HEAD
// ================================================================

typedef struct _DEVICE_LIST_HEAD {
  PVOID Flink;
  PVOID Blink;
  PVOID Unknown1;
  PVOID ContextPtr;
  UCHAR Pad1[9];
  UCHAR TipoBus;
  UCHAR Pad2[2];
  ULONG Flags;
  UCHAR Pad3[36];
} DEVICE_LIST_HEAD;

// ================================================================
// DEVICE_SUB_COMPONENT (0x40 bytes)
// ================================================================

typedef struct _DEVICE_SUB_COMPONENT {
  PVOID State;
  PVOID Name;
  PVOID Context;
  PVOID Reserved1;
  PVOID Flags;
  PVOID IsActive;
  PVOID Reserved2;
  PVOID Reserved3;
} DEVICE_SUB_COMPONENT, *PDEVICE_SUB_COMPONENT;

// ================================================================
// NAMED_QUEUE (0x48 bytes)
// ================================================================

typedef struct _NAMED_QUEUE {
  LIST_ENTRY ListHead;
  KSPIN_LOCK Lock;
  PVOID Unknown1;
  ULONG State;
  CHAR Name[36];
} NAMED_QUEUE, *PNAMED_QUEUE;

// ================================================================
// ADAPTER_THREAD_CONTEXT
// ================================================================

#define THREAD_STATE_READY 0x01
#define THREAD_STATE_STARTING 0x02
#define THREAD_STATE_STARTED 0x08
#define THREAD_STATE_STOPPING 0x10
#define THREAD_STATE_RUNNING 0x40

typedef struct _ADAPTER_THREAD_CONTEXT {
  PVOID Adapter;
  UCHAR State;
  UCHAR Pad1[7];
  PVOID Event;
  PVOID Param;
  PVOID StartRoutine;
  PVOID ThreadHandle;
  USHORT ActiveCount;
  USHORT CompletedCount;
  UCHAR Priority;
  CHAR Name[36];
  UCHAR Flag;
} ADAPTER_THREAD_CONTEXT, *PADAPTER_THREAD_CONTEXT;

// ================================================================
// ADAPTER_THREAD_EVENT (0x50 bytes)
// ================================================================

typedef struct _ADAPTER_THREAD_EVENT {
  NDIS_EVENT ReadyEvent;
  NDIS_EVENT StopEvent;
  KSPIN_LOCK Lock;
  KIRQL SavedIrql;
  PVOID KThread;
} ADAPTER_THREAD_EVENT, *PADAPTER_THREAD_EVENT;

// ================================================================
// ADAPTER_STATE_MACHINE
// ================================================================

#define ADAPTER_STATE_ALLOCATED 1
#define ADAPTER_STATE_POST_DEVICE 3
#define ADAPTER_STATE_CONFIGURED 11
#define ADAPTER_STATE_HW_INIT 4
#define ADAPTER_STATE_POST_INIT 13
#define ADAPTER_STATE_PRE_PNP 7

typedef struct _ADAPTER_STATE_MACHINE {
  UCHAR Count;
  UCHAR Pad[3];
  ULONG States[32];
} ADAPTER_STATE_MACHINE;

// ================================================================
// WDI_ADAPTER_CONTEXT
// ================================================================

typedef struct _WDI_ADAPTER_CONTEXT {
  ULONG Header;
  PVOID Adapter;
  ULONG CapabilitiesSize;
  ULONG Version;
} WDI_ADAPTER_CONTEXT, *PWDI_ADAPTER_CONTEXT;

// ================================================================
// EVENT_DATA_DESC
// ================================================================

typedef struct _EVENT_DATA_DESC {
  ULONGLONG Ptr;
  ULONG Size;
  ULONG Type;
} EVENT_DATA_DESC;

// ================================================================
// ETW / LOGGING STRUCTURES
// ================================================================

#ifndef EventProviderSetTraits
#define EventProviderSetTraits ((EVENT_INFO_CLASS)1)
#endif

// Layout en memoria deducido: [GUID 16B] [TraitsSize 2B] [TraitsData...]
// El puntero que tenemos (TraitsDataPtr) apunta directamente a TraitsSize.
typedef struct _RTL_ETW_PROVIDER_TRAITS {
  GUID ProviderGuid; // Offset 0x00 (16 bytes) - NO se pasa a EtwSetInformation
  USHORT TraitsSize; // Offset 0x10 - Aquí apunta Context->TraitsDataPtr
  UCHAR TraitsData[1]; // Offset 0x12 - Flexible array member para los datos
                       // reales
} RTL_ETW_PROVIDER_TRAITS, *PRTL_ETW_PROVIDER_TRAITS;

// Contexto de registro ETW (lo que recibe InitCallbackState)
// Basado en los índices del array observados en el pseudocódigo: [0], [1], [4],
// [5], [6]
typedef struct _RTL_ETW_REGISTRATION_STATE {
  ULONGLONG InitState; // [0] Probablemente g_InitState o flags
  PVOID TraitsDataPtr; // [1] Apunta a TraitsSize (offset 0x10 de la struct
                       // anterior)
  ULONGLONG Unknown2;  // [2]
  ULONGLONG Unknown3;  // [3]
  REGHANDLE RegHandle; // [4] Output de EtwRegister
  PWSTR ProviderName;  // [5] (a2) - Nombre del proveedor (probablemente NULL)
  PWSTR GroupName;     // [6] (a3) - Nombre del grupo (probablemente NULL)
} RTL_ETW_REGISTRATION_STATE, *PRTL_ETW_REGISTRATION_STATE;

// Firma del callback de ETW (sub_140041BF0)
// NOTA: Verificar en IDA si esta firma coincide exactamente. Si es un stub
// vacío, el compilador igual la aceptará siempre que los tipos de los primeros
// parámetros coincidan.
typedef ULONG(NTAPI *PFN_ETW_ENABLE_CALLBACK)(
    _In_ LPCGUID SourceId, _In_ ULONG IsEnabled, _In_ UCHAR Level,
    _In_ ULONGLONG MatchAnyKeyword, _In_ ULONGLONG MatchAllKeyword,
    _In_ PEVENT_FILTER_DESCRIPTOR FilterData, _Inout_ PVOID CallbackContext);

// Declaración de la función de inicialización
ULONG NTAPI InitCallbackState(_Inout_ PRTL_ETW_REGISTRATION_STATE Context,
                              _In_ PWSTR ProviderName, _In_ PWSTR GroupName);

// ================================================================
// NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS (custom)
// ================================================================

typedef struct _NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS {
  NDIS_OBJECT_HEADER Header;
  ULONG WdiVersion;
  PVOID AllocateAdapterHandler;
  PVOID FreeAdapterHandler;
  PVOID OpenAdapterHandler;
  PVOID CloseAdapterHandler;
  PVOID TalTxRxInitializeHandler;
  PVOID TalTxRxDeinitializeHandler;
  PVOID HangDiagnoseHandler;
  PVOID StartOperationHandler;
  PVOID StopOperationHandler;
  PVOID PostPauseHandler;
  PVOID LeIdleNotificationHandler;
} NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS;

// ================================================================
// BATCH_INDICATION_CONTEXT (Sub-estructura de 40 bytes / 0x28)
// Probablemente contiene una LIST_ENTRY, KSPIN_LOCK y contadores
// ================================================================
typedef struct _BATCH_INDICATION_CONTEXT {
	// Como no hemos analizado el interior de estos 40 bytes, 
	// lo dejamos como un bloque opaco por ahora, pero ya sabemos su propósito.
	UCHAR Reserved[0x28];
} BATCH_INDICATION_CONTEXT, * PBATCH_INDICATION_CONTEXT;

// ================================================================
// CHNL_COMM_CONTEXT (Sub-estructura de 24 bytes / 0x18)
// Probablemente gestiona la cola de comandos hacia el firmware.
// Tamaño típico: LIST_ENTRY (16) + KSPIN_LOCK (8) = 24 bytes.
// ================================================================
typedef struct _CHNL_COMM_CONTEXT {
	UCHAR Reserved[0x18];
	// TODO: Desglosar en LIST_ENTRY CommandQueue y KSPIN_LOCK Lock 
	// cuando analicemos las funciones que usan esta estructura.
} CHNL_COMM_CONTEXT, * PCHNL_COMM_CONTEXT;

// ================================================================
// DOT11D_CONTEXT (Sub-estructura de 4416 bytes / 0x1140)
// Gestiona las regulaciones de dominio (país, canales, potencia Tx)
// ================================================================
typedef struct _DOT11D_CONTEXT {
	// Tamaño total: 0x1140 (4416 bytes)
	// Probablemente contiene tablas de países, límites de potencia, 
	// y un sub-contexto inicializado por sub_14011816C.
	UCHAR Reserved[0x1140];
} DOT11D_CONTEXT, * PDOT11D_CONTEXT;

// ================================================================
// PORT_COMMON_INFO (Actualizado con Dot11d)
// ================================================================
typedef struct _PORT_COMMON_INFO {
	PWIFI_ADAPTER             ParentAdapter;            // +0x0000 (Back-pointer)
	UCHAR                     Unknown1[0x8888];         // +0x0008 a +0x8887

	PBATCH_INDICATION_CONTEXT BatchIndicationContext;   // +0x8888 (Puntero, 8 bytes)
	PCHNL_COMM_CONTEXT        ChnlCommContext;          // +0x8890 (Puntero, 8 bytes)

	UCHAR                     Unknown2[0x30];           // +0x8898 a +0x88C7 (48 bytes de relleno)

	// HALLAZGO de sub_1401118C0 (Tag 93):
	PDOT11D_CONTEXT           Dot11dContext;            // +0x88C8 (Puntero a buffer de 0x1140)

	UCHAR                     Unknown3[0x18];           // +0x88D0 a +0x88E7 (24 bytes de relleno)

	PVOID                     QueueHead1;               // +0x88E8
	PVOID                     QueueHead2;               // +0x88F0
	UCHAR                     Unknown4[0x14];           // +0x88F8 a +0x890B (Hasta 0x8930)
} PORT_COMMON_INFO, * PPORT_COMMON_INFO;

// ================================================================
// WIFI_ADAPTER (placeholder ~8.5MB)
// ================================================================

typedef struct _WIFI_ADAPTER {
  NDIS_HANDLE MiniportAdapterHandle;
  UCHAR Pad1[0x18];
  PDEVICE_OBJECT PhysicalDeviceObject;
  PDEVICE_OBJECT FunctionalDeviceObject;
  PDEVICE_OBJECT NextDeviceObject;
  UCHAR DeviceStackDepth;
  UCHAR Pad2[0x07];
  PVOID WdfDeviceContext;
  UCHAR Pad3[0x6C8];
  PVOID SubStruct13;
  UCHAR Pad4[0x778];
  USHORT DeviceId;
  UCHAR Pad5[0x06];
  PVOID WdiParams;
  UCHAR Pad6[0x18B8];
  ADAPTER_STATE_MACHINE StateMachine;
  UCHAR Unknown[8000000];
} WIFI_ADAPTER, *PWIFI_ADAPTER;

// ================================================================
// Function pointer types
// ================================================================

typedef NTSTATUS (*PFN_WDF_DRIVER_CREATE)(PVOID, PDRIVER_OBJECT,
                                          PCUNICODE_STRING, PVOID, PVOID,
                                          PVOID);
typedef NTSTATUS (*PFN_WDF_DEVICE_CREATE)(PVOID, PVOID, PVOID, PDEVICE_OBJECT,
                                          PDEVICE_OBJECT, PDEVICE_OBJECT,
                                          PVOID);
typedef NTSTATUS (*PFN_WDF_VERSION_BIND_CLASS)(PWDF_BIND_INFO, PVOID, PVOID);
typedef VOID (*PFN_THREAD_START_ROUTINE)(PVOID);

// ================================================================
// PFN_LOG_DISPATCH — dispatcher central de logging
// ================================================================

typedef NTSTATUS (*PFN_LOG_DISPATCH)(PVOID ContextPtr, ULONG EventType,
                                     PVOID LogData, ULONG Tag, PVOID Desc0,
                                     ULONG Size0, PVOID Desc1, ULONG Size1,
                                     PVOID Desc2, ULONG Size2,
                                     PVOID Terminator);

#endif // WDF_TYPES_H
