// ================================================================
// rtw_types.h — Estructuras internas reconstruidas de Realtek (rtwlane.sys)
// ================================================================

#ifndef RTW_TYPES_H
#define RTW_TYPES_H

#include <ntddk.h>
#include <ndis.h>
#include <dot11wdi.h>
#include <wdf.h>
#include "threading.h"

// ================================================================
// Estructuras de Subcomponentes, ETW y Configuración Global (DriverEntry)
// ================================================================
typedef struct _DEVICE_SUB_COMPONENT {
    ULONGLONG State;          // +0x00
    LPCGUID   ComponentGuid;  // +0x08
    PVOID     Context;        // +0x10
    PVOID     Reserved1;      // +0x18
    ULONGLONG Flags;          // +0x20
    ULONGLONG IsActive;       // +0x28
    PVOID     Reserved2;      // +0x30
    PVOID     Reserved3;      // +0x38
} DEVICE_SUB_COMPONENT, * PDEVICE_SUB_COMPONENT;

C_ASSERT(sizeof(DEVICE_SUB_COMPONENT) == 0x40);

typedef struct _RTW_TRACE_PROVIDER_NODE {
    PVOID                            WmiCallback;    // +0x00 (modo legacy WMI)
    LPCGUID                          ProviderGuid;   // +0x08 (pasado a EtwRegister)
    struct _RTW_TRACE_PROVIDER_NODE* NextNode;       // +0x10
    UCHAR                            Reserved[0x20]; // +0x18 .. +0x38
    REGHANDLE                        RegHandle;      // +0x38
} RTW_TRACE_PROVIDER_NODE, * PRTW_TRACE_PROVIDER_NODE;

C_ASSERT(sizeof(RTW_TRACE_PROVIDER_NODE) == 0x40);

typedef struct _RTW_DEVICE_CONTEXT {
    UCHAR                Header[0x20];             // +0x00 .. +0x20
    PIRP                 CurrentIrp;               // +0x20
    UCHAR                Header2[0x18];            // +0x28 .. +0x40
    UCHAR                SubCompContexts[5][0x40]; // +0x40 .. +0x180
    DEVICE_SUB_COMPONENT SubComponents[6];         // +0x180 .. +0x300
    UCHAR                Reserved[0x100];
} RTW_DEVICE_CONTEXT, * PRTW_DEVICE_CONTEXT;

C_ASSERT(FIELD_OFFSET(RTW_DEVICE_CONTEXT, CurrentIrp) == 0x20);
C_ASSERT(FIELD_OFFSET(RTW_DEVICE_CONTEXT, SubCompContexts) == 0x40);

#pragma pack(push, 4)
typedef struct _RTW_GLOBAL_DRIVER_CONFIG {
    ULONG     InitState_00;         // +0x00 (4)
    ULONG     Reserved_04;          // +0x04 (4)
    ULONG     DefaultMode_08;       // +0x08 (4)
    USHORT    SubMode_0C;           // +0x0C (2)
    UCHAR     ByteFlag_0E;          // +0x0E (1)
    UCHAR     Padding_0F;           // +0x0F (1) -> suma 0x10
    ULONGLONG ZeroField_10;         // +0x10 (8)
    ULONGLONG ZeroField_18;         // +0x18 (8)
    ULONG     ZeroField_20;         // +0x20 (4) -> suma 0x24
    ULONGLONG EnableFlag_24;        // +0x24 (8)
    ULONGLONG ZeroField_2C;         // +0x2C (8) -> suma 0x34
    ULONG     EnableFlag_34;        // +0x34 (4)
    ULONG     EnableFlag_38;        // +0x38 (4)
    ULONG     EnableFlag_3C;        // +0x3C (4)
    ULONG     EnableFlag_40;        // +0x40 (4)
    ULONG     Padding_44;           // +0x44 (4) -> suma 0x48
    ULONGLONG ZeroField_48;         // +0x48 (8) -> suma 0x50
    UCHAR     Reserved_50[0x10];    // +0x50 (16) -> suma 0x60
    ULONG     EnableFlag_60;        // +0x60 (4) -> suma 0x64
} RTW_GLOBAL_DRIVER_CONFIG, * PRTW_GLOBAL_DRIVER_CONFIG;
#pragma pack(pop)

C_ASSERT(sizeof(RTW_GLOBAL_DRIVER_CONFIG) == 0x64);

typedef struct _RTW_GLOBAL_DRIVER_CONTEXT {
    PDRIVER_OBJECT DriverObject;
    WCHAR          RegistryPathBuffer[260];
    UCHAR          Reserved[0x40];
} RTW_GLOBAL_DRIVER_CONTEXT, * PRTW_GLOBAL_DRIVER_CONTEXT;

typedef struct _RTW_SUBMODULE_DEBUG_TABLE {
    PCSTR ModuleTags[8];    // +0x00 .. +0x40 ("[MANS]", "[RTOS]", etc.)
    UCHAR StateData[0x84];  // +0x40 .. +0xC4
} RTW_SUBMODULE_DEBUG_TABLE, * PRTW_SUBMODULE_DEBUG_TABLE;

C_ASSERT(sizeof(RTW_SUBMODULE_DEBUG_TABLE) == 0xC8);

typedef struct _RTW_GLOBAL_LOCK_CONTEXT {
    ULONGLONG  Field_00;    // +0x00
    ULONGLONG  Field_08;    // +0x08
    ULONGLONG  Field_10;    // +0x10
    KSPIN_LOCK Lock;        // +0x18
} RTW_GLOBAL_LOCK_CONTEXT, * PRTW_GLOBAL_LOCK_CONTEXT;

C_ASSERT(sizeof(RTW_GLOBAL_LOCK_CONTEXT) == 0x20);

typedef struct _RTW_GLOBAL_DEBUG_CONTEXT {
    ULONG      Flags;               // +0x00 (bit 0x01 = Initialized)
    ULONG      Padding_04;          // +0x04
    KSPIN_LOCK Lock;                // +0x08
    KIRQL      SavedIrql;           // +0x10
    UCHAR      Padding_11[7];       // +0x11 .. +0x18
    LONG       ActiveRefCount;      // +0x18
    ULONG      Padding_1C;          // +0x1C
    LIST_ENTRY ListHead1;           // +0x20 (nodos de 0x1028 bytes)
    ULONG      List1Count;          // +0x30
    ULONG      Padding_34;          // +0x34
    LIST_ENTRY ListHead2;           // +0x38 (nodos de 0xA8 bytes)
    ULONG      List2Count;          // +0x48
    ULONG      Padding_4C;          // +0x4C
    LIST_ENTRY ListHead3;           // +0x50 (nodos de 0x128 bytes)
    ULONG      List3Count;          // +0x60
    UCHAR      DebugBuffer[0x404];  // +0x64 .. +0x468
} RTW_GLOBAL_DEBUG_CONTEXT, * PRTW_GLOBAL_DEBUG_CONTEXT;

C_ASSERT(FIELD_OFFSET(RTW_GLOBAL_DEBUG_CONTEXT, Lock) == 0x08);
C_ASSERT(FIELD_OFFSET(RTW_GLOBAL_DEBUG_CONTEXT, SavedIrql) == 0x10);
C_ASSERT(FIELD_OFFSET(RTW_GLOBAL_DEBUG_CONTEXT, ActiveRefCount) == 0x18);
C_ASSERT(FIELD_OFFSET(RTW_GLOBAL_DEBUG_CONTEXT, ListHead1) == 0x20);
C_ASSERT(FIELD_OFFSET(RTW_GLOBAL_DEBUG_CONTEXT, List1Count) == 0x30);
C_ASSERT(FIELD_OFFSET(RTW_GLOBAL_DEBUG_CONTEXT, ListHead2) == 0x38);
C_ASSERT(FIELD_OFFSET(RTW_GLOBAL_DEBUG_CONTEXT, List2Count) == 0x48);
C_ASSERT(FIELD_OFFSET(RTW_GLOBAL_DEBUG_CONTEXT, ListHead3) == 0x50);
C_ASSERT(FIELD_OFFSET(RTW_GLOBAL_DEBUG_CONTEXT, List3Count) == 0x60);
C_ASSERT(sizeof(RTW_GLOBAL_DEBUG_CONTEXT) == 0x468);

// ================================================================
// 2. Telemetría / WPP / ETW Tracing
// ================================================================
typedef struct _RTL_ETW_PROVIDER_TRAITS {
    GUID   ProviderGuid;    // +0x00 (16 bytes)
    USHORT TraitsSize;      // +0x10 (2 bytes)
} RTL_ETW_PROVIDER_TRAITS, * PRTL_ETW_PROVIDER_TRAITS;

typedef struct _RTL_ETW_REGISTRATION_STATE {
    ULONG     State;
    PVOID     TraitsDataPtr; // Apunta a TraitsSize (+0x10 de RTL_ETW_PROVIDER_TRAITS)
    PWSTR     ProviderName;
    PWSTR     GroupName;
    REGHANDLE RegHandle;
} RTL_ETW_REGISTRATION_STATE, * PRTL_ETW_REGISTRATION_STATE;

typedef struct _RTL_TRACE_PROVIDER {
    PVOID     ContextPtr;   // +0x00: TRACEHANDLE de sesión WPP
    UCHAR     Reserved1[0x20];
    UCHAR     Enabled;      // +0x28
    UCHAR     Level;        // +0x29
    USHORT    Padding;      // +0x2A
    ULONG     KeywordMask;  // +0x2C
} RTL_TRACE_PROVIDER, * PRTL_TRACE_PROVIDER;

C_ASSERT(FIELD_OFFSET(RTL_TRACE_PROVIDER, Level) == 0x29);
C_ASSERT(FIELD_OFFSET(RTL_TRACE_PROVIDER, KeywordMask) == 0x2C);

ETWENABLECALLBACK EtwEnableCallback;

// ================================================================
// 3. Estructuras WDI / Puerto Común (PORT_COMMON_INFO — 0x8930 bytes)
// ================================================================
typedef struct _PORT_COMMON_INFO {
    PWIFI_ADAPTER  Adapter;                 // +0x0000: Back-pointer a WIFI_ADAPTER primario
    UCHAR          Reserved0[0xA28];        // +0x0008 .. +0x0A30
    UCHAR          InlineInitFlag_A30;      // +0x0A30 (puesto a 0 en InitInlineAdapterContext)
    UCHAR          Reserved0b[0x3C7];       // +0x0A31 .. +0x0DF8
    PVOID          NdisWdiInitParameters;   // +0x0DF8
    UCHAR          Reserved1[0x08];         // +0x0E00 .. +0x0E08
    RTW_THREAD_CTX TaskThread;              // +0x0E08 (0x60 bytes)
    RTW_THREAD_CTX PropertyThread;          // +0x0E68 (0x60 bytes)
    UCHAR          Reserved2[0x3A0];        // +0x0EC8 .. +0x1268
    ULONG          WdiVersion;              // +0x1268
    UCHAR          Reserved3[0x761C];       // +0x126C .. +0x8888
    PVOID          BatchIndicationContext;  // +0x8888 (0x28 bytes)
    PVOID          ChnlCommContext;         // +0x8890 (0x18 bytes)
    UCHAR          Reserved3b[0x30];        // +0x8898 .. +0x88C8
    PVOID          Dot11dContext;           // +0x88C8 (0x1140 bytes)
    UCHAR          Reserved4a[0x08];        // +0x88D0 .. +0x88D8
    PVOID          ExtPwrInfoContext;       // +0x88D8 (0x70 bytes)
    PVOID          TxIntrMitigateContext;   // +0x88E0 (0x20 bytes)
    LIST_ENTRY     PortList_88E8;           // +0x88E8 (0x10 bytes: Flink/Blink)
    UCHAR          ReservedEnd[0x38];       // +0x88F8 .. +0x8930
} PORT_COMMON_INFO, * PPORT_COMMON_INFO;

C_ASSERT(FIELD_OFFSET(PORT_COMMON_INFO, Adapter) == 0x0000);
C_ASSERT(FIELD_OFFSET(PORT_COMMON_INFO, InlineInitFlag_A30) == 0x0A30);
C_ASSERT(FIELD_OFFSET(PORT_COMMON_INFO, NdisWdiInitParameters) == 0x0DF8);
C_ASSERT(FIELD_OFFSET(PORT_COMMON_INFO, TaskThread) == 0x0E08);
C_ASSERT(FIELD_OFFSET(PORT_COMMON_INFO, PropertyThread) == 0x0E68);
C_ASSERT(FIELD_OFFSET(PORT_COMMON_INFO, WdiVersion) == 0x1268);
C_ASSERT(FIELD_OFFSET(PORT_COMMON_INFO, BatchIndicationContext) == 0x8888);
C_ASSERT(FIELD_OFFSET(PORT_COMMON_INFO, ChnlCommContext) == 0x8890);
C_ASSERT(FIELD_OFFSET(PORT_COMMON_INFO, Dot11dContext) == 0x88C8);
C_ASSERT(FIELD_OFFSET(PORT_COMMON_INFO, ExtPwrInfoContext) == 0x88D8);
C_ASSERT(FIELD_OFFSET(PORT_COMMON_INFO, TxIntrMitigateContext) == 0x88E0);
C_ASSERT(FIELD_OFFSET(PORT_COMMON_INFO, PortList_88E8) == 0x88E8);
C_ASSERT(sizeof(PORT_COMMON_INFO) == 0x8930);

// ================================================================
// 4. Estructuras Auxiliares de Contexto y Gestión (MGNT)
// ================================================================
typedef struct _RTW_INLINE_ADAPTER_CTX {
    LIST_ENTRY    ListEntry;        // +0x00 (0x10 bytes)
    UCHAR         IsInitialized;    // +0x10 (= 1)
    UCHAR         Padding[7];       // +0x11 .. +0x17
    PWIFI_ADAPTER OwnerAdapter;     // +0x18 (= Adapter)
} RTW_INLINE_ADAPTER_CTX, * PRTW_INLINE_ADAPTER_CTX;

C_ASSERT(sizeof(RTW_INLINE_ADAPTER_CTX) == 0x20);

typedef struct _MGNT_TRACKED_BLOCK {
    LIST_ENTRY ListEntry;           // +0x00 (Flink/Blink en lista 0x635738)
    PVOID      SelfPtr;             // +0x10 (Puntero al bloque asignado)
    ULONG      Size;                // +0x18 (Tamaño del bloque)
    ULONG      Padding;             // +0x1C
} MGNT_TRACKED_BLOCK, * PMGNT_TRACKED_BLOCK;

C_ASSERT(sizeof(MGNT_TRACKED_BLOCK) == 0x20);

typedef struct _ADAPTER_STATE_MACHINE {
    UCHAR Count;            // +0x00: Número de transiciones registradas (máx 32)
    UCHAR Padding[3];       // +0x01
    ULONG States[32];       // +0x04: Historial de estados (0x80 bytes)
} ADAPTER_STATE_MACHINE, * PADAPTER_STATE_MACHINE;

C_ASSERT(sizeof(ADAPTER_STATE_MACHINE) == 0x84);

// Subestructura HAL (+0x648 en WIFI_ADAPTER) — Tamaño exacto: 0x2768 bytes
typedef struct _WIFI_ADAPTER_SUB_648 {
    UCHAR       Reserved0[0x28];
    ULONG       PciBar0;                    // +0x28: BaseAddresses[0]
    ULONG       PciBar1;                    // +0x2C: BaseAddresses[1]
    UCHAR       PciInterruptLine;           // +0x30
    UCHAR       Reserved0a;                 // +0x31
    USHORT      PciCommand;                 // +0x32
    UCHAR       Reserved0b[0x0C];
    NDIS_HANDLE MiniportAdapterHandle;      // +0x40
    UCHAR       Reserved0c[0x18];
    ULONG       Status_0x60;                // +0x60: 1 = Adaptador abierto
    UCHAR       Reserved1[0x0C];
    KSPIN_LOCK  ThreadCountLock;            // +0x70
    KIRQL       ThreadCountSavedIrql;       // +0x78
    UCHAR       Padding79[7];               // +0x79
    NDIS_EVENT  AllThreadsStoppedEvent;     // +0x80 (0x18 bytes)
    INT         ActiveThreadCount;          // +0x98
    ULONG       NdisVersionInitFlag;        // +0x9C
    ULONG       NdisVersion;                // +0xA0
    UCHAR       Reserved2[0x1338];
    ULONG       MagicValue_13DC;            // +0x13DC (0x926)
    UCHAR       Reserved3[0xE30];
    PVOID       PowerCallbackHandle1;       // +0x2210
    PVOID       PowerCallbackHandle2;       // +0x2218
    UCHAR       Reserved4[0x1FE];
    UCHAR       Flag_0x241E;                // +0x241E
    UCHAR       Reserved5[0x2D4];
    UCHAR       Flag_0x26F3;                // +0x26F3
    UCHAR       InterruptThreadEnableFlag;  // +0x26F4
    UCHAR       InterruptConfigByte;        // +0x26F5
    UCHAR       PostInitExtraFlag;          // +0x26F6
    UCHAR       ReservedEnd[0x71];          // +0x26F7 .. +0x2768
} WIFI_ADAPTER_SUB_648, * PWIFI_ADAPTER_SUB_648;

C_ASSERT(sizeof(WIFI_ADAPTER_SUB_648) == 0x2768);

// Estructura principal del adaptador Wi-Fi — Tamaño exacto: 0x81B690 bytes
typedef struct _WIFI_ADAPTER {
    NDIS_HANDLE            MiniportAdapterHandle;       // +0x00
    PDEVICE_OBJECT         PhysicalDeviceObject;        // +0x08
    PDEVICE_OBJECT         FunctionalDeviceObject;      // +0x10
    PDEVICE_OBJECT         NextDeviceObject;            // +0x18
    WDFDEVICE              WdfDevice;                   // +0x20
    CHAR                   DeviceStackDepth;            // +0x28
    UCHAR                  Pad_29[0x36];                // +0x29 .. +0x5F
    UCHAR                  Pad_5F[0x19];                // +0x5F .. +0x78 (BDF puente PCIe / ASPM)
    PVOID                  IoPortMappedBase;            // +0x78 (NdisMRegisterIoPortRange)
    ULONG                  IoPortPhysicalBase;          // +0x80
    ULONG                  IoPortLength;                // +0x84
    PHYSICAL_ADDRESS       MemPhysicalAddress;          // +0x88
    ULONG                  MemLength;                   // +0x90
    ULONG                  Pad_94;                      // +0x94
    PVOID                  MemMappedBase;               // +0x98 (NdisMMapIoSpace - Registros MMIO)
    ULONG                  InterruptLevel;              // +0xA0
    UCHAR                  Pad_A4[0x348];               // +0xA4 .. +0x3EC
    UCHAR                  Pad_3EC[0x25C];              // +0x3EC .. +0x648
    PWIFI_ADAPTER_SUB_648  HalData;                     // +0x648
    UCHAR                  Pad_650[0x48];               // +0x650 .. +0x698
    UCHAR                  Pad_698[0x40];               // +0x698 .. +0x6D8
    PPORT_COMMON_INFO      PortCommonInfo;              // +0x6D8
    RTW_INLINE_ADAPTER_CTX InlineCtx;                   // +0x6E0 (0x20 bytes)
    UCHAR                  Pad_700[0x1A8];              // +0x700 .. +0x8A8
    PVOID                  BufferCache_0x8A8;           // +0x8A8
    UCHAR                  Pad_8B0[0x22C];              // +0x8B0 .. +0xADC
    UCHAR                  FailedFlag_0xADC;            // +0xADC
    UCHAR                  PnPFlag_ADD;                 // +0xADD
    UCHAR                  Pad_ADE[0x6A];               // +0xADE .. +0xB48
    PVOID                  VTable_0xB48;                // +0xB48
    UCHAR                  Pad_B50[0x320];              // +0xB50 .. +0xE70
    PVOID                  CommandContext_0xE70;        // +0xE70
    UCHAR                  Pad_E78[0x72];               // +0xE78 .. +0xEEA
    UCHAR                  IsActive_EEA;                // +0xEEA
    UCHAR                  Flag_EEB;                    // +0xEEB
    USHORT                 HardwareChipType;            // +0xEEC (2 bytes: 0x36 = RTL8822CE)
    USHORT                 PciVendorID;                 // +0xEEE
    USHORT                 PciDeviceID;                 // +0xEF0
    USHORT                 PciSubVendorID;              // +0xEF2
    USHORT                 PciSubSystemID;              // +0xEF4
    UCHAR                  PciRevisionID;               // +0xEF6
    UCHAR                  PcieCapabilityOffset;        // +0xEF7
    UCHAR                  PcieLinkControl;             // +0xEF8
    BOOLEAN                PcieClockPowerMgmtEnabled;   // +0xEF9
    UCHAR                  Pad_EFA[0x62C006];           // +0xEFA .. +0x62CF00
    UCHAR                  Pad_62CF00[0x8838];          // +0x62CF00 .. +0x635738
    LIST_ENTRY             MgntMemoryListHead;          // +0x635738 (Pad_62CF00 + 0x8838)
    UCHAR                  Pad_635748[0x1E205C];        // +0x635748 .. +0x8177A4
    UCHAR                  LargeZeroBuffer[0xA00];      // +0x8177A4 .. +0x8181A4
    UCHAR                  Pad_8181A4[0x2C8];           // +0x8181A4 .. +0x81846C
    UCHAR                  HaltingFlag_0x81846C;        // +0x81846C
    UCHAR                  Pad_81846D[0xF63];           // +0x81846D .. +0x8193D0
    RTW_THREAD_CTX         RxInterruptThread;           // +0x8193D0
    UCHAR                  Pad_819430[0x08];            // +0x819430 .. +0x819438
    RTW_THREAD_CTX         InterruptThread;             // +0x819438
    UCHAR                  Pad_819498[0x20C4];          // +0x819498 .. +0x81B55C
    ADAPTER_STATE_MACHINE  StateMachine;                // +0x81B55C (0x84 bytes)
    UCHAR                  Pad_81B5E0[0xA8];            // +0x81B5E0 .. +0x81B688
    VOID(*VirtualCallTable)(VOID);                      // +0x81B688 (0x08 bytes)
} WIFI_ADAPTER, * PWIFI_ADAPTER;

C_ASSERT(FIELD_OFFSET(WIFI_ADAPTER, IoPortMappedBase) == 0x78);
C_ASSERT(FIELD_OFFSET(WIFI_ADAPTER, MemMappedBase) == 0x98);
C_ASSERT(FIELD_OFFSET(WIFI_ADAPTER, HalData) == 0x648);
C_ASSERT(FIELD_OFFSET(WIFI_ADAPTER, PortCommonInfo) == 0x6D8);
C_ASSERT(FIELD_OFFSET(WIFI_ADAPTER, InlineCtx) == 0x6E0);
C_ASSERT(FIELD_OFFSET(WIFI_ADAPTER, HardwareChipType) == 0xEEC);
C_ASSERT(FIELD_OFFSET(WIFI_ADAPTER, MgntMemoryListHead) == 0x635738);
C_ASSERT(FIELD_OFFSET(WIFI_ADAPTER, StateMachine) == 0x81B55C);
C_ASSERT(sizeof(WIFI_ADAPTER) == 0x81B690);

// ================================================================
// 5. Prototipos globales de logging y trazas ETW
// ================================================================
ULONG    NTAPI InitCallbackState(_Inout_ PRTL_ETW_REGISTRATION_STATE Context, _In_opt_ PWSTR ProviderName, _In_opt_ PWSTR GroupName);
VOID     CleanupCallbackState(VOID);
VOID     Stub_DevicePnP_CancelOidHandler(VOID);

NTSTATUS LogSimple(_In_ PVOID ContextPtr, _In_ ULONG Tag, _In_ const VOID* LogData);
NTSTATUS LogEventNoName(_In_ PVOID ContextPtr, _In_ ULONG Tag, _In_ const VOID* LogData, _In_ ULONG ErrorCode);
NTSTATUS LogRich(_In_ PVOID ContextPtr, _In_ ULONG Tag, _In_ const VOID* LogData, _In_ ULONG P1, _In_ ULONG P2, _In_ ULONG P3);
NTSTATUS LogNamedEvent(_In_ PVOID ContextPtr, _In_ ULONG Tag, _In_ const VOID* LogData, _In_opt_ const char* Name);

NTSTATUS EtwWriteWrapper(_In_ __int64 ProviderContext, _In_ const UCHAR* EventMetadata, _In_opt_ LPCGUID ActivityId, _In_opt_ LPCGUID RelatedActivityId, _In_ ULONG UserDataCount, _Inout_ PEVENT_DATA_DESCRIPTOR UserData);

#endif // RTW_TYPES_H
