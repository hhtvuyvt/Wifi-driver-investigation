// ================================================================
// wdf_types.h — Tipos custom del driver (Versión Refinada v2.0)
// Actualizado con correcciones de offsets desde ensamblador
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

#define REGISTRY_PATH_BUF_SIZE          0x208
#define WDF_CLASS_ENTRY_SIZE            0x50
#define WIFI_ADAPTER_SIZE               0x81B690    // 8,502,928 bytes
#define WIFI_ADAPTER_SUB_648_SIZE       0x2768      // 10,088 bytes
#define PORT_COMMON_INFO_SIZE           0x8930      // 35,120 bytes

// ================================================================
// Forward Declarations
// ================================================================

typedef struct _WIFI_ADAPTER WIFI_ADAPTER, * PWIFI_ADAPTER;
typedef struct _PORT_COMMON_INFO PORT_COMMON_INFO, * PPORT_COMMON_INFO;
typedef struct _WIFI_ADAPTER_SUB_648 WIFI_ADAPTER_SUB_648, * PWIFI_ADAPTER_SUB_648;

// ================================================================
// WDF_VERSION / WDF_BIND_INFO / DRV_WDF_CONFIG
// ================================================================

typedef struct _WDF_VERSION {
    ULONG Major;
    ULONG Minor;
    ULONG Build;
} WDF_VERSION;

typedef struct _WDF_BIND_INFO {
    ULONG Size;
    const char* ComponentName;
    WDF_VERSION Version;
    ULONG FuncCount;
    PVOID FuncTable;
    PVOID Out0;
} WDF_BIND_INFO, * PWDF_BIND_INFO;

typedef struct _DRV_WDF_CONFIG {
    ULONG Size;
    PVOID EvtDriverUnload;
    ULONG Flags;
} DRV_WDF_CONFIG;

// ================================================================
// WDF_CLASS_BIND_ENTRY (0x50 bytes)
// ================================================================

typedef NTSTATUS(*PFN_CUSTOM_CLASS_BIND)(PVOID, PWDF_BIND_INFO, PVOID, PVOID);
typedef NTSTATUS(*PFN_CUSTOM_CLASS_UNBIND)(PVOID, PWDF_BIND_INFO, PVOID, PVOID);

typedef struct _WDF_CLASS_BIND_ENTRY {
    ULONG Size;
    UCHAR Reserved1[0x34];
    PVOID CustomBindFn;
    PVOID CustomUnbindFn;
    UCHAR Reserved2[0x08];
} WDF_CLASS_BIND_ENTRY, * PWDF_CLASS_BIND_ENTRY;

// ================================================================
// DEVICE_LIST_HEAD (logging context)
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
} DEVICE_LIST_HEAD, * PDEVICE_LIST_HEAD;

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
} DEVICE_SUB_COMPONENT, * PDEVICE_SUB_COMPONENT;

// ================================================================
// NAMED_QUEUE (0x48 bytes)
// ================================================================

typedef struct _NAMED_QUEUE {
    LIST_ENTRY ListHead;
    KSPIN_LOCK Lock;
    PVOID Unknown1;
    ULONG State;
    CHAR Name[36];
} NAMED_QUEUE, * PNAMED_QUEUE;

// ================================================================
// ADAPTER_THREAD_CONTEXT / ADAPTER_THREAD_EVENT
// ================================================================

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
} ADAPTER_THREAD_CONTEXT, * PADAPTER_THREAD_CONTEXT;

typedef struct _ADAPTER_THREAD_EVENT {
    NDIS_EVENT ReadyEvent;
    NDIS_EVENT StopEvent;
    KSPIN_LOCK Lock;
    KIRQL SavedIrql;
    PVOID KThread;
} ADAPTER_THREAD_EVENT, * PADAPTER_THREAD_EVENT;

// ================================================================
// ADAPTER_STATE_MACHINE (CORREGIDO: en offset 0x81B558)
// ================================================================

typedef struct _ADAPTER_STATE_MACHINE {
    UCHAR Count;
    UCHAR Pad[3];
    ULONG States[32];
} ADAPTER_STATE_MACHINE, * PADAPTER_STATE_MACHINE;

// ================================================================
// WDI_ADAPTER_CONTEXT (OutContext de WdiAllocateAdapter)
// ================================================================

typedef struct _WDI_ADAPTER_CONTEXT {
    ULONG Header;          // +0x00: 0x1C029E
    PVOID Adapter;         // +0x08: puntero al adaptador
    ULONG CapabilitiesSize;// +0x10: 0x140
    ULONG Version;         // +0x18: 5
} WDI_ADAPTER_CONTEXT, * PWDI_ADAPTER_CONTEXT;

// ================================================================
// EVENT_DATA_DESC / ETW structures
// ================================================================

typedef struct _EVENT_DATA_DESC {
    ULONGLONG Ptr;
    ULONG Size;
    ULONG Type;
} EVENT_DATA_DESC;

#ifndef EventProviderSetTraits
#define EventProviderSetTraits ((EVENT_INFO_CLASS)1)
#endif

typedef struct _RTL_ETW_PROVIDER_TRAITS {
    GUID ProviderGuid;
    USHORT TraitsSize;
    UCHAR TraitsData[1];
} RTL_ETW_PROVIDER_TRAITS, * PRTL_ETW_PROVIDER_TRAITS;

typedef struct _RTL_ETW_REGISTRATION_STATE {
    ULONGLONG InitState;
    PVOID TraitsDataPtr;
    ULONGLONG Unknown2;
    ULONGLONG Unknown3;
    REGHANDLE RegHandle;
    PWSTR ProviderName;
    PWSTR GroupName;
} RTL_ETW_REGISTRATION_STATE, * PRTL_ETW_REGISTRATION_STATE;

typedef ULONG(NTAPI* PFN_ETW_ENABLE_CALLBACK)(
    _In_ LPCGUID SourceId, _In_ ULONG IsEnabled, _In_ UCHAR Level,
    _In_ ULONGLONG MatchAnyKeyword, _In_ ULONGLONG MatchAllKeyword,
    _In_ PEVENT_FILTER_DESCRIPTOR FilterData, _Inout_ PVOID CallbackContext);

ULONG NTAPI InitCallbackState(_Inout_ PRTL_ETW_REGISTRATION_STATE Context,
    _In_ PWSTR ProviderName, _In_ PWSTR GroupName);

// ================================================================
// NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS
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
} NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS,
* PNDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS;

// ================================================================
// Sub-estructuras de PORT_COMMON_INFO
// ================================================================

typedef struct _BATCH_INDICATION_CONTEXT {
    UCHAR Reserved[0x28];
} BATCH_INDICATION_CONTEXT, * PBATCH_INDICATION_CONTEXT;

typedef struct _CHNL_COMM_CONTEXT {
    UCHAR Reserved[0x18];
} CHNL_COMM_CONTEXT, * PCHNL_COMM_CONTEXT;

typedef struct _DOT11D_CONTEXT {
    UCHAR Reserved[0x1140];
} DOT11D_CONTEXT, * PDOT11D_CONTEXT;

// ================================================================
// PORT_COMMON_INFO (35,120 bytes / 0x8930)
// ACTUALIZADO con nuevos campos descubiertos
// ================================================================

typedef struct _PORT_COMMON_INFO {
    // ── Campos iniciales conocidos ──
    PWIFI_ADAPTER ParentAdapter;            // +0x0000
    UCHAR Pad1[0xDF0];                      // +0x0008 → +0x0DF7

    PVOID WdiCharacteristics;               // +0x0DF8
    UCHAR Pad2[0x270];                      // +0x0E00 → +0x106F

    PVOID PropertyThreadContext_Early;      // +0x1070 (NUEVO)
    UCHAR Pad3[0x108];                      // +0x1078 → +0x117F

    ULONG Flags_0x1180;                     // +0x1180 (NUEVO)
    UCHAR Pad4[0xE0];                       // +0x1184 → +0x1263

    ULONGLONG Field_0x1260;                 // +0x1260
    ULONG WdiVersion;                       // +0x1268
    UCHAR Pad5[0x7190];                     // +0x126C → +0x83FB

    UCHAR Pad6[0x4C8];                      // +0x83FC → +0x88C3

    PDOT11D_CONTEXT Dot11dContext;          // +0x88C8
    UCHAR Pad7[0x18];                       // +0x88D0 → +0x88E7

    PVOID QueueHead1;                       // +0x88E8
    PVOID QueueHead2;                       // +0x88F0
    UCHAR Pad8[0x14];                       // +0x88F8 → +0x890B

    UCHAR Remaining[0x25];                  // +0x890C → +0x8930
} PORT_COMMON_INFO, * PPORT_COMMON_INFO;

// ================================================================
// WIFI_ADAPTER_SUB_648 (10,088 bytes / 0x2768)
// ACTUALIZADO con nuevos campos descubiertos
// ================================================================

typedef struct _WIFI_ADAPTER_SUB_648 {
    UCHAR Pad1[0x40];
    PVOID OperationContext;                 // +0x40
    UCHAR Pad2[0x08];
    ULONG NdisVersion;                      // +0x48
    UCHAR Pad3[0x14];
    ULONG Status_0x60;                      // +0x60 (NUEVO: 1=abierto, 0=cerrado)
    UCHAR Pad4[0x2B4];
    ULONG DmaScatterGatherListSize;         // +0x318
    UCHAR Pad5[0x14];
    NDIS_EVENT DmaEvent;                    // +0x330
    UCHAR Pad6[0x10A8];
    ULONG MagicValue_0x13DC;                // +0x13DC
    UCHAR Pad7[0xE2C];
    UCHAR Flag_0x2369;                      // +0x2369
    UCHAR Field_0x236A;                     // +0x236A
    UCHAR Pad8[0x0B0];
    UCHAR Flag_0x241E;                      // +0x241E
    UCHAR Pad9[0x2D1];
    UCHAR Flag_0x26F3;                      // +0x26F3
    UCHAR Pad10[0x1DC9];                    // Ajustado
    PVOID TaskThreadContext;                // +0x28BC (MOVIDO desde PortCommonInfo)
    UCHAR Pad11[0x738];                     // Ajustado
    ULONG Flags_0xFD8;                      // +0x2FD8 (MOVIDO desde PortCommonInfo)
    UCHAR Pad12[0x2138];                    // Ajustado
    PVOID PowerCallbackHandle1;             // +0x2210 (NUEVO)
    PVOID PowerCallbackHandle2;             // +0x2218 (NUEVO)
    UCHAR Remaining[0x550];                 // Hasta 0x2768
} WIFI_ADAPTER_SUB_648, * PWIFI_ADAPTER_SUB_648;

// ================================================================
// RX_DESCRIPTOR (~750 bytes)
// ================================================================

typedef struct _RX_DESCRIPTOR {
    LIST_ENTRY List;                        // +0x00
    UCHAR Pad1[0x44];
    UCHAR Field_0x54;                       // +0x54
    UCHAR Pad2[0x09];
    UCHAR Field_0x5E;                       // +0x5E
    UCHAR Field_0x5F;                       // +0x5F
    UCHAR Pad3[0x0D];
    PVOID DataPtr;                          // +0x6C
    ULONGLONG RemainingBytes;               // +0x6F
    ULONG CurrentSize;                      // +0x72
    ULONG Field_0x75;                       // +0x75
    UCHAR Pad4[0x22C];
    UCHAR Field_0x2A4;                      // +0x2A4
    UCHAR Pad5[0x3D];
    USHORT Flags;                           // +0x2E4 (bit 11 = en uso)
    UCHAR Remaining[0x300 - 0x2E6];
} RX_DESCRIPTOR, * PRX_DESCRIPTOR;

// ================================================================
// WIFI_ADAPTER (8,502,928 bytes / 0x81B690)
// CORREGIDO: Orden de offsets validado (LargeBuffer antes que StateMachine)
// ================================================================

typedef struct _WIFI_ADAPTER {
    // ── Región 1: Campos iniciales (0x0000 - 0x0E78) ──
    NDIS_HANDLE MiniportAdapterHandle;      // +0x0000
    UCHAR Pad1[0x18];                       // +0x0008
    PDEVICE_OBJECT PhysicalDeviceObject;    // +0x0020
    PDEVICE_OBJECT FunctionalDeviceObject;  // +0x0028
    PDEVICE_OBJECT NextDeviceObject;        // +0x0030
    UCHAR DeviceStackDepth;                 // +0x0038
    UCHAR Pad2[0x07];                       // +0x0039
    PVOID WdfDeviceContext;                 // +0x0040
    UCHAR Pad3[0x18A];                      // +0x0048
    USHORT PciDeviceId;                     // +0x01D2 (Originalmente DeviceId)
    UCHAR Pad4[0x474];                      // +0x01D4
    PWIFI_ADAPTER_SUB_648 SubContext_0x648; // +0x0648
    UCHAR Pad5[0x88];                       // +0x0650
    PPORT_COMMON_INFO PortCommonInfo;       // +0x06D8
    UCHAR Pad6[0x1C8];                      // +0x06E0
    PVOID BufferCache_0x8A8;                // +0x08A8
    UCHAR Pad7[0x278];                      // +0x08B0
    PVOID VirtualCall_0xB28;                // +0x0B28
    UCHAR Pad8[0x18];                       // +0x0B30
    PVOID VTable_0xB48;                     // +0x0B48
    UCHAR Pad9[0x1F0];                      // +0x0B50
    PVOID RxVTable_0xD40;                   // +0x0D40
    UCHAR Pad10[0x128];                     // +0x0D48
    PVOID CommandContext_0xE70;             // +0x0E70

    // ── Región 2: Chip Type y Flags (0x0E78 - 0x0EEC) ──
    UCHAR Pad_E78[0x18];                    // +0x0E78 → +0x0E8F
    USHORT HardwareChipType;                // +0x0E90 (¡Aquí está el famoso 0x39!)
    UCHAR Pad_E92[0x58];                    // +0x0E92 → +0x0EE9
    UCHAR IsActive_EEA;                     // +0x0EEA
    UCHAR Flag_EEB;                         // +0x0EEB (Usado como flag en WaitFirmwareResponse)

    // ── Región 3: Padding masivo hasta State Machine (0x0EEC - 0x81B557) ──
    // Cálculo: 0x81B558 - 0x0EEC = 0x81A66C
    UCHAR Pad_Massive[0x81A66C];            // +0x0EEC → +0x81B557

    // ── Región 4: State Machine (0x81B558 - 0x81B5DC) ──
    // Tamaño de ADAPTER_STATE_MACHINE = 0x84 (1 + 3 + 32*4)
    ADAPTER_STATE_MACHINE StateMachine;     // +0x81B558 (termina en 0x81B5DC)

    // ── Región 5: Relleno final hasta 0x81B690 ──
    // Cálculo: 0x81B690 - 0x81B5DC = 0x4B4
    UCHAR Remaining[0x4B4];                 // +0x81B5DC → +0x81B690

} WIFI_ADAPTER, * PWIFI_ADAPTER;

// ================================================================
// Macros helper para campos de alto offset en WIFI_ADAPTER
// ================================================================

#define ADAPTER_FLAGS_818454(a) \
    (*(volatile ULONG *)((PUCHAR)(a) + 0x818454))

#define ADAPTER_STATE_5B5A41(a) \
    (*(volatile UCHAR *)((PUCHAR)(a) + 0x5B5A41))

#define ADAPTER_TIMESTAMP_817848(a) \
    (*(volatile ULONGLONG *)((PUCHAR)(a) + 0x817848))

#define ADAPTER_FLAG_C0F1(a) \
    (*(volatile UCHAR *)((PUCHAR)(a) + 0xC0F1))

#define ADAPTER_GET_STATE_COUNTER(a)      ((a)->StateMachine.Count)
#define ADAPTER_SET_STATE(a, state)       \
    do { \
        if ((a)->StateMachine.Count < 32) { \
            (a)->StateMachine.States[(a)->StateMachine.Count++] = (state); \
        } \
    } while (0)

// ================================================================
// Function pointer types
// ================================================================

typedef NTSTATUS(*PFN_WDF_DRIVER_CREATE)(PVOID, PDRIVER_OBJECT,
    PCUNICODE_STRING, PVOID, PVOID, PVOID);
typedef NTSTATUS(*PFN_WDF_DEVICE_CREATE)(PVOID, PVOID, PVOID, PDEVICE_OBJECT,
    PDEVICE_OBJECT, PDEVICE_OBJECT, PVOID);
typedef NTSTATUS(*PFN_WDF_VERSION_BIND_CLASS)(PWDF_BIND_INFO, PVOID, PVOID);
typedef VOID(*PFN_THREAD_START_ROUTINE)(PVOID);

typedef NTSTATUS(*PFN_LOG_DISPATCH)(PVOID ContextPtr, ULONG EventType,
    PVOID LogData, ULONG Tag, PVOID Desc0,
    ULONG Size0, PVOID Desc1, ULONG Size1,
    PVOID Desc2, ULONG Size2, PVOID Terminator);

// ================================================================
// PHASE 2 INITIALIZATION TYPES
// ================================================================

typedef NTSTATUS(*PHASE2_INIT_FN)(VOID);

typedef struct _PHASE2_ENTRY {
    ULONG Size;
    PHASE2_INIT_FN InitFn;
    NTSTATUS InitResult;
} PHASE2_ENTRY, * PPHASE2_ENTRY;

#define PHASE2_ENTRY_SIZE sizeof(PHASE2_ENTRY)

// ================================================================
// RTL_TRACE_PROVIDER (Estructura de telemetría WPP/ETW de Realtek)
// Validada byte a byte contra el ensamblador en 0x140040a5c
// Reemplaza a la antigua DEVICE_LIST_HEAD
// ================================================================

typedef struct _RTL_TRACE_PROVIDER {
    GUID  ProviderGuid;     // +0x00 (16 bytes)
    PVOID Reserved1;        // +0x10 (8 bytes)
    PVOID ContextPtr;       // +0x18 (8 bytes) -> Primer parámetro de LogSimple/LogRich
    PVOID Reserved2;        // +0x20 (8 bytes)
    UCHAR Enabled;          // +0x28 (1 byte)
    UCHAR Level;            // +0x29 (1 byte)  -> Nivel ETW (2=Error, 4=Info, 5=Verbose)
    UCHAR Pad[2];           // +0x2A (2 bytes)
    ULONG KeywordMask;      // +0x2C (4 bytes) -> Máscara de bits (ej. bit 1 = 0x2)
} RTL_TRACE_PROVIDER, * PRTL_TRACE_PROVIDER;

// Garantía de compilación: si esto falla, la estructura está mal alineada
C_ASSERT(FIELD_OFFSET(RTL_TRACE_PROVIDER, ContextPtr) == 0x18);
C_ASSERT(FIELD_OFFSET(RTL_TRACE_PROVIDER, Level) == 0x29);
C_ASSERT(FIELD_OFFSET(RTL_TRACE_PROVIDER, KeywordMask) == 0x2C);


// ================================================================
// WDF_OBJECT_CONTEXT_TYPE_INFO (Estructura estándar de KMDF)
// Tamaño: 0x28 (40 bytes). Usada por FxStubInitTypes.
// ================================================================

typedef PVOID (*PFN_WDF_GET_UNIQUE_CONTEXT_TYPE)(VOID);

typedef struct _WDF_OBJECT_CONTEXT_TYPE_INFO {
    ULONG Size;                              // +0x00 (debe ser 0x28)
    PCSTR ContextName;                       // +0x08 (puntero a string)
    SIZE_T ContextSize;                      // +0x10 (tamaño del contexto)
    PVOID UniqueType;                        // +0x18 (resuelto dinámicamente)
    PFN_WDF_GET_UNIQUE_CONTEXT_TYPE EvtDriverGetUniqueContextType; // +0x20 (función callback)
} WDF_OBJECT_CONTEXT_TYPE_INFO, * PWDF_OBJECT_CONTEXT_TYPE_INFO;

#define WDF_OBJECT_CONTEXT_TYPE_INFO_SIZE 0x28


// ================================================================
// Macros helper para campos de alto offset en WIFI_ADAPTER
// (Evitan cálculos de padding frágiles en la estructura gigante)
// ================================================================

#define ADAPTER_FLAGS_818454(a) \
    (*(volatile ULONG *)((PUCHAR)(a) + 0x818454))

#define ADAPTER_STATE_5B5A41(a) \
    (*(volatile UCHAR *)((PUCHAR)(a) + 0x5B5A41))

#define ADAPTER_TIMESTAMP_817848(a) \
    (*(volatile ULONGLONG *)((PUCHAR)(a) + 0x817848))

#define ADAPTER_FLAG_C0F1(a) \
    (*(volatile UCHAR *)((PUCHAR)(a) + 0xC0F1))

// Callback almacenado en adapter + 0xB48
typedef NTSTATUS(*PFN_ADAPTER_B48_CALL)(
    _In_ PVOID Adapter,
    _In_ UCHAR State
    );


// ================================================================
// Function pointer types (WDF / Logging)
// ================================================================

typedef NTSTATUS(*PFN_WDF_DRIVER_CREATE)(PVOID, PDRIVER_OBJECT, PCUNICODE_STRING, PVOID, PVOID, PVOID);
typedef NTSTATUS(*PFN_WDF_DEVICE_CREATE)(PVOID, PVOID, PVOID, PDEVICE_OBJECT, PDEVICE_OBJECT, PDEVICE_OBJECT, PVOID);
typedef NTSTATUS(*PFN_WDF_VERSION_BIND_CLASS)(PWDF_BIND_INFO, PVOID, PVOID);
typedef VOID(*PFN_THREAD_START_ROUTINE)(PVOID);

typedef NTSTATUS(*PFN_LOG_DISPATCH)(PVOID ContextPtr, ULONG EventType, PVOID LogData, ULONG Tag,
    PVOID Desc0, ULONG Size0, PVOID Desc1, ULONG Size1,
    PVOID Desc2, ULONG Size2, PVOID Terminator);

#endif // WDF_TYPES_H