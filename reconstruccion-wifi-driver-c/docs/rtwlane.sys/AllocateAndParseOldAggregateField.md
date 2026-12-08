---
tags:
  - driver
  - realtek
  - wdi
  - tlv
  - parser
  - stack
  - wdk-lib
  - wifi
aliases:
  - AllocateAndParseOldAggregateField
  - WDI_TLV::PARSER::AllocateAndParseOldAggregateField
  - Decodificador de Campos Agregados TLV WDI
status: complete
confidence: high
---
# AllocateAndParseOldAggregateField

Rutina de la biblioteca estática del WDK de Microsoft (`WdiTlvGeneratorParser.lib`,
compilada con Visual Studio 2019 Release) enlazada dentro de `rtwlane.sys` (`0x140082A30`).
Es la contraparte simétrica de `[[AllocateAndGenerateOldContainer]]`: decodifica
mensajes binarios **TLV (*Type-Length-Value*)** entrantes enviados por Windows
(`wdiwifi.sys` / `ndis.sys`), reserva dinámicamente en pila una estructura
intermedia mediante `_alloca()` (`[[__chkstk]]`), convierte los datos hacia las
estructuras C nativas de Realtek y actualiza el mapa de bits de campos opcionales.

> **Estructura del análisis:**
> - Este documento cubre `WDI_TLV::PARSER::AllocateAndParseOldAggregateField` (`0x140082A30`).
> - Junto con `[[AllocateAndGenerateOldContainer]]`, son las **únicas dos funciones** en todo `rtwlane.sys` que invocan al thunk `[[__chkstk]]` (`0x140484CA6`).

---

## 1. Firma y Convención

```c
int __cdecl WDI_TLV::PARSER::AllocateAndParseOldAggregateField(
    unsigned long                          TlvBufferLength,    // ecx (param_1)
    unsigned char const                   *TlvBuffer,          // rdx (param_2)
    struct WDI_TLV::_MESSAGE_OR_TLV_ID     MessageOrTlvId,     // r8d (param_3)
    struct WDI_TLV::_CONTAINER_REF_INFO const &ContainerRef,   // r9  (param_4)
    struct WDI_TLV::_CONTAINER_REF_INFO const *ParentAggRef,   // stack (param_5)
    struct _TLV_CONTEXT const             *TlvContext,         // stack (param_6)
    unsigned __int64                       OptionalBitmapSize, // stack (param_7)
    void                                  *OutTargetStruct     // stack (param_8)
);
```

Convención estándar de Microsoft x64 (`__fastcall` en el ABI de 64 bits). Retorna `0` (`NDIS_STATUS_SUCCESS`) en caso de éxito o un `NDIS_STATUS` negativo (`< 0`, como `0xC0010016` = `NDIS_STATUS_INVALID_LENGTH`) si el mensaje TLV está malformado o truncado.

| Parámetro | Ubicación | Rol en la decodificación TLV |
| :--- | :--- | :--- |
| `TlvBufferLength` | `RCX` (`ulong`) | Longitud en bytes del flujo TLV entrante |
| `TlvBuffer` | `RDX` (`uchar *`) | Búfer binario TLV crudo recibido desde el sistema operativo |
| `MessageOrTlvId` | `R8` (`uint`) | Identificador del mensaje WDI o TLV raíz esperado |
| `ContainerRef` | `R9` (`_CONTAINER_REF_INFO *`) | Descriptor de metadatos del contenedor TLV a decodificar |
| `ParentAggRef` | `Stack[+0x28]` (`_CONTAINER_REF_INFO *`) | Descriptor del contenedor padre (`NULL` si es campo raíz) |
| `TlvContext` | `Stack[+0x30]` (`_TLV_CONTEXT *`) | Contexto de asignación y versión WDI |
| `OptionalBitmapSize` | `Stack[+0x38]` (`ulonglong`) | Tamaño máximo en bytes del bitmask de presencia de campos opcionales |
| `OutTargetStruct` | `Stack[+0x40]` (`void *`) | Estructura C destino del driver Realtek donde se vuelcan los parámetros |

---

## 2. Mapa de Control de Flujo

```mermaid
flowchart TD
    Start(["<b>AllocateAndParseOldAggregateField</b><br/>TlvLen, TlvBuf, TlvId, ContainerRef,<br/>ParentAggRef, TlvCtx, BitmapSize, OutStruct"])
    Start --> CalcSize["Calcular _Size = BaseStructSize + ContainerRef->Offset_12<br/><i>(BaseStructSize = 0x18 o desde Info+0x0A / +0x0C)</i>"]
    CalcSize --> Alloca["<b>_alloca(_Size)</b><br/>AND RAX, -0x10 → <b>[[__chkstk]]</b> → SUB RSP, RAX<br/>memset(_Dst, 0, _Size)"]

    Alloca --> ParseAgg["<b>ParseAggregateField</b><br/>(TlvLen, TlvBuf, TlvId, ContainerRef, TlvCtx, _Size, _Dst)"]
    ParseAgg --> ParseOK{"Status == 0?"}
    ParseOK -->|"NO (Error TLV)"| Cleanup

    ParseOK -->|"SÍ"| CheckData{"(ContainerRef->Flags_16 & 1) == 0<br/>|| (_Dst[0] & 1) != 0?"}
    CheckData -->|"SÍ"| SetPtr["DataPtr = _Dst + ContainerRef->Offset_12"]
    CheckData -->|"NO (Ausente)"| NullPtr["DataPtr = NULL"]

    SetPtr --> ParentCheck{"ParentAggRef == NULL?<br/><i>(¿Es contenedor raíz?)</i>"}
    NullPtr --> ParentCheck

    ParentCheck -->|"SÍ (Raíz)"| RootConv["<b>_guard_dispatch_icall</b><br/>HandlerTable[+0x10](DataPtr, TlvCtx, OutStruct)"]
    RootConv --> ConvRes

    ParentCheck -->|"NO (Campo anidado)"| ChildConv["<b>_guard_dispatch_icall</b><br/>HandlerTable[+0x18](DataPtr, TlvCtx, OutStruct + ParentOffset)"]
    ChildConv --> OptBitCheck{"(ParentAggRef->Flags_16 & 1) != 0<br/>&& Status == 0?"}

    OptBitCheck -->|"NO"| ConvRes
    OptBitCheck -->|"SÍ"| BoundsCheck{"(Flags_16 >> 4) >= BitmapSize?"}
    BoundsCheck -->|"SÍ (Overflow)"| Log6D["<b>WPP_SF_PD(0x6D)</b><br/>Status = 0xC0010016 (INVALID_LENGTH)"] --> Cleanup
    BoundsCheck -->|"NO"| SetBit["<b>Activar bit de presencia en OutStruct:</b><br/>OutStruct[Flags >> 4] |= (1 << ((Flags >> 1) & 7))"]
    SetBit --> ConvRes{"Status < 0?"}

    ConvRes -->|"SÍ"| Log6E["<b>WPP_SF_LD(0x6E)</b>"] --> Cleanup
    ConvRes -->|"NO"| SetZero["Status = 0"] --> Cleanup

    Cleanup["<b>CleanupAllocations</b>(_Size, _Dst, ContainerRef)<br/><b>LogEventNoName(0x6F)</b>"]
    Cleanup --> End(["return Status"])

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style Alloca fill:#fff9c4,stroke:#f9a825,stroke-width:2px,color:#000
    style ParseAgg fill:#e8eaf6,stroke:#3949ab,color:#000
    style SetBit fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
    style Log6D fill:#ffcdd2,stroke:#c62828,color:#000
    style Log6E fill:#ffcdd2,stroke:#c62828,color:#000
    style Cleanup fill:#f3e5f5,stroke:#6a1b9a,color:#000
```

---

## 3. Mecanismo de Mapa de Bits de Campos Opcionales (`OptionalBitmap`)

> **[HECHO]** Cuando se decodifica un campo agregado opcional anidado (`ParentAggRef != NULL` y `(ParentAggRef->Flags_16 & 1) != 0`), la función registra su presencia en un *bitmask* dentro de `OutTargetStruct` usando aritmética de bits compacta:

```c
USHORT BitDescriptor = *(USHORT *)((UCHAR *)ParentAggRef + 0x16);
if ((BitDescriptor & 1) != 0 && Status == 0) {
    ULONG64 ByteIndex = (ULONG64)(BitDescriptor >> 4); // Índice de byte en el bitmask
    if (ByteIndex >= OptionalBitmapSize) {
        Status = 0xC0010016; // NDIS_STATUS_INVALID_LENGTH (protección contra desbordamiento)
        goto CLEANUP;
    }
    UCHAR BitMask = (UCHAR)(1 << ((BitDescriptor >> 1) & 7)); // Bit exacto (0..7)
    ((UCHAR *)OutTargetStruct)[ByteIndex] |= BitMask;
}
```

* Los bits `1..3` de `BitDescriptor` (`(BitDescriptor >> 1) & 7`) codifican el desplazamiento de bit (`0` a `7`).
* Los bits `4..15` (`BitDescriptor >> 4`) codifican el desplazamiento de byte dentro del arreglo de flags de presencia de la estructura destino.

---

## 4. Hallazgos

| # | Hallazgo | Tipo | Detalle |
| :--- | :--- | :--- | :--- |
| 1 | `_alloca()` + `[[__chkstk]]` | **Uso de pila** | Reserva dinámicamente en pila el búfer temporal alineado a 16 bytes donde `ParseAggregateField` vuelca el contenedor decodificado |
| 2 | `HandlerTable[+0x10]` vs `HandlerTable[+0x18]` | **Vtable WDK** | Usa el offset `+0x10` cuando decodifica un contenedor raíz (`ParentAggRef == NULL`) y `+0x18` cuando decodifica un subcampo anidado |
| 3 | Actualización atómica de *Optional Bitmask* | **Diseño WDI** | Marca automáticamente en `OutTargetStruct` qué campos opcionales venían incluidos en el paquete TLV de Windows, validando límites contra `OptionalBitmapSize` |
| 4 | Frontera de análisis WDI | **Arquitectura** | Sus `XREF` conducen directamente a los parseadores de mensajes WDI de Realtek (`WdiTaskThreadProc` / `WdiPropertyThreadProc`) |

---

## 5. Funciones Vinculadas

### Llama a (Callees directos)

| Función | Dirección | Relación | Documentada en |
| :--- | :--- | :--- | :--- |
| [[__chkstk]] | `0x140484CA6` (Thunk) | Sondea páginas de pila de 4 KB para el búfer dinámico `_alloca` | [[__chkstk]] |
| `ParseAggregateField` | Interna WDK lib | Extrae los campos TLV crudos hacia `_Dst` | (externa, WDK lib) |
| `CleanupAllocations` | Interna WDK lib | Libera memoria auxiliar asignada durante el parseo | (externa, WDK lib) |
