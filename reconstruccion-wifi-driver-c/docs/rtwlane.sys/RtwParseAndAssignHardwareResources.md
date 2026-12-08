---
tags:
  - driver
  - realtek
  - pci
  - hardware
  - resources
  - mmio
  - wifi
aliases:
  - RtwParseAndAssignHardwareResources
  - sub_1400426A0
  - Asignador de Recursos PCI
status: complete
confidence: high
---
# RtwParseAndAssignHardwareResources

Rutina de iteración y validación de recursos físicos asignados por el gestor Plug and Play de Windows (`0x1400426A0`). Recorre el arreglo `CM_PARTIAL_RESOURCE_DESCRIPTOR` dentro de `NDIS_RESOURCE_LIST`, delega el mapeo individual de cada descriptor en `[[RtwMapSingleResourceDescriptor]]` y exige que el adaptador Wi-Fi haya recibido obligatoriamente los **tres tipos de recursos esenciales**: Puertos de E/S (`CmResourceTypePort`), Interrupción (`CmResourceTypeInterrupt`) y Memoria mapeada MMIO (`CmResourceTypeMemory`).

> **Estructura del análisis:**
> - Invocada desde `[[N6PciFindAdapter]]` (`0x1400428A0`) tras configurar el espacio de configuración PCIe en `[[RtwInitializePciConfig]]`.
> - Delega el mapeo virtual en `[[RtwMapSingleResourceDescriptor]]` (`0x140041D2C`).

---

## 1. Firma y Convención

```c
NDIS_STATUS __cdecl RtwParseAndAssignHardwareResources(
    PWIFI_ADAPTER        Adapter,         // rcx
    PNDIS_RESOURCE_LIST  ResourceList,    // rdx
    ULONG               *OutErrorCode,    // r8  → out
    int                 *OutErrorValue    // r9  → out
);
```

Convención estándar de Microsoft x64 (`__fastcall` en el ABI de 64 bits).

| Parámetro | Registro | Rol |
| :--- | :--- | :--- |
| `Adapter` | `RCX` | Puntero a la estructura principal del adaptador (`0x81B690` bytes) |
| `ResourceList` | `RDX` | Lista `CM_PARTIAL_RESOURCE_LIST` con los recursos traducidos asignados por el sistema |
| `OutErrorCode` | `R8` | Salida: código de evento NTSTATUS (`0xC0001388` si falta algún recurso obligatorio) |
| `OutErrorValue` | `R9` | Salida: subcódigo exacto que identifica qué recurso falló (`0x603`, `0x604` o `0x605`) |

**Retorna:** `0` (`NDIS_STATUS_SUCCESS`) o `0xC001001E` (`NDIS_STATUS_RESOURCE_CONFLICT`, `-0x3FFEFFE2`).  
**Llamado por:** `[[N6PciFindAdapter]]`.

---

## 2. Mapa de Control de Flujo

```mermaid
flowchart TD
    Start(["<b>RtwParseAndAssignHardwareResources</b><br/>Adapter, ResourceList, &ErrCode, &ErrVal"])
    Start --> InitFlags["HasIoPort = false<br/>HasInterrupt = false<br/>HasMemory = false<br/>Index = 0"]
    InitFlags --> CountCheck{"ResourceList->Count == 0?"}

    CountCheck -->|"SÍ (Lista vacía)"| FailResources
    CountCheck -->|"NO"| LoopMap["<b>[[RtwMapSingleResourceDescriptor]]</b><br/>(Adapter, &PartialDescriptors[Index])"]

    LoopMap --> StatusCheck{"Status == 0?"}
    StatusCheck -->|"SÍ (Mapeado OK)"| TypeSwitch{"PartialDescriptors[Index].Type?"}
    TypeSwitch -->|"1 (Port)"| SetPort["HasIoPort = true"] --> NextIter
    TypeSwitch -->|"2 (Interrupt)"| SetInt["HasInterrupt = true"] --> NextIter
    TypeSwitch -->|"3 (Memory MMIO)"| SetMem["HasMemory = true"] --> NextIter
    TypeSwitch -->|"Otro"| NextIter

    StatusCheck -->|"NO"| ConflictCheck{"Status == 0x10003?<br/><i>(BAR auxiliar ignorado)</i>"}
    ConflictCheck -->|"SÍ (Ignorar)"| NextIter
    ConflictCheck -->|"NO (Error fatal)"| ValidateAll

    NextIter["Index++"] --> LoopCond{"Index < ResourceList->Count?"}
    LoopCond -->|"SÍ"| LoopMap
    LoopCond -->|"NO"| ValidateAll{"HasIoPort &&<br/>HasInterrupt &&<br/>HasMemory?"}

    ValidateAll -->|"SÍ (Los 3 presentes)"| Success(["<b>return Status (0)</b><br/><i>NDIS_STATUS_SUCCESS</i>"])

    ValidateAll -->|"NO (Falta alguno)"| FailResources["*OutErrorCode = 0xC0001388<br/><b>Diagnóstico OutErrorValue:</b><br/>• !HasIoPort → 0x603<br/>• !HasInterrupt → 0x604<br/>• !HasMemory → 0x605"]
    FailResources --> RetErr(["<b>return 0xC001001E</b><br/><i>NDIS_STATUS_RESOURCE_CONFLICT</i>"])

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style Success fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
    style LoopMap fill:#fff9c4,stroke:#f9a825,stroke-width:2px,color:#000
    style FailResources fill:#ffcdd2,stroke:#c62828,color:#000
    style RetErr fill:#ffcdd2,stroke:#c62828,color:#000
```

---

## 3. Tabla de Códigos de Diagnóstico (`OutErrorValue`)

> **[HECHO]** Cuando falta alguno de los tres recursos físicos obligatorios, la expresión `*OutErrorValue = HasInterruptResource + 0x604;` (evaluada solo si `HasIoPortResource == true`) codifica de forma compacta exactamente qué recurso no fue asignado:

| Condición de fallo | `*OutErrorCode` | `*OutErrorValue` | Valor de retorno | Significado |
| :--- | :--- | :--- | :--- | :--- |
| `HasIoPortResource == false` | `0xC0001388` | **`0x603`** | `0xC001001E` | No se asignó o falló el mapeo del rango de puertos de E/S (`CmResourceTypePort = 1`) |
| `HasIoPort == true && HasInterrupt == false` | `0xC0001388` | **`0x604`** (`0 + 0x604`) | `0xC001001E` | Faltó el descriptor de interrupción (`CmResourceTypeInterrupt = 2`) |
| `HasIoPort == true && HasInterrupt == true && HasMemory == false` | `0xC0001388` | **`0x605`** (`1 + 0x604`) | `0xC001001E` | No se asignó o falló el mapeo de memoria MMIO (`CmResourceTypeMemory = 3`) |

---

## 4. Pseudocódigo Consolidado

```c
NDIS_STATUS __cdecl RtwParseAndAssignHardwareResources(
    PWIFI_ADAPTER        Adapter,
    PNDIS_RESOURCE_LIST  ResourceList,
    ULONG               *OutErrorCode,
    int                 *OutErrorValue)
{
    bool HasIoPortResource    = false;
    bool HasInterruptResource = false;
    bool HasMemoryResource    = false;
    NDIS_STATUS Status        = 0;

    if (ResourceList->Count != 0) {
        for (ULONG Index = 0; Index < ResourceList->Count; Index++) {
            Status = RtwMapSingleResourceDescriptor(
                Adapter,
                &ResourceList->PartialDescriptors[Index]);

            if (Status == 0) {
                UCHAR ResourceType = ResourceList->PartialDescriptors[Index].Type;
                if (ResourceType == CmResourceTypePort) {              // 0x01
                    HasIoPortResource = true;
                }
                else if (ResourceType == CmResourceTypeInterrupt) {    // 0x02
                    HasInterruptResource = true;
                }
                else if (ResourceType == CmResourceTypeMemory) {       // 0x03
                    HasMemoryResource = true;
                }
            }
            else if (Status != 0x10003) {
                // 0x10003 = BAR secundario/auxiliar ignorado; cualquier otro código aborta
                break;
            }
        }

        if (HasIoPortResource && HasInterruptResource && HasMemoryResource) {
            return Status; // 0 (NDIS_STATUS_SUCCESS)
        }
    }

    *OutErrorCode  = 0xC0001388;
    *OutErrorValue = HasIoPortResource ? (HasInterruptResource + 0x604) : 0x603;
    return 0xC001001E; // NDIS_STATUS_RESOURCE_CONFLICT (-0x3FFEFFE2)
}
```

---

## 5. Hallazgos

| # | Hallazgo | Tipo | Detalle |
| :--- | :--- | :--- | :--- |
| 1 | Tolerancia selectiva a `0x10003` | **Diseño PCIe** | Si `[[RtwMapSingleResourceDescriptor]]` devuelve `0x10003` (indicando que una región de memoria BAR supera el tamaño esperado del espacio de registros y corresponde a tablas auxiliares como MSI-X), el bucle no aborta y continúa procesando el resto de descriptores |
| 2 | Exigencia estricta de 3 recursos (`Port + IRQ + MMIO`) | **Arquitectura Hardware** | Aunque en PCIe moderno los registros se acceden vía MMIO (`Adapter->MmioBaseAddress` en `+0x98`), el driver exige la presencia simultánea del BAR de puertos E/S (`+0x78`), IRQ (`+0xA0`) y MMIO (`+0x98`) |
| 3 | Codificación aritmética de errores (`0x603..0x605`) | **Optimización MSVC** | Usa `HasInterruptResource + 0x604` aprovechando que en C un `bool` `false`/`true` vale `0`/`1` para distinguir sin ramas adicionales entre fallo de interrupción (`0x604`) y fallo de memoria (`0x605`) |

---

## 6. Contexto de Ejecución

| Propiedad | Valor |
| :--- | :--- |
| Módulo origen | `rtwlane.sys` (`0x1400426A0`) |
| IRQL | `PASSIVE_LEVEL` (durante `MiniportInitializeEx` / `[[WdiAllocateAdapter]]`) |
| Estructuras tocadas | Lee `NDIS_RESOURCE_LIST` (`CM_PARTIAL_RESOURCE_LIST`); delega escritura en `WIFI_ADAPTER` (`+0x78..+0xA3`) a `[[RtwMapSingleResourceDescriptor]]` |

---

## 7. Funciones Vinculadas

### Llamada por (Caller directo)

| Función | Dirección | Relación | Documentada en |
| :--- | :--- | :--- | :--- |
| [[N6PciFindAdapter]] | `0x1400428A0` | Invoca tras `[[RtwInitializePciConfig]]` para asignar recursos físicos del bus | [[N6PciFindAdapter]] |

### Llama a (Callee directo)

| Función | Dirección | Relación | Documentada en |
| :--- | :--- | :--- | :--- |
| [[RtwMapSingleResourceDescriptor]] | `0x140041D2C` | Mapea cada descriptor (`NdisMRegisterIoPortRange` / `NdisMMapIoSpace`) en `Adapter` | [PENDIENTE] |

---

*Última actualización: análisis completo basado en desensamblado binario x64 (`rtwlane.sys` en Ghidra 12.1.4). Todas las afirmaciones marcadas `[HECHO]` están verificadas contra el código máquina.*
