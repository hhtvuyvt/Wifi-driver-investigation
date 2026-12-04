// ================================================================
// wdf_types.h — Tipos custom del driver (Versión Final Corregida)
// ================================================================

#ifndef WDF_TYPES_H
#define WDF_TYPES_H

#pragma warning(push)
#pragma warning(disable : 4201)
#include <ntddk.h>
#include <ndis.h>
#include <ntstrsafe.h>
#pragma warning(pop)

// ================================================================
// 1. Constantes Globales
// ================================================================
#define REGISTRY_PATH_BUF_SIZE          0x208
#define WDF_CLASS_ENTRY_SIZE            0x50
#define WIFI_ADAPTER_SIZE               0x81B690    // 8,502,928 bytes
#define WIFI_ADAPTER_SUB_648_SIZE       0x2768      // 10,088 bytes
#define PORT_COMMON_INFO_SIZE           0x8930      // 35,120 bytes

// ================================================================
// 2. Forward Declarations
// ================================================================
typedef struct _WIFI_ADAPTER WIFI_ADAPTER, * PWIFI_ADAPTER;
typedef struct _PORT_COMMON_INFO PORT_COMMON_INFO, * PPORT_COMMON_INFO;
typedef struct _WIFI_ADAPTER_SUB_648 WIFI_ADAPTER_SUB_648, * PWIFI_ADAPTER_SUB_648;

// ================================================================
// 3. Estructuras WDF Básicas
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

typedef struct _WDF_CLASS_BIND_ENTRY {
    ULONG Size;
    UCHAR Reserved1[0x34];
    PVOID CustomBindFn;
    PVOID CustomUnbindFn;
    UCHAR Reserved2[0x08];
} WDF_CLASS_BIND_ENTRY, * PWDF_CLASS_BIND_ENTRY;

typedef NTSTATUS(*PFN_CUSTOM_CLASS_BIND)(PVOID, PWDF_BIND_INFO, PVOID, PVOID);
typedef NTSTATUS(*PFN_CUSTOM_CLASS_UNBIND)(PVOID, PWDF_BIND_INFO, PVOID, PVOID);

// ================================================================
// 4. Estructuras de Telemetría y Logging
// ================================================================
typedef struct _RTL_TRACE_PROVIDER {
    GUID  ProviderGuid;     // +0x00 (16 bytes)
    PVOID Reserved1;        // +0x10 (8 bytes)
    PVOID ContextPtr;       // +0x18 (8 bytes)
    PVOID Reserved2;        // +0x20 (8 bytes)
    UCHAR Enabled;          // +0x28 (1 byte)
    UCHAR Level;            // +0x29 (1 byte)
    UCHAR Pad[2];           // +0x2A (2 bytes)
    ULONG KeywordMask;      // +0x2C (4 bytes)
} RTL_TRACE_PROVIDER, * PRTL_TRACE_PROVIDER;

C_ASSERT(FIELD_OFFSET(RTL_TRACE_PROVIDER, ContextPtr) == 0x18);
C_ASSERT(FIELD_OFFSET(RTL_TRACE_PROVIDER, Level) == 0x29);
C_ASSERT(FIELD_OFFSET(RTL_TRACE_PROVIDER, KeywordMask) == 0x2C);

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

// ================================================================
// 5. Estructuras de Colas, Hilos y Estado
// ================================================================
typedef struct _NAMED_QUEUE {
    LIST_ENTRY ListHead;
    KSPIN_LOCK Lock;
    PVOID Unknown1;
    ULONG State;
    CHAR Name[36];
} NAMED_QUEUE, * PNAMED_QUEUE;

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

typedef struct _ADAPTER_STATE_MACHINE {
    UCHAR Count;
    UCHAR Pad[3];
    ULONG States[32];
} ADAPTER_STATE_MACHINE, * PADAPTER_STATE_MACHINE;

typedef struct _WDI_ADAPTER_CONTEXT {
    ULONG Header;           // +0x00: 0x1C029E
    PVOID Adapter;          // +0x08
    ULONG CapabilitiesSize; // +0x10: 0x140
    ULONG Version;          // +0x18: 5
} WDI_ADAPTER_CONTEXT, * PWDI_ADAPTER_CONTEXT;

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
} NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS, * PNDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS;

// ================================================================
// 6. Sub-estructuras y Componentes
// ================================================================
typedef struct _BATCH_INDICATION_CONTEXT { UCHAR Reserved[0x28]; } BATCH_INDICATION_CONTEXT, * PBATCH_INDICATION_CONTEXT;
typedef struct _CHNL_COMM_CONTEXT { UCHAR Reserved[0x18]; } CHNL_COMM_CONTEXT, * PCHNL_COMM_CONTEXT;
typedef struct _DOT11D_CONTEXT { UCHAR Reserved[0x1140]; } DOT11D_CONTEXT, * PDOT11D_CONTEXT;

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

typedef struct _RX_DESCRIPTOR {
    LIST_ENTRY List;
    UCHAR Pad1[0x44];
    UCHAR Field_0x54;
    UCHAR Pad2[0x09];
    UCHAR Field_0x5E;
    UCHAR Field_0x5F;
    UCHAR Pad3[0x0D];
    PVOID DataPtr;
    ULONGLONG RemainingBytes;
    ULONG CurrentSize;
    ULONG Field_0x75;
    UCHAR Pad4[0x22C];
    UCHAR Field_0x2A4;
    UCHAR Pad5[0x3D];
    USHORT Flags;
    UCHAR Remaining[0x300 - 0x2E6];
} RX_DESCRIPTOR, * PRX_DESCRIPTOR;

// ================================================================
// PORT_COMMON_INFO (Tamaño exacto: 0x8930 / 35,120 bytes)
// ================================================================
typedef struct _PORT_COMMON_INFO {
    PWIFI_ADAPTER ParentAdapter;            // +0x0000 (8 bytes)
    UCHAR   Pad1[0x0DF0];                   // +0x0008 .. +0x0DF7 (0x0DF8 - 0x0008 = 0x0DF0)

    PVOID   WdiCharacteristics;             // +0x0DF8 (8 bytes)
    UCHAR   Pad2[0x0008];                   // +0x0E00 .. +0x0E07 (0x0E08 - 0x0E00 = 0x08)

    PVOID   TaskThreadContext;              // +0x0E08 (8 bytes)
    UCHAR   Pad3[0x01C8];                   // +0x0E10 .. +0x0FD7 (0x0FD8 - 0x0E10 = 0x01C8)

    ULONG   Flags_0xFD8;                    // +0x0FD8 (4 bytes)
    UCHAR   Pad4[0x0284];                   // +0x0FDC .. +0x125F (0x1260 - 0x0FDC = 0x0284)

    ULONGLONG Field_0x1260;                 // +0x1260 (8 bytes)
    ULONG   WdiVersion;                     // +0x1268 (4 bytes) ← CAMPO AGREGADO
    UCHAR   Pad5[0x765C];                   // +0x126C .. +0x88C7 (0x88C8 - 0x126C = 0x765C)

    PDOT11D_CONTEXT Dot11dContext;          // +0x88C8 (8 bytes)
    UCHAR   Pad6[0x18];                     // +0x88D0 .. +0x88E7 (0x88E8 - 0x88D0 = 0x18)

    PVOID   QueueHead1;                     // +0x88E8 (8 bytes)
    PVOID   QueueHead2;                     // +0x88F0 (8 bytes)
    UCHAR   Pad7[0x14];                     // +0x88F8 .. +0x890B (0x890C - 0x88F8 = 0x14)
    UCHAR   Pad8[0x24];                     // +0x890C .. +0x892F (0x8930 - 0x890C = 0x24)
} PORT_COMMON_INFO, * PPORT_COMMON_INFO;

C_ASSERT(sizeof(PORT_COMMON_INFO) == 0x8930);
C_ASSERT(FIELD_OFFSET(PORT_COMMON_INFO, TaskThreadContext) == 0x0E08);
C_ASSERT(FIELD_OFFSET(PORT_COMMON_INFO, Flags_0xFD8) == 0x0FD8);

// ================================================================
// 8. WIFI_ADAPTER_SUB_648 (Tamaño exacto: 0x2768)
// ================================================================
typedef struct _WIFI_ADAPTER_SUB_648 {
    UCHAR Pad1[0x40];                       // +0x0000 .. +0x003F
    PVOID OperationContext;                 // +0x0040
    UCHAR Pad2[0x04];                       // +0x0044 .. +0x0047
    ULONG NdisVersion;                      // +0x0048
    UCHAR Pad3[0x14];                       // +0x004C .. +0x005F
    ULONG Status_0x60;                      // +0x0060
    UCHAR Pad4[0x2B4];                      // +0x0064 .. +0x0317
    ULONG DmaScatterGatherListSize;         // +0x0318
    UCHAR Pad5[0x14];                       // +0x031C .. +0x032F
    NDIS_EVENT DmaEvent;                    // +0x0330
    UCHAR Pad6[0x1094];                     // +0x0348 .. +0x13DB
    ULONG MagicValue_0x13DC;                // +0x13DC
    UCHAR Pad7[0x500];                      // +0x13E0 .. +0x18DF
    ULONG PciBar0;                          // +0x18E0
    ULONG PciBar1;                          // +0x18E4
    UCHAR PciInterruptLine;                 // +0x18E8
    UCHAR Pad8;                             // +0x18E9
    USHORT PciCommand;                      // +0x18EA
    UCHAR Pad9[0x924];                      // +0x18EC .. +0x220F
    PVOID PowerCallbackHandle1;             // +0x2210
    PVOID PowerCallbackHandle2;             // +0x2218
    UCHAR Pad10[0x149];                     // +0x2220 .. +0x2368
    UCHAR Flag_0x2369;                      // +0x2369
    UCHAR Field_0x236A;                     // +0x236A
    UCHAR Pad11[0xB3];                      // +0x236B .. +0x241D
    UCHAR Flag_0x241E;                      // +0x241E
    UCHAR Pad12[0x2D4];                     // +0x241F .. +0x26F2
    UCHAR Flag_0x26F3;                      // +0x26F3
    UCHAR Remaining[0x74];                  // +0x26F4 .. +0x2767
} WIFI_ADAPTER_SUB_648, * PWIFI_ADAPTER_SUB_648;

// ================================================================
// 9. WIFI_ADAPTER (Tamaño exacto: 0x81B690)
// ================================================================
typedef struct _WIFI_ADAPTER {
    NDIS_HANDLE MiniportAdapterHandle;      // +0x0000
    UCHAR Pad1[0x18];                       // +0x0008 .. +0x001F
    PDEVICE_OBJECT PhysicalDeviceObject;    // +0x0020
    PDEVICE_OBJECT FunctionalDeviceObject;  // +0x0028
    PDEVICE_OBJECT NextDeviceObject;        // +0x0030
    UCHAR DeviceStackDepth;                 // +0x0038
    UCHAR Pad2[0x07];                       // +0x0039 .. +0x003F
    PVOID WdfDeviceContext;                 // +0x0040
    UCHAR Pad3[0x08];                       // +0x0048 .. +0x004F
    USHORT PciVendorID;                     // +0x0050
    USHORT PciDeviceId;                     // +0x0052
    UCHAR PciRevisionID;                    // +0x0054
    UCHAR Pad_55;                           // +0x0055
    USHORT PciSubVendorID;                  // +0x0056
    USHORT PciSubSystemID;                  // +0x0058
    UCHAR Pad_5A;                           // +0x005A
    UCHAR PcieClockPowerMgmtEnabled;        // +0x005B
    UCHAR PcieCapabilityOffset;             // +0x005C
    UCHAR Pad_5D;                           // +0x005D
    UCHAR PcieLinkControl;                  // +0x005E
    UCHAR Pad_5F[0x19];                     // +0x005F .. +0x0077
    PVOID IoPortMappedAddress;              // +0x0078
    ULONG IoPortPhysicalBase;               // +0x0080
    ULONG IoPortLength;                     // +0x0084
    ULONG64 MmioPhysicalAddress;            // +0x0088
    ULONG MmioLength;                       // +0x0090
    ULONG Pad_94;                           // +0x0094
    PVOID MmioBaseAddress;                  // +0x0098
    ULONG InterruptLevel;                   // +0x00A0
    UCHAR Pad4[0x5A4];                      // +0x00A4 .. +0x0647
    PWIFI_ADAPTER_SUB_648 SubContext_0x648; // +0x0648
    UCHAR Pad5[0x40];                       // +0x0650 .. +0x068F
    PPORT_COMMON_INFO PortCommonInfo;       // +0x0690
    UCHAR Pad6[0x210];                      // +0x0698 .. +0x08A7
    PVOID BufferCache_0x8A8;                // +0x08A8
    UCHAR Pad7[0x278];                      // +0x08B0 .. +0x0B27
    PVOID VirtualCall_0xB28;                // +0x0B28
    UCHAR Pad8[0x18];                       // +0x0B30 .. +0x0B47
    PVOID VTable_0xB48;                     // +0x0B48
    UCHAR Pad9[0x1F0];                      // +0x0B50 .. +0x0D3F
    PVOID RxVTable_0xD40;                   // +0x0D40
    UCHAR Pad10[0x128];                     // +0x0D48 .. +0x0E6F
    PVOID CommandContext_0xE70;             // +0x0E70
    UCHAR Pad_E78[0x18];                    // +0x0E78 .. +0x0E8F
    USHORT HardwareChipType;                // +0x0E90
    UCHAR Pad_E92[0x58];                    // +0x0E92 .. +0x0EE9
    UCHAR IsActive_EEA;                     // +0x0EEA
    UCHAR Flag_EEB;                         // +0x0EEB
    UCHAR Pad_Massive[0x81A66C];            // +0x0EEC .. +0x81B557
    ADAPTER_STATE_MACHINE StateMachine;     // +0x81B558 .. +0x81B5DB
    UCHAR Remaining[0xB4];                  // +0x81B5DC .. +0x81B68F
} WIFI_ADAPTER, * PWIFI_ADAPTER;

// ================================================================
// 10. Macros Helper y Tipos de Función
// ================================================================
#define ADAPTER_FLAGS_818454(a)       (*(volatile ULONG *)((PUCHAR)(a) + 0x818454))
#define ADAPTER_STATE_5B5A41(a)       (*(volatile UCHAR *)((PUCHAR)(a) + 0x5B5A41))
#define ADAPTER_TIMESTAMP_817848(a)   (*(volatile ULONGLONG *)((PUCHAR)(a) + 0x817848))
#define ADAPTER_FLAG_C0F1(a)          (*(volatile UCHAR *)((PUCHAR)(a) + 0xC0F1))

#define ADAPTER_GET_STATE_COUNTER(a)  ((a)->StateMachine.Count)
#define ADAPTER_SET_STATE(a, state)   \
    do { \
        if ((a)->StateMachine.Count < 32) { \
            (a)->StateMachine.States[(a)->StateMachine.Count++] = (state); \
        } \
    } while (0)

typedef NTSTATUS(*PFN_ADAPTER_B48_CALL)(_In_ PVOID Adapter, _In_ UCHAR State);
typedef NTSTATUS(*PFN_WDF_DRIVER_CREATE)(PVOID, PDRIVER_OBJECT, PCUNICODE_STRING, PVOID, PVOID, PVOID);
typedef NTSTATUS(*PFN_WDF_DEVICE_CREATE)(PVOID, PVOID, PVOID, PDEVICE_OBJECT, PDEVICE_OBJECT, PDEVICE_OBJECT, PVOID);
typedef NTSTATUS(*PFN_WDF_VERSION_BIND_CLASS)(PWDF_BIND_INFO, PVOID, PVOID);
typedef VOID(*PFN_THREAD_START_ROUTINE)(PVOID);
typedef NTSTATUS(*PFN_LOG_DISPATCH)(PVOID ContextPtr, ULONG EventType, PVOID LogData, ULONG Tag, PVOID Desc0, ULONG Size0, PVOID Desc1, ULONG Size1, PVOID Desc2, ULONG Size2, PVOID Terminator);

// ================================================================
// 11. Tipos de Fase 2 (WDF Context)
// ================================================================
typedef PVOID(*PFN_WDF_GET_UNIQUE_CONTEXT_TYPE)(VOID);

typedef struct _WDF_OBJECT_CONTEXT_TYPE_INFO {
    ULONG Size;                                           // +0x00 (debe ser 0x28)
    PCSTR ContextName;                                    // +0x08
    SIZE_T ContextSize;                                   // +0x10
    PVOID UniqueType;                                     // +0x18
    PFN_WDF_GET_UNIQUE_CONTEXT_TYPE EvtDriverGetUniqueContextType; // +0x20
} WDF_OBJECT_CONTEXT_TYPE_INFO, * PWDF_OBJECT_CONTEXT_TYPE_INFO;

#define WDF_OBJECT_CONTEXT_TYPE_INFO_SIZE 0x28

#endif // WDF_TYPES_H