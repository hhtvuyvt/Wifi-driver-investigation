---
tags:
  - driver
  - realtek
  - workitem
  - ndis
  - kernel
  - windows
aliases:
  - InitializePlatformWorkItem
  - FUN_14003199c
  - Inicializacion WorkItem Plataforma
status: in-progress
confidence: high
---
# InitializePlatformWorkItem

Función interna de `rtwlane.sys` (`FUN_14003199c`, que invoca a `NdisAllocateIoWorkItem` en `140031a4d`) encargada de construir e inicializar un descriptor de *work item* de `0x68` bytes (`RTW_WORK_ITEM_CTX`). Asocia el *handle* del adaptador, registra un *work item* NDIS, reserva un bloque auxiliar de `0x28` bytes con `AllocateTrackedMemory` para sincronización (evento NDIS + *spinlock*) y copia el nombre de la tarea.

> **Estructura del análisis:**
> - Este documento cubre `InitializePlatformWorkItem` en `rtwlane.sys`.
> - `NdisAllocateIoWorkItem` (`NDIS.SYS`) y `AllocateTrackedMemory` se documentan en sus propias notas.
> - Llamantes y puntos donde se encola el *work item* (`NdisQueueIoWorkItem`) quedan pendientes de trazar.

---

## 1. Firma y Convención

```c
undefined8 __cdecl InitializePlatformWorkItem(
    PVOID               AdapterContext,   // parámetro 1: contexto del adaptador (subcontexto en +0x648)
    PRTW_WORK_ITEM_CTX  WorkItemCtx,      // parámetro 2: descriptor de 0x68 bytes a inicializar
    PVOID               WorkCallback,     // parámetro 3: rutina/callback asociado (+0x18)
    PVOID               WorkContext,      // parámetro 4: contexto/argumento asociado (+0x10)
    char               *WorkItemName      // parámetro 5: nombre acotado a 0x24 chars (+0x31)
);
````

Convención mostrada por Ghidra (`__cdecl`). El _handle_ del miniport pasado a `NdisAllocateIoWorkItem` se obtiene desde `*(AdapterContext + 0x648) + 0x40`[cite: 3].

## 2. Mapa de Control de Flujo
```mermaid
flowchart TD
    Start(["<b>InitializePlatformWorkItem</b><br/>AdapterContext, WorkItemCtx, WorkCallback, WorkContext, WorkItemName"])
    Start --> Resolve["Leer AdapterSubCtx = *(AdapterContext + 0x648)<br/>Trazas ETW 0x39 / 0x3a si g_TraceProvider activo"]
    Resolve --> FillBase["WorkItemCtx->AdapterContext = AdapterContext<br/>WorkItemCtx->WorkContext = WorkContext<br/>WorkItemCtx->WorkCallback = WorkCallback"]
    FillBase --> AllocNdis["<b>NdisAllocateIoWorkItem</b><br/>(*(AdapterSubCtx + 0x40))"]
    AllocNdis --> NdisOK{"AllocatedWorkItem<br/>!= NULL?"}

    NdisOK -->|"NO"| FailNdis["memset(WorkItemCtx, 0, 0x68)<br/>WorkItemCtx->InitFailed = 1<br/>Traza 0x3b (si aplica) → return 3"]

    NdisOK -->|"YES"| AllocSync["WorkItemCtx->SyncBlock = NULL<br/>WorkItemCtx->IsInitialized = 1<br/>Tag = LookupNamedResource('PlatformInitializeWorkItem')<br/><b>AllocateTrackedMemory</b>(AdapterContext, Tag, &local_res8, 0x28)"]
    AllocSync --> SyncOK{"ret == 0<br/>(éxito)?"}

    SyncOK -->|"NO (error != 0)"| FailSync["NdisFreeIoWorkItem(WorkItemCtx->NdisWorkItem)<br/>memset(WorkItemCtx, 0, 0x68)<br/>WorkItemCtx->InitFailed = 1<br/>Traza 0x3c (si aplica) → return 3"]

    SyncOK -->|"YES"| InitSync["Limpiar 0x28 bytes en local_res8<br/>WorkItemCtx->SyncBlock = local_res8<br/>NdisInitializeEvent(local_res8)<br/>KeInitializeSpinLock(local_res8 + 3 qwords)"]
    InitSync --> CopyName["Limpiar 0x24 bytes desde +0x31<br/>Si WorkItemName != NULL: StringCopyBounded(..., WorkItemName, 0x24)<br/>WorkItemCtx->InitFailed = 0"]
    CopyName --> RetOK(["return 0"])

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style RetOK fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
    style FailNdis fill:#ffcdd2,stroke:#c62828,color:#000
    style FailSync fill:#ffcdd2,stroke:#c62828,color:#000
    style AllocNdis fill:#fff9c4,stroke:#f9a825,color:#000
    style AllocSync fill:#fff9c4,stroke:#f9a825,color:#000
```

## 3. Bloques de Código

### 3.1 Preparación, traza de colisión y reserva NDIS

```C
AdapterSubCtx = *(longlong *)((longlong)AdapterContext + 0x648);
local_res8 = NULL;
if (((g_TraceProvider != (CUSTOM_DEVICE_LOGGING_CONTEXT *)&g_TraceProvider) &&
    (3 < g_TraceProvider->Level)) && ((g_TraceProvider->KeywordMask & 1) != 0)) {
  LogNamedEvent(g_TraceProvider->ContextPtr,0x39,&DAT_1404d3360,WorkItemName);
}
if (((WorkItemCtx->NdisWorkItem != NULL) &&
    (g_TraceProvider != (CUSTOM_DEVICE_LOGGING_CONTEXT *)&g_TraceProvider)) &&
   ((2 < g_TraceProvider->Level && ((g_TraceProvider->KeywordMask & 1) != 0)))) {
  LogSimple(g_TraceProvider->ContextPtr,0x3a,&DAT_1404d3360);
}
WorkItemCtx->AdapterContext = AdapterContext;
WorkItemCtx->WorkContext = WorkContext;
WorkItemCtx->WorkCallback = WorkCallback;
AllocatedWorkItem = NdisAllocateIoWorkItem(*(_NDIS_MINIPORT_BLOCK **)(AdapterSubCtx + 0x40));
WorkItemCtx->NdisWorkItem = AllocatedWorkItem;
```

> **[HECHO]** Si `WorkItemCtx->NdisWorkItem` ya no era `NULL` al entrar, se emite el evento `0x3a` antes de sobrescribirlo. Si `NdisAllocateIoWorkItem` devuelve `NULL`, se limpia toda la estructura (`0x68` bytes), se marca `InitFailed = 1`, se emite `0x3b` (si aplica) y se retorna `3`.
> 
>   

### 3.2 Inicialización del bloque de sincronización (`0x28` bytes) y nombre

```C
Tag = LookupNamedResource("PlatformInitializeWorkItem");
BVar2 = AllocateTrackedMemory(AdapterContext,Tag,&local_res8,0x28);
puVar1 = local_res8;
if ((int)CONCAT71(extraout_var,BVar2) == 0) {
  if (local_res8 != NULL) {
    *local_res8 = 0;
    local_res8[1] = 0;
    local_res8[2] = 0;
    local_res8[3] = 0;
    local_res8[4] = 0;
  }
  WorkItemCtx->SyncBlock = local_res8;
  NdisInitializeEvent(local_res8);
  KeInitializeSpinLock(puVar1 + 3);
  ...
  if (WorkItemName != NULL) {
    StringCopyBounded((longlong)WorkItemNamePtr,WorkItemName,0x24);
  }
  WorkItemCtx->InitFailed = '\0';
  return 0;
}
```

> **[HECHO]** `AllocateTrackedMemory` devuelve `0` cuando la asignación tiene éxito y distinto de cero cuando falla (`lVar2 == 0`). Si falla tras crear el _work item_ NDIS, se llama a `NdisFreeIoWorkItem(WorkItemCtx->NdisWorkItem)` antes de limpiar y devolver `3`.
> 
>   

## 4. Pseudocódigo Consolidado

```C
undefined8 __cdecl InitializePlatformWorkItem(
    PVOID AdapterContext,
    PRTW_WORK_ITEM_CTX WorkItemCtx,
    PVOID WorkCallback,
    PVOID WorkContext,
    char *WorkItemName)
{
    longlong AdapterSubCtx = *(longlong *)((longlong)AdapterContext + 0x648);
    undefined8 *local_res8 = NULL;

    if (((g_TraceProvider != (CUSTOM_DEVICE_LOGGING_CONTEXT *)&g_TraceProvider) &&
        (3 < g_TraceProvider->Level)) && ((g_TraceProvider->KeywordMask & 1) != 0)) {
        LogNamedEvent(g_TraceProvider->ContextPtr, 0x39, &DAT_1404d3360, WorkItemName);
    }

    if (((WorkItemCtx->NdisWorkItem != NULL) &&
        (g_TraceProvider != (CUSTOM_DEVICE_LOGGING_CONTEXT *)&g_TraceProvider)) &&
       ((2 < g_TraceProvider->Level && ((g_TraceProvider->KeywordMask & 1) != 0)))) {
        LogSimple(g_TraceProvider->ContextPtr, 0x3a, &DAT_1404d3360);
    }

    WorkItemCtx->AdapterContext = AdapterContext;
    WorkItemCtx->WorkContext = WorkContext;
    WorkItemCtx->WorkCallback = WorkCallback;

    PNDIS_IO_WORK_ITEM_INTERNAL AllocatedWorkItem =
        NdisAllocateIoWorkItem(*(_NDIS_MINIPORT_BLOCK **)(AdapterSubCtx + 0x40));
    WorkItemCtx->NdisWorkItem = AllocatedWorkItem;

    if (AllocatedWorkItem == NULL) {
        memset(WorkItemCtx, 0, 0x68);
        WorkItemCtx->InitFailed = 1;
        if (g_TraceProvider != (CUSTOM_DEVICE_LOGGING_CONTEXT *)&g_TraceProvider &&
            g_TraceProvider->Level >= 2 && (g_TraceProvider->KeywordMask & 1) != 0) {
            LogNamedEvent(g_TraceProvider->ContextPtr, 0x3b, &DAT_1404d3360, WorkItemName);
        }
        return 3;
    }

    WorkItemCtx->SyncBlock = NULL;
    WorkItemCtx->IsInitialized = 1;

    uint Tag = LookupNamedResource("PlatformInitializeWorkItem");
    BOOLEAN BVar2 = AllocateTrackedMemory(AdapterContext, Tag, &local_res8, 0x28);
    undefined8 *puVar1 = local_res8;

    if ((int)CONCAT71(extraout_var, BVar2) == 0) {
        if (local_res8 != NULL) {
            local_res8[0] = 0;
            local_res8[1] = 0;
            local_res8[2] = 0;
            local_res8[3] = 0;
            local_res8[4] = 0;
        }
        WorkItemCtx->SyncBlock = local_res8;
        NdisInitializeEvent(local_res8);
        KeInitializeSpinLock(puVar1 + 3);

        // Limpia rango +0x31..+0x54 (representado por Ghidra como WorkItemCtx + 1)
        if (WorkItemName != NULL) {
            StringCopyBounded((longlong)WorkItemNamePtr, WorkItemName, 0x24);
        }
        WorkItemCtx->InitFailed = 0;
        return 0;
    }

    NdisFreeIoWorkItem(WorkItemCtx->NdisWorkItem);
    memset(WorkItemCtx, 0, 0x68);
    WorkItemCtx->InitFailed = 1;
    if (g_TraceProvider != (CUSTOM_DEVICE_LOGGING_CONTEXT *)&g_TraceProvider &&
        g_TraceProvider->Level >= 2 && (g_TraceProvider->KeywordMask & 1) != 0) {
        LogNamedEvent(g_TraceProvider->ContextPtr, 0x3c, &DAT_1404d3360, WorkItemName);
    }
    return 3;
}
```

## 5. Estructuras Involucradas

### `RTW_WORK_ITEM_CTX` (`0x68` bytes)

| **Offset** | **Tamaño** | **Campo**                                  | **Uso en InitializePlatformWorkItem**            |
| ---------- | ---------- | ------------------------------------------ | ------------------------------------------------ |
| `+0x00`    | 8B         | `PNDIS_IO_WORK_ITEM_INTERNAL NdisWorkItem` | Almacena retorno de `NdisAllocateIoWorkItem`     |
| `+0x08`    | 8B         | `PVOID AdapterContext`                     | Recibe `AdapterContext` (`param_1`)              |
| `+0x10`    | 8B         | `PVOID WorkContext`                        | Recibe `WorkContext` (`param_4`)                 |
| `+0x18`    | 8B         | `PVOID WorkCallback`                       | Recibe `WorkCallback` (`param_3`)                |
| `+0x20`    | 1B         | `BOOLEAN IsInitialized`                    | Se pone a `1` al iniciar reserva secundaria      |
| `+0x21`    | 7B         | `byte[7] Padding21`                        | Relleno hasta `+0x28`                            |
| `+0x28`    | 8B         | `PVOID SyncBlock`                          | Puntero al bloque de `0x28` bytes (`local_res8`) |
| `+0x30`    | 1B         | `BOOLEAN InitFailed`                       | `1` en error; `0` al completar éxito             |
| `+0x31`    | 36B        | `char[36] WorkItemName`                    | Copiado desde `WorkItemName` (`0x24` bytes)      |
| `+0x55`    | 19B        | `byte[19] TrailingBytes`                   | Completa los `0x68` bytes de la estructura       |

### Bloque auxiliar `SyncBlock` (`0x28` bytes, `local_res8`)

| **Offset** | **Tamaño** | **Contenido** | **Inicialización**                 |
| ---------- | ---------- | ------------- | ---------------------------------- |
| `+0x00`    | ~0x18B     | `NDIS_EVENT`  | `NdisInitializeEvent(local_res8)`  |
| `+0x18`    | 8B         | `KSPIN_LOCK`  | `KeInitializeSpinLock(puVar1 + 3)` |

## 6. Hallazgos

| **#** | **Hallazgo**                                     | **Tipo**                | **Detalle**                                                                                   |
| ----- | ------------------------------------------------ | ----------------------- | --------------------------------------------------------------------------------------------- |
| 1     | Retorna `0` en éxito y `3` en fallo              | **Convención interna**  | A diferencia de `NTSTATUS` negativo/cero, aquí `0` indica inicialización correcta y `3` fallo |
| 2     | Rollback limpio si falla `AllocateTrackedMemory` | **Diseño defensivo**    | Libera el `NDIS_IO_WORK_ITEM` recién creado y limpia los `0x68` bytes                         |
| 3     | Nombre de _work item_ acotado a `0x24` bytes     | **Depuración / trazas** | Facilita identificar la tarea diferida en trazas y estructuras de memoria                     |
| 4     | `WorkItemCtx + 1` en decompilación               | **Artefacto RE**        | Ghidra expresa escrituras en `+0x31`..`+0x54` como `WorkItemCtx[1]` por el tamaño `0x68`      |

## 7. Tabla de Eventos ETW

| **Tag** | **Función de log** | **Condición**                                                             | **Significado**                                           |
| ------- | ------------------ | ------------------------------------------------------------------------- | --------------------------------------------------------- |
| `0x39`  | `LogNamedEvent`    | `Level > 3 && KeywordMask & 1`                                            | Entrada a `InitializePlatformWorkItem` con `WorkItemName` |
| `0x3a`  | `LogSimple`        | `WorkItemCtx->NdisWorkItem != NULL` y `Level > 2 && KeywordMask & 1`      | Aviso de _work item_ ya presente en `WorkItemCtx`         |
| `0x3b`  | `LogNamedEvent`    | `NdisAllocateIoWorkItem` retorna `NULL` (`Level >= 2 && KeywordMask & 1`) | Fallo al crear el _work item_ de NDIS                     |
| `0x3c`  | `LogNamedEvent`    | `AllocateTrackedMemory` falla (`Level >= 2 && KeywordMask & 1`)           | Fallo al asignar el bloque auxiliar de `0x28` bytes       |

## 8. Funciones Vinculadas

### Llamada por (Caller directo)

| **Función / Punto**          | **Dirección**     | **Relación**                        | **Documentada en** |
| ---------------------------- | ----------------- | ----------------------------------- | ------------------ |
| Pendiente de revisar `XREFs` | `(por verificar)` | Invoca `InitializePlatformWorkItem` | (pendiente)        |

### Llama a (Callees directos)

| **Función**               | **Módulo / Origen**                               | **Relación**                                         | **Documentada en**           |
| ------------------------- | ------------------------------------------------- | ---------------------------------------------------- | ---------------------------- |
| `NdisAllocateIoWorkItem`  | `NDIS.SYS` (`14007c15f` thunk / `140031a4d` call) | Reserva el _work item_ base de NDIS                  | `[[NdisAllocateIoWorkItem]]` |
| `LookupNamedResource`     | `rtwlane.sys`                                     | Resuelve tag/recurso `"PlatformInitializeWorkItem"`  | (pendiente)                  |
| [[AllocateTrackedMemory]] | `rtwlane.sys`                                     | Reserva `0x28` bytes y actualiza contadores globales | `[[AllocateTrackedMemory]]`  |
| `NdisInitializeEvent`     | `NDIS.SYS` / kernel                               | Inicializa evento en `+0x00` de `SyncBlock`          | (externa)                    |
| `KeInitializeSpinLock`    | `NTOSKRNL.EXE`                                    | Inicializa _spinlock_ en `+0x18` de `SyncBlock`      | (externa)                    |
| `StringCopyBounded`       | `rtwlane.sys`                                     | Copia `WorkItemName` (máx. `0x24` chars)             | (pendiente)                  |
| `NdisFreeIoWorkItem`      | `NDIS.SYS`                                        | Libera el _work item_ NDIS si falla `SyncBlock`      | (externa)                    |

## 9. Preguntas

### ¿Qué función llama a `InitializePlatformWorkItem` y qué `WorkItemName` le pasa?

**[PENDIENTE]** Revisar los `XREFs` a `InitializePlatformWorkItem` (`FUN_14003199c`).

  

### ¿Cuál de los dos campos (`+0x10` `WorkContext` o `+0x18` `WorkCallback`) se invoca como función al encolar el _work item_?

**[PENDIENTE]** Revisar dónde se encola `WorkItemCtx` con `NdisQueueIoWorkItem`.

  

_Última actualización: análisis estático con Ghidra 12.1.4 + PDB de `NDIS.SYS`._
