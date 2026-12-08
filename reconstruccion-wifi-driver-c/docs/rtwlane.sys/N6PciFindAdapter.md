---
tags:
  - driver
  - realtek
  - pci
  - hardware
  - wdi
  - wifi
aliases:
  - N6PciFindAdapter
  - sub_1400428A0
  - Detector de Hardware PCI
status: complete
confidence: high
---
# N6PciFindAdapter

Rutina de detección e identificación del adaptador Wi-Fi PCI Express de Realtek
(`0x1400428A0`). Lee el espacio de configuración PCI (`_PCI_COMMON_CONFIG`),
identifica el modelo exacto del chip entre 16 familias Realtek mediante su
`DeviceID`, inicializa el bus PCIe (`[[RtwInitializePciConfig]]`), asigna y
mapea los recursos físicos BAR/IRQ (`[[RtwParseAndAssignHardwareResources]]`) e
inicializa la tabla HAL validando la revisión del silicio (`ExpectedRevisionId`).

> **Estructura del análisis:**
> - **Punto de unión:** Invocada directamente desde `[[WdiAllocateAdapter]]` (`0x1400563A8`) tras crear el dispositivo WDF.
> - Enlaza hacia `[[RtwInitializePciConfig]]`, única función del driver protegida con SEH (`[[__C_specific_handler]]`).

---

## 1. Firma y Convención

```c
NDIS_STATUS __cdecl N6PciFindAdapter(
    PWIFI_ADAPTER        Adapter,         // rcx
    PNDIS_RESOURCE_LIST  ResourceList,    // rdx (SavedWdiContext + 0x08)
    ULONG               *OutErrorCode,    // r8  → out
    int                 *OutErrorValue    // r9  → out
);
```

Convención estándar de Microsoft x64 (`__fastcall` en el ABI de 64 bits).

| Parámetro | Registro | Rol |
| :--- | :--- | :--- |
| `Adapter` | `RCX` | Puntero a la estructura principal del adaptador (`0x81B690` bytes) |
| `ResourceList` | `RDX` | Lista `CM_PARTIAL_RESOURCE_LIST` con los recursos físicos BAR e interrupciones asignados por Windows |
| `OutErrorCode` | `R8` | Salida: código de error NTSTATUS/NDIS registrado en el Visor de Eventos (`0xC000138B`, etc.) |
| `OutErrorValue` | `R9` | Salida: subcódigo de diagnóstico interno (`0x101`, `0x103`, etc.) |

**Retorna:** `0` (`NDIS_STATUS_SUCCESS`) o `0xC0010006` (`NDIS_STATUS_ADAPTER_NOT_FOUND`).  
**Llamado por:** `[[WdiAllocateAdapter]]` en `0x1400563A8`.

---

## 2. Mapa de Control de Flujo

```mermaid
flowchart TD
    Start(["<b>N6PciFindAdapter</b><br/>Adapter, ResourceList, &ErrCode, &ErrVal"])
    Start --> Log4E["<b>LogNamedEvent(0x4E)</b><br/>'N6PciFindAdapter'"]
    Log4E --> GetBus["<b>NdisMGetBusData</b><br/>(MiniportHandle, 0, 0, &PciConfig, 0x40)"]
    GetBus --> ReadOK{"Bytes leídos == 0x40?"}

    ReadOK -->|"NO"| ErrRead["*OutErrorCode = 0xC000138B<br/>*OutErrorValue = 0x101<br/>return 0xC0010006"]

    ReadOK -->|"SÍ"| ChipDetect["<b>Switch PciConfig.DeviceID</b><br/>Asigna HardwareChipType (+0xE90)<br/>Guarda VendorID, DeviceID, SubIDs (+0x50..+0x58)"]
    ChipDetect --> PciInit["<b>[[RtwInitializePciConfig]]</b><br/>(Adapter, &PciConfig)<br/><i>⚠️ Protegido con __try / __finally</i>"]
    PciInit --> PciInitOK{"Status == 0?"}
    PciInitOK -->|"FAIL"| Log5D["<b>LogEventNoName(0x5D)</b><br/>return Status"]

    PciInitOK -->|"OK"| SaveBar["Guarda BAR0, BAR1, IRQ, Command<br/>en HalData (+0x18E0..+0x18EA)"]
    SaveBar --> ParseRes["<b>[[RtwParseAndAssignHardwareResources]]</b><br/>(Adapter, ResourceList, &ErrCode, &ErrVal)"]
    ParseRes --> ResOK{"Status == 0?"}
    ResOK -->|"FAIL"| Log62["<b>LogEventNoName(0x62)</b><br/>return Status"]

    ResOK -->|"OK"| HalInit["<b>FUN_140048c90(Adapter)</b><br/>Inicializa tabla HAL del chip<br/><b>ExpectedRevisionId(Adapter)</b><br/>Consulta RevisionID esperada"]
    HalInit --> RevCheck{"Adapter->PciRevisionID<br/>== ExpectedRevision?"}
    RevCheck -->|"NO"| ErrRev["*OutErrorCode = 0xC000138B<br/>*OutErrorValue = 0x103<br/>return 0xC0010006"]
    RevCheck -->|"SÍ"| Success(["<b>LogNamedEvent(0x63)</b><br/>'N6PciFindAdapter'<br/>return 0 (SUCCESS)"])

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style Success fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
    style PciInit fill:#fff9c4,stroke:#f9a825,stroke-width:2px,color:#000
    style ErrRead fill:#ffcdd2,stroke:#c62828,color:#000
    style ErrRev fill:#ffcdd2,stroke:#c62828,color:#000
    style Log5D fill:#ffcdd2,stroke:#c62828,color:#000
    style Log62 fill:#ffcdd2,stroke:#c62828,color:#000
```

---

## 3. Tabla de Identificación de Chips Realtek (`DeviceID` -> `HardwareChipType`)

> **[HECHO]** El driver mapea el `DeviceID` PCI (16 bits en `PCI_COMMON_CONFIG + 0x02`) a un código interno de arquitectura en `Adapter + 0xE90`:

| `DeviceID` PCI | Familia / Chip Comercial Realtek | `HardwareChipType` (`+0xE90`) | Tag ETW |
| :--- | :--- | :--- | :--- |
| `0x8723` | **RTL8723AE** | `0x08` | `0x4F` |
| `0x8191` / `0x8176`–`0x8178` | **RTL8192CE / RTL8188CE** | `0x04` | — |
| `0x8193` / `0x002B` | **RTL8192DE** | `0x06` | `0x50` |
| `0x8179` | **RTL8188EE** | `0x0E` | — |
| `0x8812` | **RTL8812AE** (Wi-Fi 5 AC) | `0x17` | `0x51` |
| `0x8821` | **RTL8821AE** (Wi-Fi 5 AC) | `0x1A` | `0x52` |
| `0x818B` | **RTL8192EE** | `0x11` | `0x53` |
| `0xF192` | **RTL8192FE** | `0x33` | `0x54` |
| `0x8813` | **RTL8814AE** | `0x14` | `0x55` |
| `0xB723` / `0x8753` | **RTL8723BE** | `0x0B` | `0x56` |
| `0xB821` / `0xC821` | **RTL8821CE** | `0x2C` | `0x57` |
| `0xB814` | **RTL8814BE** | `0x2F` | `0x58` |
| `0xB822` | **RTL8822BE** | `0x20` | `0x59` |
| `0xC822` | **RTL8822CE** | `0x36` | `0x5A` |
| `0xD723` | **RTL8723DE** | `0x29` | `0x5B` |
| *Default (otros)* | Chips modernos (ej. **RTL8852AE / Wi-Fi 6**) | `0x39` (57 dec) | `0x5C` |

---

## 4. Campos Actualizados en Estructuras del Adaptador

```c
// Campos PCI en _WIFI_ADAPTER (+0x50 .. +0x5E y +0xE90)
USHORT  PciVendorID;                // +0x0050 (0x10EC = Realtek)
USHORT  PciDeviceID;                // +0x0052
UCHAR   PciRevisionID;              // +0x0054 (corte de silicio A/B/C-cut)
UCHAR   Pad_55;                     // +0x0055
USHORT  PciSubVendorID;             // +0x0056 (OEM)
USHORT  PciSubSystemID;             // +0x0058 (Modelo OEM)
UCHAR   Pad_5A;                     // +0x005A
UCHAR   PcieClockPowerMgmtEnabled;  // +0x005B (CLKREQ# bit 0 de LinkControl+1)
UCHAR   PcieCapabilityOffset;       // +0x005C (offset de capacidad PCIe 0x10)
UCHAR   Pad_5D;                     // +0x005D
UCHAR   PcieLinkControl;            // +0x005E (byte bajo de LinkControl)
// ...
USHORT  HardwareChipType;           // +0x0E90 (código interno 0x04..0x39)

// Campos PCI crudos en HalData (WIFI_ADAPTER_SUB_648, tamaño total 0x2768)
ULONG   PciBar0;                    // +0x18E0 (BaseAddresses[0])
ULONG   PciBar1;                    // +0x18E4 (BaseAddresses[1] - MMIO)
UCHAR   PciInterruptLine;           // +0x18E8 (InterruptLine)
UCHAR   Unknown_18E9;               // +0x18E9
USHORT  PciCommand;                 // +0x18EA (Command)
```

---

## 5. Pseudocódigo Consolidado

```c
NDIS_STATUS __cdecl N6PciFindAdapter(
    PWIFI_ADAPTER        Adapter,
    PNDIS_RESOURCE_LIST  ResourceList,
    ULONG               *OutErrorCode,
    int                 *OutErrorValue)
{
    PWIFI_ADAPTER_SUB_648 HalData = Adapter->HalData;
    _PCI_COMMON_CONFIG    PciConfig;

    LogNamedEvent(g_TraceProvider->ContextPtr, 0x4E, &g_LogContext, "N6PciFindAdapter");

    // 1. Leer 64 bytes del espacio de configuración PCI
    if (NdisMGetBusData(Adapter->MiniportAdapterHandle, 0, 0, &PciConfig, 0x40) != 0x40) {
        *OutErrorCode  = 0xC000138B;
        *OutErrorValue = 0x101;
        return 0xC0010006; // NDIS_STATUS_ADAPTER_NOT_FOUND
    }

    // 2. Mapear PCI DeviceID -> código interno de chip (Adapter + 0xE90)
    switch (PciConfig.DeviceID) {
        case 0x8723: Adapter->HardwareChipType = 0x08; break; // RTL8723AE
        case 0x8191:
        case 0x8176:
        case 0x8177:
        case 0x8178: Adapter->HardwareChipType = 0x04; break; // RTL8192CE / RTL8188CE
        case 0x8193:
        case 0x002B: Adapter->HardwareChipType = 0x06; break; // RTL8192DE
        case 0x8179: Adapter->HardwareChipType = 0x0E; break; // RTL8188EE
        case 0x8812: Adapter->HardwareChipType = 0x17; break; // RTL8812AE
        case 0x8821: Adapter->HardwareChipType = 0x1A; break; // RTL8821AE
        case 0x818B: Adapter->HardwareChipType = 0x11; break; // RTL8192EE
        case 0xF192: Adapter->HardwareChipType = 0x33; break; // RTL8192FE
        case 0x8813: Adapter->HardwareChipType = 0x14; break; // RTL8814AE
        case 0xB723:
        case 0x8753: Adapter->HardwareChipType = 0x0B; break; // RTL8723BE
        case 0xB821:
        case 0xC821: Adapter->HardwareChipType = 0x2C; break; // RTL8821CE
        case 0xB814: Adapter->HardwareChipType = 0x2F; break; // RTL8814BE
        case 0xB822: Adapter->HardwareChipType = 0x20; break; // RTL8822BE
        case 0xC822: Adapter->HardwareChipType = 0x36; break; // RTL8822CE
        case 0xD723: Adapter->HardwareChipType = 0x29; break; // RTL8723DE
        default:     Adapter->HardwareChipType = 0x39; break; // Chips modernos (ej. RTL8852AE)
    }

    // 3. Almacenar identificadores PCI y OEM en Adapter
    Adapter->PciVendorID    = PciConfig.VendorID;
    Adapter->PciDeviceID    = PciConfig.DeviceID;
    Adapter->PciRevisionID  = PciConfig.RevisionID;
    Adapter->PciSubVendorID = PciConfig.Type0.SubVendorID;
    Adapter->PciSubSystemID = PciConfig.Type0.SubSystemID;

    // 4. Configurar Bus Mastering, CacheLineSize y Clock Power Management (__try / __finally)
    NDIS_STATUS Status = RtwInitializePciConfig(Adapter, &PciConfig);
    if (Status != 0) {
        LogEventNoName(g_TraceProvider->ContextPtr, 0x5D, &g_LogContext, Status);
        return Status;
    }

    // 5. Respaldar BARs, IRQ y Command en HalData (+0x18E0..+0x18EA)
    HalData->PciBar0          = PciConfig.Type0.BaseAddresses[0];
    HalData->PciBar1          = PciConfig.Type0.BaseAddresses[1];
    HalData->PciInterruptLine = PciConfig.Type0.InterruptLine;
    HalData->PciCommand       = PciConfig.Command;


// 6. Mapear recursos traducidos de Windows (Port, Interrupt, MMIO Memory)  
Status = RtwParseAndAssignHardwareResources(Adapter, ResourceList, OutErrorCode, OutErrorValue);  
if (Status != 0) {  
LogEventNoName(g_TraceProvider->ContextPtr, 0x62, &g_LogContext, Status);  
return Status;  
}

// 7. Inicializar vtable HAL y validar corte de silicio (RevisionID)  
FUN_140048c90(Adapter);  
if (Adapter->PciRevisionID != ExpectedRevisionId(Adapter)) {  
*OutErrorCode = 0xC000138B;  
*OutErrorValue = 0x103;  
return 0xC0010006;  
}

LogNamedEvent(g_TraceProvider->ContextPtr, 0x63, &g_LogContext, "N6PciFindAdapter");  
return 0;  
}  
```

---

6. Tabla de Eventos ETW / WPP

|Tag|Hex|Función|Nivel `TipoBus`|Contexto|
|---|---|---|---|---|
|`78`|`0x4E`|`LogNamedEvent`|`> 3`|Entrada en `"N6PciFindAdapter"`|
|`79`..`92`|`0x4F`..`0x5C`|`LogEventDword` / `LogRich`|`> 3`|Identificación del `DeviceID`, `VendorID` y `RevisionID` detectados|
|`93`|`0x5D`|`LogEventNoName`|`> 1`|Error en `[[RtwInitializePciConfig]]`|
|`94`..`97`|`0x5E`..`0x61`|`LogEventNoName`|`> 3`|Registro de `BAR0`, `BAR1`, `InterruptLine` y `Command` (`Flags & 1`)|
|`98`|`0x62`|`LogEventNoName`|`> 1`|Error en `[[RtwParseAndAssignHardwareResources]]`|
|`99`|`0x63`|`LogNamedEvent`|`> 3`|Salida exitosa de `"N6PciFindAdapter"`|

---

7. Hallazgos

|#|Hallazgo|Tipo|Detalle|
|---|---|---|---|
|1|`(DeviceID + 0x47df & 0xefff) == 0`|**Optimización MSVC**|Comprueba simultáneamente los IDs `0xB821` y `0xC821` (ambos variantes de **RTL8821CE**) en una sola operación aritmética|
|2|Código por defecto `0x39` (57)|**Extensibilidad**|Cualquier `DeviceID` nuevo no contemplado en el `switch` recibe `HardwareChipType = 0x39` y es validado posteriormente en `[[WdiAllocateAdapter]]` (`FUN_140199404`)|
|3|Doble validación de silicio|**Control de Hardware**|Verifica que `PciRevisionID` (`+0x54`) coincida con el esperado por `ExpectedRevisionId` (`0x1401A2550`) antes de permitir escribir en registros MMIO|

---

8. Contexto de Ejecución

|Propiedad|Valor|
|---|---|
|Módulo origen|`rtwlane.sys` (`0x1400428A0`, entrada `.pdata` en `0x140AB4770`)|
|IRQL|`PASSIVE_LEVEL` (durante la inicialización PnP de `[[WdiAllocateAdapter]]`)|
|Dependencias NDIS|`NdisMGetBusData` (lectura del espacio de configuración PCI)|

---

9. Funciones Vinculadas

Llamada por (Caller directo)

|Función|Dirección|Relación|Documentada en|
|---|---|---|---|
|[[WdiAllocateAdapter]]|`0x1400563A8`|Invoca tras `WdfDeviceCreate` y `FUN_140045424` para detectar y mapear el hardware PCI|[[WdiAllocateAdapter]]|

Llama a (Callees directos)

|Función|Dirección|Relación|Documentada en|
|---|---|---|---|
|[[RtwInitializePciConfig]]|`0x140044978`|Habilita _Bus Mastering_, `CacheLineSize` y _Clock Power Mgmt_ (usa SEH)|[[RtwInitializePciConfig]]|
|[[RtwParseAndAssignHardwareResources]]|`0x1400426A0`|Mapea descriptores `Port`, `Interrupt` y `Memory` de `ResourceList` vía `[[RtwMapSingleResourceDescriptor]]`|[PENDIENTE]|
|`FUN_140048c90`|`0x140048C90`|Inicializa tabla de punteros HAL según `HardwareChipType`|[PENDIENTE]|
|`ExpectedRevisionId`|`0x1401A2550`|Devuelve `RevisionID` de silicio esperada para el chip|[PENDIENTE]|

---

_Última actualización: análisis completo basado en desensamblado binario x64 (`rtwlane.sys` en Ghidra 12.1.4). Todas las afirmaciones marcadas `[HECHO]` están verificadas contra el código máquina.
