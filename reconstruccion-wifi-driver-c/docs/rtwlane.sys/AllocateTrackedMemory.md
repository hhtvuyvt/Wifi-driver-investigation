---
tags:
  - driver
  - realtek
  - memory
  - ndis
  - kernel
  - windows
aliases:
  - AllocateTrackedMemory
  - AllocBuffer
  - Asignacion Memoria Rastreada
status: in-progress
confidence: high
---
# AllocateTrackedMemory

Función interna de `rtwlane.sys` (previamente identificada como `AllocBuffer`) que actúa como envoltorio de asignación de memoria con traza ETW opcional y contabilidad global (`g_AllocCount` y `g_TotalAllocatedBytes`). Solicita el búfer mediante `NdisAllocateMemoryWithTagPriority` usando `NdisMiniportDriverHandle`, escribe el puntero resultante en el parámetro de salida y devuelve `true` (`1`) si falla o `false` (`0`) si tiene éxito.

> **Estructura del análisis:**
> - Este documento cubre `AllocateTrackedMemory` en `rtwlane.sys` y sus auxiliares directos.
> - `NdisAllocateMemoryWithTagPriority` (`NDIS.SYS`) y `InitializePlatformWorkItem` se documentan en sus propias notas.
> - La función simétrica de liberación/contabilidad (`FUN_140030868`) queda pendiente de revisar.

---

## 1. Firma y Convención

```c
bool __cdecl AllocateTrackedMemory(
    PVOID       UnusedContext,     // parámetro 1: recibido pero no utilizado en el cuerpo
    ULONG       Tag,               // parámetro 2: tag/ID de asignación (ej. de LookupNamedResource)
    PVOID      *AllocatedBuffer,   // parámetro 3: puntero de salida donde se guarda la dirección asignada
    ULONG       NumberOfBytes      // parámetro 4: tamaño en bytes a solicitar
);
````

En la decompilación actual Ghidra muestra `__cdecl` y `bool` (tipo inferido). En el cuerpo real no se usa `UnusedContext`; en su lugar se pasa `NdisMiniportDriverHandle` a `NdisAllocateMemoryWithTagPriority`.

  

## 2. Mapa de Control de Flujo

Mermaid

```
flowchart TD
    Start(["<b>AllocateTrackedMemory</b><br/>UnusedContext, Tag, AllocatedBuffer, NumberOfBytes"])
    Start --> TraceCheck{"g_TraceProvider activo?<br/>Level > 4 && KeywordMask & 2"}

    TraceCheck -->|"SÍ"| TraceCall["TraceByteEvent / FUN_140032e60<br/>(ContextPtr, 0x58, &DAT_1404d3360, (char)Tag)"]
    TraceCheck -->|"NO"| AllocMem
    TraceCall --> AllocMem

    AllocMem["<b>NdisAllocateMemoryWithTagPriority</b><br/>(NdisMiniportDriverHandle, (ULONGLONG)NumberOfBytes, Tag, 0x10)"]
    AllocMem --> StorePtr["*AllocatedBuffer = AllocatedPtr"]
    StorePtr --> CheckPtr{"AllocatedPtr<br/>!= NULL?"}

    CheckPtr -->|"SÍ (éxito)"| IncStats["g_AllocCount += 1<br/>g_TotalAllocatedBytes += NumberOfBytes"]
    IncStats --> RetFalse(["return false (0)"])

    CheckPtr -->|"NO (fallo)"| RetTrue(["return true (1)"])

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style RetFalse fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
    style RetTrue fill:#ffcdd2,stroke:#c62828,stroke-width:2px,color:#000
    style AllocMem fill:#fff9c4,stroke:#f9a825,color:#000
    style IncStats fill:#e8f5e9,stroke:#388e3c,color:#000
```

## 3. Bloques de Código

### 3.1 Traza condicional y reserva vía NDIS

C

```
DriverHandle = NdisMiniportDriverHandle;
if (((g_TraceProvider != (CUSTOM_DEVICE_LOGGING_CONTEXT *)&g_TraceProvider) &&
    (4 < g_TraceProvider->Level)) && ((g_TraceProvider->KeywordMask & 2) != 0)) {
  FUN_140032e60(g_TraceProvider->ContextPtr, 0x58, &DAT_1404d3360, (char)Tag);
}
AllocatedPtr = NdisAllocateMemoryWithTagPriority(DriverHandle, (ulonglong)NumberOfBytes, Tag, 0x10);
*AllocatedBuffer = AllocatedPtr;
```

> **[HECHO]** A pesar de recibir un primer parámetro (`param_1`), la función ignora ese valor y siempre pasa `NdisMiniportDriverHandle` a `NdisAllocateMemoryWithTagPriority`, junto con `Priority = 0x10`.
> 
>   

### 3.2 Contabilidad global y retorno invertido

C

```
if (AllocatedPtr != 0) {
  g_AllocCount = g_AllocCount + 1;
  g_TotalAllocatedBytes = g_TotalAllocatedBytes + (ulonglong)NumberOfBytes;
}
return AllocatedPtr == 0;
```

> **[HECHO]** La función devuelve `AllocatedPtr == 0`: es decir, **`true` (`1`) cuando falla la asignación** y **`false` (`0`) cuando tiene éxito**. Por eso los llamantes como `InitializePlatformWorkItem` evalúan `== 0` para entrar en la rama de éxito.
> 
>   

## 4. Pseudocódigo Consolidado

C

```
bool __cdecl AllocateTrackedMemory(
    PVOID UnusedContext,
    ULONG Tag,
    PVOID *AllocatedBuffer,
    ULONG NumberOfBytes)
{
    PVOID DriverHandle = NdisMiniportDriverHandle;

    if (((g_TraceProvider != (CUSTOM_DEVICE_LOGGING_CONTEXT *)&g_TraceProvider) &&
        (4 < g_TraceProvider->Level)) && ((g_TraceProvider->KeywordMask & 2) != 0)) {
        FUN_140032e60(g_TraceProvider->ContextPtr, 0x58, &DAT_1404d3360, (char)Tag);
    }

    PVOID AllocatedPtr = NdisAllocateMemoryWithTagPriority(
        DriverHandle,
        (ULONGLONG)NumberOfBytes,
        Tag,
        0x10);

    *AllocatedBuffer = AllocatedPtr;

    if (AllocatedPtr != NULL) {
        g_AllocCount += 1;
        g_TotalAllocatedBytes += (ULONGLONG)NumberOfBytes;
    }

    return AllocatedPtr == NULL;
}
```

## 5. Globales Tocadas

|**Dirección**|**Nombre**|**Tamaño**|**Uso en AllocateTrackedMemory**|
|---|---|---|---|
|(IAT / global)|`NdisMiniportDriverHandle`|8B|Handle del driver miniport pasado a `NdisAllocateMemoryWithTagPriority`|
|`140a7c1e0`|`g_AllocCount`|8B (`ULONGLONG`)|Se incrementa en `1` cuando la asignación no es `NULL`|
|`140a7c1f0`|`g_TotalAllocatedBytes`|8B (`ULONGLONG`)|Acumula `NumberOfBytes` en asignaciones exitosas (requiere limpiar `140a7c1f4` en Ghidra si aparece `align align(48)`)|

## 6. Hallazgos

|**#**|**Hallazgo**|**Tipo**|**Detalle**|
|---|---|---|---|
|1|Retorno booleano invertido (`AllocatedPtr == NULL`)|**Convención interna**|Devuelve `1` en error y `0` en éxito, contrario a `NTSTATUS` o punteros no-nulos|
|2|Ignora parámetro 1 y usa `NdisMiniportDriverHandle`|**Diseño interno**|El primer argumento no se utiliza; la asignación se vincula al driver handle global|
|3|Contabilidad centralizada de memoria|**Telemetría / control**|Mantiene `g_AllocCount` y `g_TotalAllocatedBytes` para auditar el consumo del driver|
|4|Bloqueo de re-tipado en `g_TotalAllocatedBytes`|**Artefacto Ghidra**|La alineación `align align(48)` en `140a7c1f4` impide expandir a `ULONGLONG` hasta borrar bytes en `+4`|

## 7. Funciones Vinculadas

### Llamada por (Caller directo)

| **Función / Punto**            | **Dirección**   | **Relación**                                             | **Documentada en**               |
| ------------------------------ | --------------- | -------------------------------------------------------- | -------------------------------- |
| [[InitializePlatformWorkItem]] | `FUN_14003199c` | Reserva el bloque auxiliar de `0x28` bytes (`SyncBlock`) | `[[InitializePlatformWorkItem]]` |

### Llama a (Callees directos)

| **Función**                         | **Módulo / Origen**    | **Relación**                                                        | **Documentada en** |
| ----------------------------------- | ---------------------- | ------------------------------------------------------------------- | ------------------ |
| `FUN_140032e60` (`TraceByteEvent`)  | `rtwlane.sys`          | Emite evento `0x58` con `(char)Tag` vía callback en `DAT_140a7bb08` | (pendiente)        |
| `NdisAllocateMemoryWithTagPriority` | `NDIS.SYS` (`0x48ee0`) | Delega en `ExAllocatePoolWithTagPriority(0x200, ...)`               | (externa / NDIS)   |

## 8. Preguntas

### ¿Qué función libera la memoria y resta de `g_AllocCount` y `g_TotalAllocatedBytes`?

**[PENDIENTE]** Revisar `FUN_140030868` (referenciada en `1400308a5` y `1400308af` sobre ambos contadores globales).

  

### ¿Qué representa exactamente el valor `0x10` pasado como cuarto argumento a `NdisAllocateMemoryWithTagPriority`?

**[PENDIENTE]** Verificar la enumeración de prioridad de asignación de NDIS correspondiente al valor `0x10`.

  

_Última actualización: análisis estático con Ghidra 12.1.4 + PDB de `NDIS.SYS`._