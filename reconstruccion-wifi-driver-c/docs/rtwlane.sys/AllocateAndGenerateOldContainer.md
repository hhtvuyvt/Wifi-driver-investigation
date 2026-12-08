---
tags:
  - driver
  - realtek
  - wdi
  - tlv
  - stack
  - wdk-lib
  - wifi
aliases:
  - AllocateAndGenerateOldContainer
  - WDI_TLV::GENERATOR::AllocateAndGenerateOldContainer
  - Serializador de Contenedor TLV WDI
status: complete
confidence: high
---
# AllocateAndGenerateOldContainer

Rutina de la biblioteca estática del WDK de Microsoft (`WdiTlvGeneratorParser.lib`,
compilada con Visual Studio 2019 Release) enlazada dentro de `rtwlane.sys` (`0x1400826B0`).
Se encarga de calcular dinámicamente el tamaño de una estructura intermedia de
contenedor legado WDI, reservarla en la pila mediante `_alloca()` (inyectando
`[[__chkstk]]`), poblarla a partir de los datos de entrada del adaptador y
serializarla al formato binario **TLV (*Type-Length-Value*)** mediante
`GenerateMultiContainer`.

> **Estructura del análisis:**
> - Este documento cubre `WDI_TLV::GENERATOR::AllocateAndGenerateOldContainer` (`0x1400826B0`) y su uso dinámico de pila (`_alloca` -> `[[__chkstk]]`).
> - Actúa como frontera entre la infraestructura TLV de Microsoft y las rutinas propias de Realtek que generan respuestas WDI hacia `wdiwifi.sys` / `ndis.sys`.

---

## 1. Firma y Convención

```c
int __cdecl WDI_TLV::GENERATOR::AllocateAndGenerateOldContainer(
    unsigned short                         InputBufferLength,  // cx  (param_1)
    void const                            *InputBuffer,        // rdx (param_2)
    struct WDI_TLV::_CONTAINER_REF_INFO const &ContainerRef,   // r8  (param_3)
    struct WDI_TLV::_CONTAINER_REF_INFO const *AggregateRef,   // r9  (param_4)
    struct _TLV_CONTEXT const             *TlvContext,         // stack (param_5)
    unsigned int                          *OutBytesWritten,    // stack (param_6)
    unsigned char                         *OutTlvBuffer        // stack (param_7)
);
```

Convención estándar de Microsoft x64 (`__fastcall` en el ABI de 64 bits; declarada como `__cdecl` en los símbolos de biblioteca). Retorna un código `NDIS_STATUS` (`0` = éxito, `0x10002` = campo opcional ausente, `0x40230001` = condición especial de contenedor, `< 0` = error).

| Parámetro | Ubicación | Rol en la serialización TLV |
| :--- | :--- | :--- |
| `InputBufferLength` | `RCX` (`ushort`) | Tamaño en bytes de `InputBuffer` (validado contra la cabecera del agregado) |
| `InputBuffer` | `RDX` (`void *`) | Estructura de datos de entrada proporcionada por el driver Realtek |
| `ContainerRef` | `R8` (`_CONTAINER_REF_INFO *`) | Descriptor de metadatos del contenedor TLV destino (ID, offsets, tamaño, callbacks) |
| `AggregateRef` | `R9` (`_CONTAINER_REF_INFO *`) | Descriptor del campo agregado opcional padre (cuando no es contenedor raíz) |
| `TlvContext` | `Stack[+0x28]` (`_TLV_CONTEXT *`) | Contexto de asignador de memoria y versión WDI para la generación TLV |
| `OutBytesWritten` | `Stack[+0x30]` (`uint *`) | Salida: número total de bytes escritos o requeridos en el flujo TLV |
| `OutTlvBuffer` | `Stack[+0x38]` (`uchar *`) | Salida: búfer binario TLV destino (`NULL` en la primera pasada de cálculo de tamaño) |

---

## 2. Reserva Dinámica de Pila (`_alloca` -> `[[__chkstk]]`)

> **[HECHO]** A diferencia de funciones con marcos fijos en el prólogo, esta rutina calcula el tamaño del búfer temporal en tiempo de ejecución y expande `RSP` dinámicamente:

```x64asm
14008277a: and  rax, -0x10                ; Alinear (_Size + 0x0F) a múltiplo de 16 bytes
14008277e: call NTOSKRNL.EXE::__chkstk    ; Sondear páginas de 4 KB si RAX >= 0x1000 bytes
140082783: sub  rsp, rax                  ; Reservar bloque dinámico en la pila
140082788: lea  r12, [rsp + 0x30]         ; _Dst = Inicio del búfer dinámico (sobre shadow space)
140082790: call memset                    ; memset(_Dst, 0, _Size)
```

* **Cálculo de `_Size`:**
  * Si `(ContainerRef->Flags & 2) != 0` o `(ContainerRef->Flags & 1) != 0 && (ContainerRef->Info->Flags & 1) != 0`, usa tamaño base por defecto **`0x18` (24 bytes)**.
  * En caso contrario, lee el tamaño de estructura desde `ContainerRef->Info + 0x0A` (si `Flags & 1 == 0`) o `ContainerRef->Info + 0x0C` (si `Flags & 1 == 1`).
  * Suma el desplazamiento de cabecera `ContainerRef->BaseOffset` (`+0x12`) para obtener el `_Size` total a reservar.

---

## 3. Mapa de Control de Flujo

```mermaid
flowchart TD
    Start(["<b>AllocateAndGenerateOldContainer</b><br/>InputLen, InputBuf, ContainerRef, AggregateRef,<br/>TlvContext, OutBytesWritten, OutTlvBuffer"])
    Start --> CalcSize["Calcular _Size = BaseStructSize + ContainerRef->Offset_12<br/><i>(BaseStructSize = 0x18 o desde Info+0x0A / +0x0C)</i>"]
    CalcSize --> Alloca["<b>_alloca(_Size)</b><br/>AND RAX, -0x10 → <b>[[__chkstk]]</b> → SUB RSP, RAX<br/>memset(_Dst, 0, _Size)"]

    Alloca --> TypeCheck{"ContainerRef->HandlerTable[5] == -1?<br/><i>(¿Contenedor directo sin agregado?)</i>"}

    TypeCheck -->|"SÍ (-1)"| DirectCall["<b>_guard_dispatch_icall</b><br/>HandlerTable[0](InputBuf, OutTlvBuf == NULL,<br/>TlvContext, _Dst + Offset_12)"]
    DirectCall --> StatusCheck

    TypeCheck -->|"NO"| OptCheck["<b>IsOptionalAggregateFieldPresent</b><br/>(InputLen, InputBuf, AggregateRef)"]
    OptCheck --> OptOK{"Status < 0?"}
    OptOK -->|"SÍ"| Cleanup
    OptOK -->|"NO"| LenCheck{"InputLen < AggregateHeaderSize + Offset_12?"}
    LenCheck -->|"SÍ (Buffer corto)"| Log94["<b>LogRich(0x94)</b><br/>Status = 0xC0010016 (INVALID_LENGTH)"]
    Log94 --> Cleanup

    LenCheck -->|"NO"| AggCall["<b>_guard_dispatch_icall</b><br/>HandlerTable[1](Status != 0x10002,<br/>InputBuf + AggOffset, OutTlvBuf == NULL, TlvContext)"]
    AggCall --> StatusCheck{"Status < 0?"}

    StatusCheck -->|"SÍ"| Log95["<b>WPP_SF_LD(0x95)</b>"] --> Cleanup
    StatusCheck -->|"NO"| OptionalEmpty{"(ContainerRef->Flags_16 & 1) != 0<br/>&& Status != 0x40230001?"}

    OptionalEmpty -->|"SÍ (Campo opcional vacío)"| Log96["<b>WPP_SF_L(0x96)</b><br/>*OutBytesWritten = 0<br/>Status = 0x10002"]
    Log96 --> Cleanup

    OptionalEmpty -->|"NO"| GenMulti["<b>GenerateMultiContainer</b><br/>(_Size - Offset_12, _Dst + Offset_12,<br/>ContainerRef, TlvContext, OutBytesWritten, OutTlvBuffer)"]
    GenMulti --> Cleanup

    Cleanup["<b>PARSER::CleanupAllocations</b>(_Size, _Dst, ContainerRef)<br/><b>LogEventNoName(0x97)</b>"]
    Cleanup --> End(["return Status"])

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style Alloca fill:#fff9c4,stroke:#f9a825,stroke-width:2px,color:#000
    style GenMulti fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
    style Log94 fill:#ffcdd2,stroke:#c62828,color:#000
    style Log95 fill:#ffcdd2,stroke:#c62828,color:#000
    style Cleanup fill:#f3e5f5,stroke:#6a1b9a,color:#000
```

---

## 4. Pseudocódigo Consolidado

```c
int __cdecl WDI_TLV::GENERATOR::AllocateAndGenerateOldContainer(
    USHORT                InputBufferLength,
    const void           *InputBuffer,
    _CONTAINER_REF_INFO  *ContainerRef,
    _CONTAINER_REF_INFO  *AggregateRef,
    _TLV_CONTEXT         *TlvContext,
    UINT                 *OutBytesWritten,
    UCHAR                *OutTlvBuffer)
{
    USHORT BaseSize = 0x18;
    USHORT RefFlags = *(USHORT *)((UCHAR *)ContainerRef + 0x14);

    // 1. Determinar tamaño base de la estructura intermedia
    if (((RefFlags & 2) == 0) &&
        (((RefFlags & 1) == 0) || ((*(BYTE *)(*(ULONG64 *)ContainerRef + 0x0E) & 1) == 0)))
    {
        if ((RefFlags & 1) == 0)
            BaseSize = *(USHORT *)(*(ULONG64 *)ContainerRef + 0x0A);
        else
            BaseSize = *(USHORT *)(*(ULONG64 *)ContainerRef + 0x0C);
    }

    USHORT BaseOffset = *(USHORT *)((UCHAR *)ContainerRef + 0x12);
    USHORT TotalSize  = BaseSize + BaseOffset;

    // 2. Reserva dinámica en pila con sondeo de páginas (__chkstk)
    ULONG64 AllocSize = ((ULONG64)TotalSize + 0x0F) & 0xFFFFFFFFFFFFFFF0ULL;
    UCHAR *TempBuffer = (UCHAR *)_alloca(AllocSize); // invoca NTOSKRNL.EXE::__chkstk
    memset(TempBuffer, 0, TotalSize);

    int Status;
    PVOID *HandlerTable = *(PVOID **)((UCHAR *)ContainerRef + 0x08);

    // 3. Ejecutar callback generador (directo o vía campo agregado opcional)
    if (*(int *)((UCHAR *)HandlerTable + 0x28) == -1) {
        typedef int (*PDIRECT_GEN_FN)(const void *, bool, _TLV_CONTEXT *, UCHAR *);
        PDIRECT_GEN_FN GenFn = (PDIRECT_GEN_FN)HandlerTable[0];
        Status = GenFn(InputBuffer, OutTlvBuffer == NULL, TlvContext, TempBuffer + BaseOffset);
    }
    else {
        Status = IsOptionalAggregateFieldPresent(InputBufferLength, InputBuffer, AggregateRef);
        if (Status < 0)
            goto CLEANUP;

        USHORT AggFlags = *(USHORT *)((UCHAR *)AggregateRef + 0x14);
        USHORT AggHdrSize = 0x18;
        if (((AggFlags & 2) == 0) &&
            (((AggFlags & 1) == 0) || ((*(BYTE *)(*(ULONG64 *)AggregateRef + 0x0E) & 1) == 0)))
        {
            AggHdrSize = ((AggFlags & 1) == 0)
                ? *(USHORT *)(*(ULONG64 *)AggregateRef + 0x0A)
                : *(USHORT *)(*(ULONG64 *)AggregateRef + 0x0C);
        }

        USHORT AggOffset = *(USHORT *)((UCHAR *)AggregateRef + 0x12);
        if ((UINT)InputBufferLength < (UINT)AggHdrSize + (UINT)AggOffset) {
            LogRich(g_TraceProvider->ContextPtr, 0x94, &DAT_1404d9460,
                    AggOffset, AggHdrSize, InputBufferLength);
            Status = 0xC0010016; // NDIS_STATUS_INVALID_LENGTH
            goto CLEANUP;
        }

        typedef int (*PAGG_GEN_FN)(bool, const void *, bool, _TLV_CONTEXT *, UCHAR *);
        PAGG_GEN_FN AggGenFn = (PAGG_GEN_FN)HandlerTable[1];
        Status = AggGenFn(
            Status != 0x10002,
            (const UCHAR *)InputBuffer + AggOffset,
            OutTlvBuffer == NULL,
            TlvContext,
            TempBuffer + BaseOffset);
    }

    // 4. Serializar estructura intermedia hacia el flujo TLV final
    if (Status >= 0) {
````

Usa el código con precaución.
```c
if (((*(BYTE *)((UCHAR *)ContainerRef + 0x16) & 1) == 0) || (Status == 0x40230001)) {  
Status = GenerateMultiContainer(  
TotalSize - BaseOffset,  
TempBuffer + BaseOffset,  
ContainerRef,  
TlvContext,  
OutBytesWritten,  
OutTlvBuffer);  
}  
else {  
*OutBytesWritten = 0;  
Status = 0x10002; // Campo opcional no presente  
}  
}

CLEANUP:  
// 5. Liberar asignaciones auxiliares realizadas durante la serialización  
PARSER::CleanupAllocations(TotalSize, TempBuffer, ContainerRef);  
return Status;  
}  
```

---

5. Tabla de Eventos ETW / WPP

|Tag|Hex|Función|Nivel `TipoBus`|Contexto|
|---|---|---|---|---|
|`146`|`0x92`|`LogSimple`|`> 4`|Entrada en `AllocateAndGenerateOldContainer`|
|`147`|`0x93`|`WPP_SF_LD`|`> 4`|ID del contenedor (`ContainerRef + 0x10`) y tipo de handler (`HandlerTable + 0x28`)|
|`148`|`0x94`|`LogRich`|`> 1`|Error de longitud insuficiente (`0xC0010016`): `AggOffset`, `AggHdrSize`, `InputBufferLength`|
|`149`|`0x95`|`WPP_SF_LD`|`> 1`|Error devuelto por el callback generador (`Status < 0`)|
|`150`|`0x96`|`WPP_SF_L`|`> 4`|Campo opcional omitido (`Status = 0x10002`, `*OutBytesWritten = 0`)|
|`151`|`0x97`|`LogEventNoName`|`> 4`|Salida de la función con el `Status` final|

---

6. Hallazgos

|#|Hallazgo|Tipo|Detalle|
|---|---|---|---|
|1|`_alloca()` + `[[__chkstk]]`|**Uso de pila**|Reserva dinámicamente en pila el búfer temporal alineado a 16 bytes (`AND RAX, -0x10`), disparando el sondeo de páginas si supera `0x1000` bytes|
|2|Patrón de doble pasada (`OutTlvBuffer == NULL`)|**Arquitectura WDI**|El booleano `param_7 == NULL` indica a los callbacks si deben solo calcular el tamaño necesario o escribir los bytes reales en el búfer de salida|
|3|Despacho indirecto CFG (`_guard_dispatch_icall`)|**Seguridad / Vtable**|Invoca `HandlerTable[0]` o `HandlerTable[1]` a través de _Control Flow Guard_|
|4|Código de biblioteca WDK (`Visual Studio 2019 Release`)|**Frontera de análisis**|Pertenece a `WdiTlvGeneratorParser.lib` de Microsoft; sus llamadores (`XREF`) son directamente las funciones de Realtek que construyen respuestas WDI|

---

7. Funciones Vinculadas

Llamada por (Callers directos)

|Entidad|Dirección|Relación|Documentada en|
|---|---|---|---|
|_(Pendiente revisar XREFs)_|`0x1400826B0`|Rutinas generadoras de mensajes WDI de Realtek / `GenerateMultiContainer`|[PENDIENTE]|

Llama a (Callees directos)

|Función|Dirección|Relación|Documentada en|
|---|---|---|---|
|[[__chkstk]]|`0x140484CA6` (Thunk)|Sondea páginas de pila de 4 KB para la reserva dinámica `_alloca`|[[__chkstk]]|
|`IsOptionalAggregateFieldPresent`|Interna WDK lib|Verifica si un campo agregado opcional está presente en `InputBuffer`|(externa, WDK lib)|
|`GenerateMultiContainer`|Interna WDK lib|Empaqueta la estructura intermedia en el flujo binario TLV final|(externa, WDK lib)|
|`PARSER::CleanupAllocations`|Interna WDK lib|Libera búferes auxiliares asignados durante la serialización|(externa, WDK lib)|

