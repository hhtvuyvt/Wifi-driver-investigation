# InitDmaScatterGather (FUN_14004416C)

Inicializa el soporte DMA scatter-gather del adaptador WiFi. Registra el handler de procesamiento de listas scatter-gather y configura los recursos DMA necesarios para el rendimiento de TX/RX de paquetes.

> **[HECHO]** Esta función es llamada durante la apertura del adaptador (`WdiOpenAdapter` → worker `WdiOpenAdapterWorker`). Es esencial para el rendimiento del driver.

---

## 1. Firma y Convención

```c
NTSTATUS __fastcall InitDmaScatterGather(
    WIFI_ADAPTER *adapter,        // rcx
    PULONG outErrorCode,          // rdx (código de error en caso de fallo)
    PULONG outErrorDetail         // r8 (detalle del error)
);
```

**Retorna:** `0` (STATUS_SUCCESS) o NTSTATUS de error.
**Llamado por:** Worker de `WdiOpenAdapter` (`WdiOpenAdapterWorker`).

---

## 2. Mapa de Control de Flujo

```mermaid
flowchart TD
    Start(["<b>InitDmaScatterGather</b><br/>(adapter, outErrorCode, outErrorDetail)"])
    Start --> Config["<b>Configurar NDIS_SG_DMA_DESCRIPTION</b><br/>Header: Type=0x83, Size=0x28, Revision=0x01<br/>MaximumPhysicalMapping=0x92A<br/>ProcessSGListHandler=FUN_1400452D0<br/>Flags=adapter->DmaConfigFlag"]
    Config --> Register["<b>NdisMRegisterScatterGatherDma</b><br/>(MiniportAdapterHandle, &sgDmaDesc, &adapter->DmaContext)"]
    Register --> OK{"status == 0?"}
    OK -->|"NO"| Error["*outErrorCode = 0xC0001389<br/>*outErrorDetail = 0x109<br/>return error"]
    OK -->|"SÍ"| Success["adapter->DmaScatterGatherListSize = sgDmaDesc.ScatterGatherListSize<br/>FUN_1400407D8(adapter)<br/>NdisInitializeEvent(&adapter->DmaEvent)<br/>return status"]
    
    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style Success fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
    style Error fill:#ffcdd2,stroke:#c62828,stroke-width:2px,color:#000
```

---

## 3. Pseudocódigo Consolidado

```c
NTSTATUS InitDmaScatterGather(
    WIFI_ADAPTER *adapter,
    PULONG outErrorCode,
    PULONG outErrorDetail)
{
    NDIS_SG_DMA_DESCRIPTION sgDmaDesc = {0};
    NTSTATUS status;
    
    // Configurar descriptor DMA
    sgDmaDesc.Header.Type = 0x83;
    sgDmaDesc.Header.Revision = 0x01;
    sgDmaDesc.Header.Size = 0x28;
    sgDmaDesc.MaximumPhysicalMapping = 0x92A;
    sgDmaDesc.ProcessSGListHandler = MiniportProcessSGList;  // FUN_1400452D0
    sgDmaDesc.Flags = (adapter->DmaConfigFlag != 0);
    
    // Registrar DMA scatter-gather
    status = NdisMRegisterScatterGatherDma(
        adapter->MiniportAdapterHandle,
        &sgDmaDesc,
        &adapter->DmaContext);
    
    if (status == 0) {
        adapter->DmaScatterGatherListSize = sgDmaDesc.ScatterGatherListSize;
        status = FUN_1400407D8(adapter);  // Init adicional DMA
        NdisInitializeEvent(&adapter->DmaEvent);
    }
    else {
        *outErrorCode = 0xC0001389;      // STATUS_DMA_ALLOC_FAILED
        *outErrorDetail = 0x109;
    }
    
    return status;
}
```

---

## 4. Hallazgos

| # | Hallazgo | Tipo | Detalle |
|---|----------|------|---------|
| 1 | **DMA scatter-gather** | Arquitectura | Soporte para buffers de memoria no contigua (mejor rendimiento TX/RX) |
| 2 | **Error 0xC0001389** | NDIS | `STATUS_DMA_ALLOC_FAILED` — fallo en asignación de recursos DMA |
| 3 | **Handler ProcessSGList** | Callback | `FUN_1400452D0` procesa las listas scatter-gather cuando DMA está listo |
| 4 | **Flag DmaConfigFlag** | Configuración | `adapter + 0x40C` indica soporte para direcciones 64-bit |
| 5 | **Evento de sincronización** | Sincronización | `adapter + 0x330` es un evento NDIS para coordinación DMA |

---

## 5. Nuevos Offsets Descubiertos

| Offset | Nombre | Tipo | Descripción |
|--------|--------|------|-------------|
| `+0x40C` | `DmaConfigFlag` | `BOOLEAN` | Flag de configuración DMA (64-bit addresses) |
| `+0x318` | `DmaScatterGatherListSize` | `ULONG` | Tamaño de lista SG retornado por NDIS |
| `+0x330` | `DmaEvent` | `NDIS_EVENT` | Evento de sincronización DMA |

---

## 6. Funciones Vinculadas

### Llamada por
| Función              | Dirección       | Documentada en           |
| -------------------- | --------------- | ------------------------ |
| WdiOpenAdapterWorker | `FUN_1400579A4` | [[WdiOpenAdapterWorker]] |

### Llama a
| Función | Dirección | Propósito |
|---------|-----------|-----------|
| `NdisMRegisterScatterGatherDma` | IAT → ndis.sys | Registra soporte DMA scatter-gather |
| `FUN_1400452D0` | `sub_1400452D0` | Handler de procesamiento de listas SG |
| `FUN_1400407D8` | `sub_1400407D8` | Init adicional DMA |
| `NdisInitializeEvent` | IAT → ndis.sys | Inicializa evento de sincronización |

---

*Última actualización: análisis basado en pseudocódigo de Ghidra 12.1.4.*
