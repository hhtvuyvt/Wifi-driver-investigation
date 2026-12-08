---
tags:
  - driver
  - realtek
  - pci
  - seh
  - hardware
  - wifi
aliases:
  - RtwInitializePciConfig
  - sub_140044978
  - Configuración Bus PCIe
status: complete
confidence: high
---
# RtwInitializePciConfig

Rutina de configuración del espacio PCI Express (`0x140044978`). Activa el bit
*Bus Master* (`0x04`) en el registro `PCI Command` para permitir transferencias DMA,
ajusta `CacheLineSize` (`0x0C`) a 32 bytes (`0x08`), consulta el soporte de
*Clock Power Management* (`CLKREQ#`), localiza la capacidad PCIe (`0x10`) y
habilita el bit `0x10` en el registro específico de Realtek `0x98`.

> **[HECHO CRÍTICO — PUNTO DE UNIÓN SEH]**  
> Esta es la **única función** de todo `rtwlane.sys` compilada con manejo de
> excepciones estructurales (`__try / __leave / __finally`), enlazada a través
> de `.pdata` (`0x140AB4818`) -> `UNWIND_INFO` (`0x140596CC4`) -> Thunk
> `0x14007BD57` -> `ntoskrnl.exe![[__C_specific_handler]]`.

---

## 1. Firma y Convención

```c
NDIS_STATUS __cdecl RtwInitializePciConfig(
    PWIFI_ADAPTER       Adapter,     // rcx
    PPCI_COMMON_CONFIG  PciConfig    // rdx
);
```

---

## 2. Bloque Protegido `__try / __leave / __finally`

| Metadato `.pdata` / `.xdata` | Dirección / Valor | Significado |
| :--- | :--- | :--- |
| `_IMAGE_RUNTIME_FUNCTION_ENTRY` | `0x140AB4818` | Entrada en `.pdata` (`0x44978` .. `0x44C57`) |
| `UNWIND_INFO` | `0x140596CC4` | `Flags = UNW_FLAG_UHANDLER (0x02)` |
| `ExceptionHandler` | `0x140596CDC` -> `0x0007BD57` | Apunta al thunk `NTOSKRNL.EXE::__C_specific_handler` |
| `SCOPE_TABLE.BeginAddress` | `0x1400449A9` | Inicio del bloque `__try` (lectura de `PciConfig->Command`) |
| `SCOPE_TABLE.EndAddress` | `0x140044A9B` | Fin del bloque `__try` (retorno de `RtwQueryPcieClockPowerMgmt`) |
| `SCOPE_TABLE.HandlerAddress` | `0x1404CC676` | *Funclet* `__finally` (`FUN_1404cc676`) |
| `SCOPE_TABLE.JumpTarget` | `0x00000000` | `0` confirma manejador de terminación `__finally` (no `__except`) |

### Funcionamiento del *Funclet* `__finally` (`FUN_1404cc676`)

> **[HECHO]** Al salir del rango `0x1400449A9..0x140044A9B` (ya sea por `__leave`
> normal o por excepción despachada por `[[__C_specific_handler]]`), `FUN_1404cc676`
> lee el marco de pila padre (`EstablisherFrame` en `RBP`) y ejecuta:

```c
void __finally_funclet(UCHAR AbnormalTermination, ULONG64 EstablisherFrame) {
    NDIS_STATUS Status = *(NDIS_STATUS *)(EstablisherFrame + 0x38);
    if (Status != NDIS_STATUS_SUCCESS) {
        ULONG ErrorCode  = *(ULONG *)(EstablisherFrame + 0x30);
        ULONG ErrorValue = *(ULONG *)(EstablisherFrame + 0x88);
        PWIFI_ADAPTER Adapter = *(PWIFI_ADAPTER *)(EstablisherFrame + 0x80);
        NdisWriteErrorLogEntry(Adapter->MiniportAdapterHandle, ErrorCode, 1, ErrorValue);
    }
}
```

---

## 3. Pseudocódigo Consolidado

```c
NDIS_STATUS __cdecl RtwInitializePciConfig(PWIFI_ADAPTER Adapter, PPCI_COMMON_CONFIG PciConfig)
{
    NDIS_STATUS Status     = 0xC0010006; // NDIS_STATUS_ADAPTER_NOT_FOUND
    ULONG       ErrorCode  = 0xC000138B;
    ULONG       ErrorValue = 0;

    __try {
        // 1. Verificar y habilitar Bus Mastering (bit 2 = 0x04 en PCI Command)
        USHORT PciCommand = PciConfig->Command;
        if ((PciCommand & 0x04) == 0) {
            PciCommand |= 0x04;
            if (NdisMSetBusData(Adapter->MiniportAdapterHandle, 0, 0x04, &PciCommand, 2) != 2) {
                ErrorValue = 0x102;
                __leave;
            }
            if (NdisMGetBusData(Adapter->MiniportAdapterHandle, 0, 0x04, &PciCommand, 2) != 2) {
                ErrorValue = 0x101;
                __leave;
            }
            if ((PciCommand & 0x04) == 0) {
                ErrorCode  = 0x80001396;
                ErrorValue = 0x201;
                __leave;
            }
        }

        // 2. Configurar CacheLineSize (offset 0x0C) a 8 DWORDs (32 bytes)
        if (RtwConfigurePciCacheLineSize(Adapter, PciConfig, 0x08, &ErrorCode, &ErrorValue) == 0) {
            // 3. Consultar soporte Clock Power Management (PCIe LinkControl + 1, bit 0)
            if (RtwQueryPcieClockPowerMgmt(Adapter, &ErrorCode, &ErrorValue, &Adapter->PcieClockPowerMgmtEnabled) == 0) {
                Status = 0; // NDIS_STATUS_SUCCESS
            }
        }
    }
    __finally {
        // Implementado inline en 0x140044A9B y como funclet en 0x1404CC676
        if (Status != 0) {
            NdisWriteErrorLogEntry(Adapter->MiniportAdapterHandle, ErrorCode, 1, ErrorValue);
        }
    }

    // 4. Localizar capacidad PCI Express (ID 0x10) y leer registro Link Control (+0x10)
    UCHAR CapOffset = PciConfig->Type0.CapabilitiesPtr;
    UCHAR CapId = 0, NextCapPtr = 0;
    while (CapOffset != 0) {
        if (NdisMGetBusData(Adapter->MiniportAdapterHandle, 0, CapOffset, &CapId, 2) != 2)
            break;
        if (CapId == 0x10)
            break;
        CapOffset = NextCapPtr;
    }

    if (CapId == 0x10) {
        Adapter->PcieCapabilityOffset = CapOffset;
        NdisMGetBusData(Adapter->MiniportAdapterHandle, 0, CapOffset + 0x10, &Adapter->PcieLinkControl, 1);
    }

    // 5. Activar bit 0x10 en registro propietario de Realtek (offset PCI 0x98)
    ULONG Reg98 = 0;
    NdisMGetBusData(Adapter->MiniportAdapterHandle, 0, 0x98, &Reg98, 1);
    Reg98 |= 0x10;
    NdisMSetBusData(Adapter->MiniportAdapterHandle, 0, 0x98, &Reg98, 1);

    return Status;
}
```

---

## 4. Funciones Vinculadas

### Llamada por (Caller directo)

| Función | Dirección | Relación | Documentada en |
| :--- | :--- | :--- | :--- |
| [[N6PciFindAdapter]] | `0x1400428A0` | Configura el bus PCIe tras identificar `DeviceID` | [[N6PciFindAdapter]] |

### Llama a (Callees directos y manejador SEH)

| Función | Dirección | Relación | Documentada en |
| :--- | :--- | :--- | :--- |
| `RtwConfigurePciCacheLineSize` | `0x140046434` | Ajusta `CacheLineSize` (`0x0C`) entre `8` y `16` DWORDs | [PENDIENTE] |
| `RtwQueryPcieClockPowerMgmt` | `0x140043350` | Lee bit 0 de `PCIe LinkControl + 1` (`CLKREQ#`) | [PENDIENTE] |
| [[__C_specific_handler]] | `0x14007BD57` (Thunk) | Despachador SEH enlazado vía `.pdata` / `.xdata` para el bloque `__finally` | [[__C_specific_handler]] |
