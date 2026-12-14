// ================================================================
// wdi_adapter.h — Declaraciones del adaptador WDI 1.1.9 y sus subrutinas
// ================================================================

#ifndef WDI_ADAPTER_H
#define WDI_ADAPTER_H

#include <ntddk.h>
#include <ndis.h>
#include <dot11wdi.h>
#include <wdf.h>
#include <wdfminiport.h>

// Constantes WDI / Hardware RTL8822C
#define WDI_VERSION_MIN                 WDI_VERSION_1_1_9
#define WDI_HEADER_MAGIC                0x007001C0
#define PCI_DEVICE_ID_57                0x39        // 57 en decimal
#define ADAPTER_ZERO_SIZE               0x7D0       // 2000 bytes

// ETW Tags de WdiAllocateAdapter
#define ETW_TAG_ALLOC_BEGIN             0x18        // 24
#define ETW_TAG_WDI_VERSION             0x19        // 25
#define ETW_TAG_WDI_VERSION_LOW         0x1A        // 26
#define ETW_TAG_WDF_DEVICE_FAIL         0x1B        // 27
#define ETW_TAG_WDF_DEVICE_OK           0x1C        // 28
#define ETW_TAG_INIT_HW1_FAIL           0x1D        // 29
#define ETW_TAG_CONFIG_FAIL             0x1E        // 30
#define ETW_TAG_PCI_CHECK_FAIL          0x1F        // 31
#define ETW_TAG_INSUFFICIENT_RES        0x20        // 32
#define ETW_TAG_INIT_HW_FAIL            0x21        // 33
#define ETW_TAG_PCI_ALLOC_FAIL          0x22        // 34
#define ETW_TAG_POSTINIT_FAIL           0x23        // 35
#define ETW_TAG_PRECHECK_FAIL           0x24        // 36
#define ETW_TAG_ALLOC_SUCCESS           0x25        // 37
#define ETW_TAG_ALLOC_CLEANUP           0x26        // 38

// Forward declarations de estructuras internas de Realtek
typedef struct _WIFI_ADAPTER WIFI_ADAPTER, * PWIFI_ADAPTER;
typedef struct _RTW_WORK_ITEM_CTX RTW_WORK_ITEM_CTX, * PRTW_WORK_ITEM_CTX;
typedef struct _RTW_THREAD_CTX RTW_THREAD_CTX, * PRTW_THREAD_CTX;
typedef struct _ADAPTER_STATE_MACHINE ADAPTER_STATE_MACHINE, * PADAPTER_STATE_MACHINE;

// ================================================================
// Función principal WDI (MINIPORT_WDI_ALLOCATE_ADAPTER)
// ================================================================
MINIPORT_WDI_ALLOCATE_ADAPTER WdiAllocateAdapter;

// ================================================================
// Subrutinas de inicialización de hardware y recursos PCI
// ================================================================
PVOID       AllocInitialResource(VOID);
NTSTATUS NdisAllocateAdapterMemory(
    _In_  NDIS_HANDLE    MiniportAdapterHandle,
    _Out_ PWIFI_ADAPTER* OutAdapter,
    _In_  SIZE_T         AdapterSize
);

NDIS_STATUS    N6PciFindAdapter(
    _In_  PWIFI_ADAPTER       Adapter,
    _In_  PNDIS_RESOURCE_LIST AllocatedResources,
    _Out_ PINT                OutErrorCode,
    _Out_ PINT                OutErrorValue
);

VOID        InitPostDeviceCreation(_In_ PWIFI_ADAPTER Adapter);
VOID        InitComponentA(_In_ PWIFI_ADAPTER Adapter);
VOID        InitComponentB(_In_ PWIFI_ADAPTER Adapter);
NTSTATUS    InitHwStep1(_In_ PWIFI_ADAPTER Adapter);
BOOLEAN     PciCheckDevice(_In_ PNDIS_HANDLE MiniportHandlePtr);
BOOLEAN     CheckResourceAvailability(_In_ PWIFI_ADAPTER Adapter, _In_ USHORT ChipType);
VOID        InitPreHw(_In_ PWIFI_ADAPTER Adapter);
VOID        InitPrePhy(_In_ PWIFI_ADAPTER Adapter);
NDIS_STATUS RtwInitHardwarePhase4(_Inout_ PWIFI_ADAPTER Adapter);
VOID        InitPhyMac(_In_ PWIFI_ADAPTER Adapter);
VOID        InitComponentC(_In_ PWIFI_ADAPTER Adapter);
VOID        InitComponentD(_In_ PWIFI_ADAPTER Adapter);
VOID        InitComponentE(_In_ PWIFI_ADAPTER Adapter);
VOID        InitComponentF(_In_ PWIFI_ADAPTER Adapter);
VOID        InitComponentG(_In_ PWIFI_ADAPTER Adapter);
VOID        InitComponentH(_In_ PWIFI_ADAPTER Adapter);
VOID        InitComponentI(_In_ PWIFI_ADAPTER Adapter);
VOID        InitComponentJ(_In_ PWIFI_ADAPTER Adapter);
VOID        InitComponentK(_In_ PWIFI_ADAPTER Adapter);
VOID        InitComponentL(_In_ PWIFI_ADAPTER Adapter);
VOID        InitPrePciCheck(_In_ PWIFI_ADAPTER Adapter);
NTSTATUS    PciValidate(_In_ PWIFI_ADAPTER Adapter);
VOID        InitPlatformWorkItemsAndTimers(_In_ PWIFI_ADAPTER Adapter);
VOID        PrePostInit(_In_ PWIFI_ADAPTER Adapter);
NTSTATUS    PostInitFinal(_In_ PWIFI_ADAPTER Adapter);

VOID        InitConditionalA(_In_ PWIFI_ADAPTER Adapter);
VOID        InitConditionalB(_In_ PWIFI_ADAPTER Adapter);
VOID        InitConditionalC(_In_ PWIFI_ADAPTER Adapter);
VOID        InitConditionalD(_In_ PWIFI_ADAPTER Adapter);

VOID RtRollbackAndCleanupAdapterResources(
    _In_ PWIFI_ADAPTER Adapter,
    _In_ PADAPTER_STATE_MACHINE StateSnapshot
);

NDIS_STATUS AllocateAdapterContext(
    _Out_ PWIFI_ADAPTER* OutAdapter,
    _In_  NDIS_HANDLE    MiniportAdapterHandle
);


// ================================================================
// Callbacks de hilos y WorkItems del adaptador
// ================================================================
VOID        RxHandleInterruptThreadProc(_In_ PRTW_THREAD_CTX ThreadCtx);
VOID        InterruptThreadProc(_In_ PRTW_THREAD_CTX ThreadCtx);
VOID        WdiTaskThreadProc(_In_ PRTW_THREAD_CTX ThreadCtx);
VOID        WdiPropertyThreadProc(_In_ PRTW_THREAD_CTX ThreadCtx);
VOID        PnpWorkItemCallback(_In_ PVOID Context);

#endif // WDI_ADAPTER_H
