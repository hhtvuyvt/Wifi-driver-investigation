// ================================================================
// pci_bus.c — Detección de hardware PCIe, configuración y mapeo de BARs
// Implementación reconstruida de N6PciFindAdapter y subrutinas de bus
// ================================================================

#include "include/driver.h"

// Declaraciones de subrutinas internas de Nivel 6 (stubs temporales)
extern NTSTATUS RtwConfigurePciCacheLineSize(
    _In_  PWIFI_ADAPTER      Adapter,
    _In_  PPCI_COMMON_CONFIG PciConfig,
    _In_  UCHAR              CacheLineSize,
    _Out_ PULONG             OutErrorCode,
    _Out_ PULONG             OutErrorValue
);
extern NTSTATUS RtwQueryPcieClockPowerMgmt(
    _In_  PWIFI_ADAPTER Adapter,
    _Out_ PULONG        OutErrorCode,
    _Out_ PULONG        OutErrorValue,
    _Out_ PBOOLEAN      OutClockPmEnabled
);
extern NTSTATUS FUN_1400419ec(_In_ PWIFI_ADAPTER Adapter);
extern VOID     FUN_140041458(
    _In_  PWIFI_ADAPTER Adapter,
    _In_  USHORT        VendorId,
    _In_  USHORT        DeviceId,
    _In_  UCHAR         InterruptLine,
    _In_  UCHAR         Arg5,
    _In_  CHAR          Arg6,
    _In_  UCHAR         Arg7,
    _Out_ PUCHAR        OutBus,
    _Out_ PUCHAR        OutDev,
    _Out_ PUCHAR        OutFunc
);
extern ULONG    FUN_14000b474(_In_ PWIFI_ADAPTER Adapter, _In_ UCHAR Bus, _In_ UCHAR Dev, _In_ UCHAR Func, _In_ ULONG Offset);
extern VOID     FUN_140043074(_In_ PWIFI_ADAPTER Adapter);
extern ULONG_PTR FUN_140041088(_In_ PWIFI_ADAPTER Adapter, _In_ UCHAR Bus, _In_ UCHAR Dev, _In_ UCHAR Func);
extern VOID     FUN_1400417c8(_In_ PWIFI_ADAPTER Adapter, _In_ PUCHAR AspmState, _Out_ PUSHORT OutCap);
extern VOID     WPP_SF_DDDDDD(_In_ PVOID Context, _In_ USHORT Id, _In_ LPCGUID Guid, _In_ ULONG Val);
extern VOID     LogEventDword(_In_ PVOID Context, _In_ USHORT Id, _In_ LPCGUID Guid, _In_ ULONG Value);

#define NDIS_STATUS_IGNORED_RESOURCE ((NDIS_STATUS)0x00010003L)

// ================================================================
// GetMaxMmioWindowSize (FUN_1401a2528)
// Retorna el tamaño máximo esperado del BAR MMIO (16 KB o 64 KB)
// ================================================================
ULONG GetMaxMmioWindowSize(_In_ PWIFI_ADAPTER Adapter)
{
    USHORT chipType = Adapter->HardwareChipType;

    // Máscara 0x824800 cubre: 0x0B, 0x0E, 0x11, 0x17; más 0x1A -> 16 KB (0x4000)
    if ((chipType < 0x18 && ((0x824800U >> (chipType & 0x1F)) & 1) != 0) ||
        chipType == 0x1A)
    {
        return 0x4000;
    }

    // Chips modernos (incluyendo RTL8822CE = 0x36) -> 64 KB (0x10000)
    return 0x10000;
}

// ================================================================
// ExpectedRevisionId (FUN_140042d40)
// Valida la revisión esperada del silicio según HardwareChipType
// ================================================================
ULONG ExpectedRevisionId(_In_ PWIFI_ADAPTER Adapter)
{
    switch (Adapter->HardwareChipType) {
    case 0x04: // RTL8191SE / RTL8176
    case 0x0E: // RTL8188EE
    case 0x14: // RTL8813AE
    case 0x17: // RTL8812AE
    case 0x33: // RTL8192FE
        return 1;

    default:   // RTL8822CE (0x36) y demás chips -> Revisión 0
        return 0;
    }
}

// ================================================================
// RtwMapSingleResourceDescriptor (FUN_140044b80)
// Mapea un descriptor individual (Puerto I/O, Interrupción o MMIO)
// ================================================================
NDIS_STATUS RtwMapSingleResourceDescriptor(
    _Inout_ PWIFI_ADAPTER                  Adapter,
    _In_    PCM_PARTIAL_RESOURCE_DESCRIPTOR Descriptor
)
{
    NDIS_STATUS status;
    ULONG       errorCode;
    ULONG       errorValue;

    if (Descriptor->Type == CmResourceTypePort) {
        Adapter->IoPortPhysicalBase = Descriptor->u.Port.Start.LowPart;
        Adapter->IoPortLength = Descriptor->u.Port.Length;

        status = NdisMRegisterIoPortRange(
            &Adapter->IoPortMappedBase,
            Adapter->HalData->MiniportAdapterHandle,
            Adapter->IoPortPhysicalBase,
            Adapter->IoPortLength
        );
        if (status == NDIS_STATUS_SUCCESS) {
            return NDIS_STATUS_SUCCESS;
        }

        errorCode = 0xC0001394; // NDIS_ERROR_CODE_BAD_IO_BASE_ADDRESS
        errorValue = 0x111;
    }
    else if (Descriptor->Type == CmResourceTypeInterrupt) {
        Adapter->InterruptLevel = Descriptor->u.Interrupt.Level;
        return NDIS_STATUS_SUCCESS;
    }
    else if (Descriptor->Type == CmResourceTypeMemory) {
        if (GetMaxMmioWindowSize(Adapter) < Descriptor->u.Memory.Length) {
            return NDIS_STATUS_IGNORED_RESOURCE; // 0x10003: Ignorar BAR secundario grande
        }

        Adapter->MemPhysicalAddress = Descriptor->u.Memory.Start;
        Adapter->MemLength = Descriptor->u.Memory.Length;

        status = NdisMMapIoSpace(
            &Adapter->MemMappedBase,
            Adapter->HalData->MiniportAdapterHandle,
            Adapter->MemPhysicalAddress,
            Adapter->MemLength
        );
        if (status == NDIS_STATUS_SUCCESS) {
            return NDIS_STATUS_SUCCESS;
        }

        errorCode = 0xC0001388; // NDIS_ERROR_CODE_RESOURCE_CONFLICT
        errorValue = 0x112;
    }
    else {
        return NDIS_STATUS_SUCCESS;
    }

    NdisWriteErrorLogEntry(Adapter->MiniportAdapterHandle, errorCode, 1, errorValue);
    return status;
}

// ================================================================
// RtwParseAndAssignHardwareResources (FUN_140044c60)
// ================================================================
NDIS_STATUS RtwParseAndAssignHardwareResources(
    _Inout_ PWIFI_ADAPTER       Adapter,
    _In_    PNDIS_RESOURCE_LIST ResourceList,
    _Out_   PINT                OutErrorCode,
    _Out_   PINT                OutErrorValue
)
{
    NDIS_STATUS status = NDIS_STATUS_SUCCESS;
    BOOLEAN     hasIoPort = FALSE;
    BOOLEAN     hasInterrupt = FALSE;
    BOOLEAN     hasMemory = FALSE;
    ULONG       i;

    if (ResourceList != NULL && ResourceList->Count != 0) {
        for (i = 0; i < ResourceList->Count; i++) {
            PCM_PARTIAL_RESOURCE_DESCRIPTOR desc = &ResourceList->PartialDescriptors[i];

            status = RtwMapSingleResourceDescriptor(Adapter, desc);
            if (status == NDIS_STATUS_SUCCESS) {
                if (desc->Type == CmResourceTypePort) {
                    hasIoPort = TRUE;
                }
                else if (desc->Type == CmResourceTypeInterrupt) {
                    hasInterrupt = TRUE;
                }
                else if (desc->Type == CmResourceTypeMemory) {
                    hasMemory = TRUE;
                }
            }
            else if (status != NDIS_STATUS_IGNORED_RESOURCE) {
                break;
            }
        }

        if (hasIoPort && hasInterrupt && hasMemory) {
            return status;
        }
    }

    if (OutErrorCode != NULL) {
        *OutErrorCode = (INT)0xC0001388; // NDIS_ERROR_CODE_RESOURCE_CONFLICT
    }
    if (OutErrorValue != NULL) {
        *OutErrorValue = hasIoPort ? ((hasInterrupt ? 1 : 0) + 0x604) : 0x603;
    }

    return (NDIS_STATUS)0xC001001E; // NDIS_STATUS_RESOURCE_CONFLICT
}

// ================================================================
// RtwInitializePciConfig (FUN_1400449d0)
// Activa Bus Master, localiza capacidad PCIe (0x10) y configura ASPM
// ================================================================
NDIS_STATUS RtwInitializePciConfig(
    _Inout_ PWIFI_ADAPTER      Adapter,
    _In_    PPCI_COMMON_CONFIG PciConfig
)
{
    NDIS_STATUS status = (NDIS_STATUS)0xC0010006; // NDIS_STATUS_ADAPTER_NOT_FOUND
    ULONG       errorCode = 0xC000138B;
    ULONG       errorValue = 0;
    USHORT      pciCommand = PciConfig->Command;
    ULONG       bytesTransfer = 0;
    UCHAR       capOffset;
    UCHAR       capHeader[2] = { 0 };
    UCHAR       reg98 = 0;

    // 1. Habilitar PCI Bus Mastering (bit 2 del registro Command)
    if ((pciCommand & PCI_ENABLE_BUS_MASTER) == 0) {
        pciCommand |= PCI_ENABLE_BUS_MASTER;
        bytesTransfer = NdisMSetBusData(
            Adapter->MiniportAdapterHandle,
            PCI_WHICHSPACE_CONFIG,
            FIELD_OFFSET(PCI_COMMON_CONFIG, Command),
            &pciCommand,
            sizeof(USHORT)
        );
        if (bytesTransfer != sizeof(USHORT)) {
            errorValue = 0x102;
            goto LogFailure;
        }

        bytesTransfer = NdisMGetBusData(
            Adapter->MiniportAdapterHandle,
            PCI_WHICHSPACE_CONFIG,
            FIELD_OFFSET(PCI_COMMON_CONFIG, Command),
            &pciCommand,
            sizeof(USHORT)
        );
        if (bytesTransfer != sizeof(USHORT)) {
            errorValue = 0x101;
            goto LogFailure;
        }

        if ((pciCommand & PCI_ENABLE_BUS_MASTER) == 0) {
            errorCode = 0x80001396;
            errorValue = 0x201;
            goto LogFailure;
        }
    }

    // 2. Configurar Cache Line Size (8 DWORDs = 32 bytes) y Clock Power Management
    if (RtwConfigurePciCacheLineSize(Adapter, PciConfig, 8, &errorCode, &errorValue) == STATUS_SUCCESS) {
        NTSTATUS pmStatus = RtwQueryPcieClockPowerMgmt(
            Adapter,
            &errorCode,
            &errorValue,
            &Adapter->PcieClockPowerMgmtEnabled
        );
        status = (pmStatus == STATUS_SUCCESS) ? NDIS_STATUS_SUCCESS : (NDIS_STATUS)0xC0010006;
    }

LogFailure:
    if (status != NDIS_STATUS_SUCCESS) {
        NdisWriteErrorLogEntry(Adapter->MiniportAdapterHandle, errorCode, 1, errorValue);
    }

    // 3. Buscar la capacidad PCI Express (Capability ID == 0x10)
    capOffset = PciConfig->u.type0.CapabilitiesPtr;
    while (capOffset != 0) {
        bytesTransfer = NdisMGetBusData(
            Adapter->MiniportAdapterHandle,
            PCI_WHICHSPACE_CONFIG,
            capOffset,
            capHeader,
            sizeof(capHeader)
        );
        if (bytesTransfer != sizeof(capHeader) || capHeader[0] == PCI_CAPABILITY_ID_PCI_EXPRESS) {
            break;
        }
        capOffset = capHeader[1];
    }

    if (bytesTransfer != sizeof(capHeader) && ShouldLog(2) && (g_TraceProvider.KeywordMask & 0x02)) {
        LogEventNoName(g_TraceProvider.ContextPtr, 0x6A, &g_EtwProviderGuid, bytesTransfer);
    }

    if (capHeader[0] == PCI_CAPABILITY_ID_PCI_EXPRESS) {
        Adapter->PcieCapabilityOffset = capOffset;
        if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
            LogEventNoName(g_TraceProvider.ContextPtr, 0x6B, &g_EtwProviderGuid, capOffset);
        }

        NdisMGetBusData(
            Adapter->MiniportAdapterHandle,
            PCI_WHICHSPACE_CONFIG,
            capOffset + 0x10,
            &Adapter->PcieLinkControl,
            sizeof(UCHAR)
        );
        if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
            LogEventNoName(g_TraceProvider.ContextPtr, 0x6C, &g_EtwProviderGuid, Adapter->PcieLinkControl);
        }
    }
    else if (ShouldLog(2) && (g_TraceProvider.KeywordMask & 0x02)) {
        LogSimple(g_TraceProvider.ContextPtr, 0x6D, &g_EtwProviderGuid);
    }

    // 4. Ajuste propietario de Realtek en registro PCI 0x98 (bit 0x10)
    NdisMGetBusData(Adapter->MiniportAdapterHandle, PCI_WHICHSPACE_CONFIG, 0x98, &reg98, sizeof(UCHAR));
    reg98 |= 0x10;
    NdisMSetBusData(Adapter->MiniportAdapterHandle, PCI_WHICHSPACE_CONFIG, 0x98, &reg98, sizeof(UCHAR));

    return status;
}

// ================================================================
// PostResourceAssignInit (0x140048c90)
// Detecta puente PCIe upstream y configura estado ASPM del chipset
// ================================================================
VOID PostResourceAssignInit(_Inout_ PWIFI_ADAPTER Adapter)
{
    NTSTATUS status = STATUS_UNSUCCESSFUL;
    PUCHAR   busPtr = &Adapter->Pad_5F[0];
    PUCHAR   devPtr = &Adapter->Pad_5F[1];
    PUCHAR   funcPtr = &Adapter->Pad_5F[2];

    if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
        LogSimple(g_TraceProvider.ContextPtr, 0x15, &g_EtwProviderGuid);
    }

    if (Adapter->Pad_3EC[0x77] != 0) {
        status = FUN_1400419ec(Adapter);
    }

    if (status == STATUS_SUCCESS) {
        FUN_140041458(
            Adapter,
            Adapter->PciVendorID,
            Adapter->PciDeviceID,
            (UCHAR)Adapter->InterruptLevel,
            2,
            (CHAR)-128,
            0xFF,
            busPtr,
            devPtr,
            funcPtr
        );

        if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
            LogRich(g_TraceProvider.ContextPtr, 0x16, &g_EtwProviderGuid, *busPtr, *devPtr, *funcPtr);
        }

        if (*busPtr == 0xFF || *devPtr == 0xFF || *funcPtr == 0xFF) {
            ULONG val = FUN_14000b474(Adapter, 0, 0, 0, 0x2C);
            *(PULONG)(Adapter->Pad_5F + 0x0D) = val;

            if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
                LogEventNoName(g_TraceProvider.ContextPtr, 0x19, &g_EtwProviderGuid, val);
            }
        }
        else {
            FUN_140043074(Adapter);
            if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
                WPP_SF_DDDDDD(g_TraceProvider.ContextPtr, 0x17, &g_EtwProviderGuid, Adapter->Pad_5F[3]);
            }

            if (Adapter->Pad_5F[6] != 0x04) {
                ULONG val = FUN_14000b474(
                    Adapter,
                    Adapter->Pad_5F[3],
                    Adapter->Pad_5F[4],
                    Adapter->Pad_5F[5],
                    Adapter->Pad_5F[0x11] + 0x10
                );
                Adapter->Pad_5F[0x12] = (UCHAR)val;

                if (Adapter->Pad_5F[6] == 0x02) {
                    ULONG_PTR res = FUN_140041088(Adapter, Adapter->Pad_5F[3], Adapter->Pad_5F[4], Adapter->Pad_5F[5]);
                    Adapter->Pad_5F[0x15] = (UCHAR)res;
                }
            }

            FUN_1400417c8(Adapter, Adapter->Pad_5F + 0x11, (PUSHORT)(Adapter->Pad_5F + 0x13));

            if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
                LogEventDword(g_TraceProvider.ContextPtr, 0x18, &g_EtwProviderGuid, Adapter->Pad_5F[0x11]);
            }
        }
    }
    else {
        Adapter->Pad_5F[3] = 0xFF;
        Adapter->Pad_5F[4] = 0xFF;
        Adapter->Pad_5F[0x0D] = 0xFF;
        Adapter->Pad_5F[0x0E] = 0xFF;
        Adapter->Pad_5F[0x0F] = 0xFF;
        Adapter->Pad_5F[0x10] = 0xFF;
        *busPtr = 0xFF;
        *devPtr = 0xFF;
        *funcPtr = 0xFF;
        Adapter->Pad_5F[5] = 0xFF;
        Adapter->Pad_5F[7] = 0xFF;
        Adapter->Pad_5F[8] = 0x00;
        Adapter->Pad_5F[9] = 0xFF;
        Adapter->Pad_5F[0x0A] = 0x00;
        Adapter->Pad_5F[0x11] = 0xFF;

        if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
            LogSimple(g_TraceProvider.ContextPtr, 0x1A, &g_EtwProviderGuid);
        }
    }

    if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
        LogSimple(g_TraceProvider.ContextPtr, 0x1B, &g_EtwProviderGuid);
    }
}

// ================================================================
// N6PciFindAdapter (FUN_1400428e0)
// Punto de entrada principal de detección y mapeo PCIe en WdiAllocateAdapter
// ================================================================
NDIS_STATUS N6PciFindAdapter(
    _Inout_ PWIFI_ADAPTER       Adapter,
    _In_    PNDIS_RESOURCE_LIST AllocatedResources,
    _Out_   PINT                OutErrorCode,
    _Out_   PINT                OutErrorValue
)
{
    PWIFI_ADAPTER_SUB_648 halData = Adapter->HalData;
    PCI_COMMON_CONFIG     pciConfig = { 0 };
    ULONG                 bytesRead;
    NDIS_STATUS           status;
    USHORT                etwTag = 0;

    if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
        LogNamedEvent(g_TraceProvider.ContextPtr, 0x4E, &g_EtwProviderGuid, "N6PciFindAdapter");
    }

    bytesRead = NdisMGetBusData(
        Adapter->MiniportAdapterHandle,
        PCI_WHICHSPACE_CONFIG,
        0,
        &pciConfig,
        PCI_COMMON_HDR_LENGTH // 0x40 bytes
    );

    if (bytesRead != PCI_COMMON_HDR_LENGTH) {
        if (OutErrorCode != NULL)  *OutErrorCode = (INT)0xC000138B;
        if (OutErrorValue != NULL) *OutErrorValue = 0x101;
        return (NDIS_STATUS)0xC0010006; // NDIS_STATUS_ADAPTER_NOT_FOUND
    }

    // 1. Identificación del chipset Realtek por PCI DeviceID
    switch (pciConfig.DeviceID) {
    case 0x8723: // RTL8723AE
        Adapter->HardwareChipType = 0x08;
        if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
            LogEventDword(g_TraceProvider.ContextPtr, 0x4F, &g_EtwProviderGuid, pciConfig.VendorID);
        }
        break;

    case 0x8191:
    case 0x8176:
    case 0x8177:
    case 0x8178:
        Adapter->HardwareChipType = 0x04;
        break;

    case 0x8193:
    case 0x002B:
        Adapter->HardwareChipType = 0x06;
        etwTag = 0x50;
        break;

    case 0x8179:
        Adapter->HardwareChipType = 0x0E;
        break;

    case 0x8812:
        Adapter->HardwareChipType = 0x17;
        etwTag = 0x51;
        break;

    case 0x8821:
        Adapter->HardwareChipType = 0x1A;
        etwTag = 0x52;
        break;

    case 0x818B:
        Adapter->HardwareChipType = 0x11;
        etwTag = 0x53;
        break;

    case 0xF192:
        Adapter->HardwareChipType = 0x33;
        etwTag = 0x54;
        break;

    case 0x8813:
        Adapter->HardwareChipType = 0x14;
        etwTag = 0x55;
        break;

    case 0xB723:
    case 0x8753:
        Adapter->HardwareChipType = 0x0B;
        etwTag = 0x56;
        break;

    case 0xB821:
    case 0xC821:
        Adapter->HardwareChipType = 0x2C;
        etwTag = 0x57;
        break;

    case 0xB814:
        Adapter->HardwareChipType = 0x2F;
        etwTag = 0x58;
        break;

    case 0xB822: // RTL8822BE
        Adapter->HardwareChipType = 0x20;
        etwTag = 0x59;
        break;

    case 0xC822: // RTL8822CE
        Adapter->HardwareChipType = 0x36;
        etwTag = 0x5A;
        break;

    case 0xD723:
        Adapter->HardwareChipType = 0x29;
        etwTag = 0x5B;
        break;

    default:
        Adapter->HardwareChipType = 0x39;
        if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
            LogEventDword(g_TraceProvider.ContextPtr, 0x5C, &g_EtwProviderGuid, pciConfig.VendorID);
        }
        break;
    }

    if (etwTag != 0 && ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
        LogRich(g_TraceProvider.ContextPtr, etwTag, &g_EtwProviderGuid, pciConfig.VendorID, pciConfig.DeviceID, pciConfig.RevisionID);
    }

    // 2. Almacenar identificadores PCI en WIFI_ADAPTER
    Adapter->PciVendorID = pciConfig.VendorID;
    Adapter->PciSubVendorID = pciConfig.u.type0.SubVendorID;
    Adapter->PciSubSystemID = pciConfig.u.type0.SubSystemID;
    Adapter->PciDeviceID = pciConfig.DeviceID;
    Adapter->PciRevisionID = pciConfig.RevisionID;

    // 3. Configurar Bus Master y capacidades PCIe
    status = RtwInitializePciConfig(Adapter, &pciConfig);
    if (status != NDIS_STATUS_SUCCESS) {
        if (ShouldLog(2) && (g_TraceProvider.KeywordMask & 0x02)) {
            LogEventNoName(g_TraceProvider.ContextPtr, 0x5D, &g_EtwProviderGuid, status);
        }
        return status;
    }

    // 4. Registrar BARs e interrupción en HalData
    halData->PciBar0 = pciConfig.u.type0.BaseAddresses[0];
    if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x01)) {
        LogEventNoName(g_TraceProvider.ContextPtr, 0x5E, &g_EtwProviderGuid, halData->PciBar0);
    }

    halData->PciBar1 = pciConfig.u.type0.BaseAddresses[1];
    if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x01)) {
        LogEventNoName(g_TraceProvider.ContextPtr, 0x5F, &g_EtwProviderGuid, halData->PciBar1);
    }
    halData->PciInterruptLine = pciConfig.u.type0.InterruptLine;
    if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x01)) {
        LogEventNoName(g_TraceProvider.ContextPtr, 0x60, &g_EtwProviderGuid, halData->PciInterruptLine);
    }
    halData->PciCommand = pciConfig.Command;
    if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x01)) {
        LogEventNoName(g_TraceProvider.ContextPtr, 0x61, &g_EtwProviderGuid, halData->PciCommand);
    }
    // 5. Mapear recursos de hardware (Puertos I/O, Interrupción y MMIO)
    status = RtwParseAndAssignHardwareResources(Adapter, AllocatedResources, OutErrorCode, OutErrorValue);
    if (status != NDIS_STATUS_SUCCESS) {
        if (ShouldLog(2) && (g_TraceProvider.KeywordMask & 0x02)) {
            LogEventNoName(g_TraceProvider.ContextPtr, 0x62, &g_EtwProviderGuid, status);
        }
        return status;
    }
    // 6. Configurar puente PCIe upstream y validar revisión del silicio
    PostResourceAssignInit(Adapter);
    if (Adapter->PciRevisionID == (UCHAR)ExpectedRevisionId(Adapter)) {
        if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
            LogNamedEvent(g_TraceProvider.ContextPtr, 99, &g_EtwProviderGuid, "N6PciFindAdapter");
        }
        return NDIS_STATUS_SUCCESS;
    }
    if (OutErrorCode != NULL)  *OutErrorCode = (INT)0xC000138B;
    if (OutErrorValue != NULL) *OutErrorValue = 0x103;
    return (NDIS_STATUS)0xC0010006; // NDIS_STATUS_ADAPTER_NOT_FOUND
}

// ================================================================
// InitHalChipOperations (FUN_14003d158)
// Configura el bit 0 del offset PCI 0x05 según HalData + 0x2759
// ================================================================
static VOID InitHalChipOperations(_Inout_ PWIFI_ADAPTER Adapter)
{
    UCHAR ioEnableFlag = *((PUCHAR)Adapter->HalData + 0x2759);
    UCHAR pciByte05 = 0;

    if (ioEnableFlag < 2) {
        if (NdisMGetBusData(Adapter->MiniportAdapterHandle, PCI_WHICHSPACE_CONFIG, 0x05, &pciByte05, 1) == 1) {
            if (ioEnableFlag == 0) {
                pciByte05 &= 0xFE;
            }
            else {
                pciByte05 |= 0x01;
            }
            NdisMSetBusData(Adapter->MiniportAdapterHandle, PCI_WHICHSPACE_CONFIG, 0x05, &pciByte05, 1);
        }
        else if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
            LogSimple(g_TraceProvider.ContextPtr, 0x35, &g_EtwProviderGuid);
        }
    }
}

// ================================================================
// RtwInitHardwarePhase4 (FUN_140042f10)
// Valida revisión PCIe, configura offset PCI 0x79 y ejecuta InitHalChipOperations
// ================================================================
NDIS_STATUS RtwInitHardwarePhase4(_Inout_ PWIFI_ADAPTER Adapter)
{
    UCHAR actualRevisionId = Adapter->PciRevisionID;

    if (actualRevisionId == (UCHAR)ExpectedRevisionId(Adapter)) {
        UCHAR pciReg79 = 0x50;
        NdisMSetBusData(Adapter->MiniportAdapterHandle, PCI_WHICHSPACE_CONFIG, 0x79, &pciReg79, 1);
        InitHalChipOperations(Adapter);
        return NDIS_STATUS_SUCCESS;
    }

    if (ShouldLog(4) && (g_TraceProvider.KeywordMask & 0x02)) {
        LogRich(
            g_TraceProvider.ContextPtr,
            0x6E,
            &g_EtwProviderGuid,
            Adapter->PciVendorID,
            Adapter->PciDeviceID,
            actualRevisionId
        );
    }

    NdisWriteErrorLogEntry(Adapter->MiniportAdapterHandle, 0xC000138B, 1, 0x101);
    return (NDIS_STATUS)0xC0010006; // NDIS_STATUS_ADAPTER_NOT_FOUND
}
