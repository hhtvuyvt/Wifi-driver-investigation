---
tags:
  - driver
  - realtek
  - ndis
  - workitem
  - kernel
  - windows
aliases:
  - NdisAllocateIoWorkItem
  - Asignacion WorkItem NDIS
status: in-progress
confidence: high
---
# NdisAllocateIoWorkItem

Función exportada de `NDIS.SYS` (Ordinal 23, `0x57270`) importada por `rtwlane.sys` vía IAT (`PTR_NdisAllocateIoWorkItem_1404cd140`). Reserva un bloque interno de trabajo de NDIS de `0x30` bytes, toma una referencia sobre el objeto asociado para evitar *use-after-free* durante ejecución diferida y asigna un `IO_WORKITEM` del kernel mediante `IoAllocateWorkItem`.

> **Estructura del análisis:**
> - Este documento cubre `NdisAllocateIoWorkItem` en `NDIS.SYS` y su enlace desde `rtwlane.sys`.
> - El *wrapper* y los llamantes en `rtwlane.sys` se documentan en sus propias notas.
> - Símbolos y tipos del kernel resueltos mediante PDB de `NDIS.SYS` en Ghidra 12.1.4.

---

## 1. Firma y Convención

```c
PNDIS_IO_WORK_ITEM_INTERNAL __fastcall NdisAllocateIoWorkItem(
    _NDIS_MINIPORT_BLOCK *MiniportAdapterHandle   // rcx → rdi
);
````

Convención x64 Windows (`__fastcall`). `MiniportAdapterHandle` se copia a `rdi` tras la reserva de pila; en ramas no-miniport (`Header.Type` distinto de `0x11`), el primer argumento apunta a otras estructuras NDIS pese al tipo mostrado por Ghidra.

  

## 2. Marco de Pila

```
        ┌─────────────────────────┐
RSP0    │ dirección de retorno    │
+08h    │ local_res8: rbx         │  ← spill en home space del llamador
+10h    │ RefContext [2] (int)    │  ← [rsp+38h] tras sub rsp,20h + push rdi
+18h    │ local_res18: rsi        │  ← [rsp+40h] tras sub rsp,20h + push rdi
        ├─────────────────────────┤
-08h    │ rdi (push)              │
        ├─────────────────────────┤
        │ shadow space (0x20)     │  ← para llamadas a ExAllocatePool2 / IoAllocateWorkItem
RSP     └─────────────────────────┘

Frame base: sub rsp, 20h tras push rdi
Registros no volátiles: RBX, RSI, RDI respaldados y restaurados en epílogo
```

**Registros de trabajo:** `RBX` conserva `NdisWorkItem` (`PNDIS_IO_WORK_ITEM_INTERNAL`); `RDI` conserva el argumento de entrada; `RSI` guarda el `TargetDeviceObject` pasado a `IoAllocateWorkItem`.

  

## 3. Mapa de Control de Flujo

Mermaid

```
flowchart TD
    Start(["<b>NdisAllocateIoWorkItem</b><br/>MiniportAdapterHandle"])
    Start --> Alloc["<b>ExAllocatePool2</b><br/>PoolFlags=0x40, Size=0x30, Tag='NDWi' (0x6977444e)"]
    Alloc --> AllocOK{"NdisWorkItem<br/>!= NULL?"}
    AllocOK -->|"NO"| RetNull(["return NULL"])

    AllocOK -->|"YES"| InitBlock["SignatureOrType = 0x300110<br/>OwnerHandle = MiniportAdapterHandle<br/>HeaderType = MiniportAdapterHandle->Header.Type"]
    InitBlock --> Check11{"HeaderType<br/>== 0x11?"}

    Check11 -->|"YES (Miniport)"| RefMP["ndisReferenceMiniport<br/>(handle, MPREF_API_IOWORKITEM)"]
    RefMP --> RefMPOK{"ret == 1?"}
    RefMPOK -->|"NO"| FreeOnly["LAB_14005735a:<br/>ExFreePoolWithTag(NdisWorkItem, 0)<br/>return NULL"]
    RefMPOK -->|"YES"| IoAlloc1["TargetDeviceObject = [RDI+0xef0]<br/>IoAllocateWorkItem(TargetDeviceObject)"]
    IoAlloc1 --> IoOK1{"IoWorkItem<br/>!= NULL?"}
    IoOK1 -->|"NO"| DerefMP["ndisDereferenceMiniport<br/>→ LAB_1400ee055 → free & NULL"]
    IoOK1 -->|"YES"| DevCheck

    Check11 -->|"NO"| Check02{"HeaderType<br/>== 0x02?"}
    Check02 -->|"YES (Driver)"| RefDrv["ndisReferenceRefEx<br/>(&handle->ResetOpen, 3, &RefContext)"]
    RefDrv --> RefDrvOK{"acquired?"}
    RefDrvOK -->|"NO"| FreeOnly
    RefDrvOK -->|"YES"| IoAlloc2["TargetDeviceObject = [RDI+0x28]<br/>IoAllocateWorkItem(TargetDeviceObject)"]
    IoAlloc2 --> IoOK2{"IoWorkItem<br/>!= NULL?"}
    IoOK2 -->|"NO"| DerefDrv["ndisDereferenceDriver<br/>→ FUN_1400ee0c0()"]
    IoOK2 -->|"YES"| DevCheck

    Check02 -->|"NO"| Check04{"HeaderType<br/>== 0x04?"}
    Check04 -->|"YES (Filter)"| RefFlt["ndisReferenceRefEx<br/>(&handle->ShortRef.ReferenceCount, 1, &RefContext)"]
    RefFlt --> RefFltOK{"acquired?"}
    RefFltOK -->|"NO"| FreeOnly
    RefFltOK -->|"YES"| IoAlloc3["TargetDeviceObject = [RDI+0x10]<br/>IoAllocateWorkItem(TargetDeviceObject)"]
    IoAlloc3 --> IoOK3{"IoWorkItem<br/>!= NULL?"}
    IoOK3 -->|"NO"| DerefFlt["ndisDereferenceFilterDriver<br/>→ FUN_1400ee0c0()"]
    IoOK3 -->|"YES"| DevCheck

    Check04 -->|"NO"| Check09{"HeaderType<br/>== 0x09?"}
    Check09 -->|"NO"| FreeOnly
    Check09 -->|"YES (Context)"| SubType["ContextBlock = MiniportAdapterContext<br/>evalúa *ContextBlock (0x02 / 0x04)"]
    SubType --> IoAlloc4["ndisReferenceRefEx + IoAllocateWorkItem"]
    IoAlloc4 --> DevCheck

    DevCheck{"TargetDeviceObject<br/>!= NULL?"}
    DevCheck -->|"YES"| RetItem(["return NdisWorkItem"])
    DevCheck -->|"NO"| CheckItem{"NdisWorkItem<br/>== NULL?"}
    CheckItem -->|"YES"| RetNull
    CheckItem -->|"NO"| FreeOnly

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style RetItem fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
    style RetNull fill:#ffebee,stroke:#c62828,color:#000
    style FreeOnly fill:#ffcdd2,stroke:#c62828,color:#000
    style DerefMP fill:#fff9c4,stroke:#f9a825,color:#000
    style DerefDrv fill:#fff9c4,stroke:#f9a825,color:#000
    style DerefFlt fill:#fff9c4,stroke:#f9a825,color:#000
```

## 4. Bloques de Código

### 4.1 Reserva del bloque interno y cabecera (`0x57270` – `1400572b3`)

Fragmento de código

```
mov     [rsp+local_res8], rbx
mov     [rsp+local_res18], rsi
push    rdi
sub     rsp, 20h
mov     edx, 30h                     ; tamaño: 0x30 bytes
mov     rdi, rcx                     ; RDI = MiniportAdapterHandle
mov     r8d, 6977444Eh               ; tag 'NDWi' (little-endian)
lea     ecx, [rdx+10h]               ; ecx = 0x40
call    [->NTOSKRNL.EXE::ExAllocatePool2]
mov     rbx, rax                     ; RBX = NdisWorkItem
test    rax, rax
jz      LAB_1400572f2
mov     dword ptr [rax], 300110h     ; NdisWorkItem->SignatureOrType
mov     [rax+8], rdi                 ; NdisWorkItem->OwnerHandle
movzx   eax, byte ptr [rdi]          ; Header.Type
cmp     al, 11h                      ; ¿_NDIS_MINIPORT_BLOCK?
jnz     LAB_140057303
```

> **[HECHO]** El tag `0x6977444e` corresponde en ASCII _little-endian_ a `NDWi` (_NDIS Work Item_), reservado con tamaño `0x30` bytes.
> 
>   

### 4.2 Rama Miniport (`Header.Type == 0x11`)

Fragmento de código

```
mov     dl, 63h                      ; MPREF_API_IOWORKITEM
mov     rcx, rdi
call    ndisReferenceMiniport
cmp     al, 1
jnz     LAB_14005735a
mov     rsi, [rdi+0EF0h]               ; TargetDeviceObject (DeviceObject)
mov     rcx, rsi
call    [->NTOSKRNL.EXE::IoAllocateWorkItem]
mov     [rbx+10h], rax                 ; NdisWorkItem->IoWorkItem
test    rax, rax
jz      LAB_1400573cd                ; falla → ndisDereferenceMiniport
```

> **[HECHO]** Tomar la referencia con `ndisReferenceMiniport(..., MPREF_API_IOWORKITEM)` garantiza que el miniport no se descargue mientras el _work item_ está asignado o encolado.
> 
>   

### 4.3 Ramas alternativas (`0x02`, `0x04`, `0x09`) y limpieza

- **`0x02` (`140057303`):** Toma referencia vía `ndisReferenceRefEx` con código `3` sobre `[RDI+0x188]`, obtiene el dispositivo desde `[RDI+0x28]` y llama a `IoAllocateWorkItem`; en fallo de asignación llama a `ndisDereferenceDriver(..., MDRVREF_IOWORKITEM)` y a `FUN_1400ee0c0`.
    
- **`0x04` (`14005736f`):** Toma referencia vía `ndisReferenceRefEx` con código `1` sobre `[RDI+0x48]`, obtiene el dispositivo desde `[RDI+0x10]` y llama a `IoAllocateWorkItem`; en fallo invoca `ndisDereferenceFilterDriver(..., LWFDRV_IOWORKITEM)` y `FUN_1400ee0c0`.
    
- **`0x09` (`140057352` → `1400edff4`):** Inspecciona `*ContextBlock` (`0x02` o `0x04`) y aplica `ndisReferenceRefEx` (`MDRVREF_IOWORKITEMC` / `LWFDRV_IOWORKITEMC`) antes de llamar a `IoAllocateWorkItem`.
    
- **Limpieza (`LAB_14005735a`):** Libera `NdisWorkItem` con `ExFreePoolWithTag(rbx, 0)` y retorna `NULL`.
    

> **[HIPÓTESIS]** En `rtwlane.sys` (driver miniport Wi-Fi), la ruta habitual será `Header.Type == 0x11` pasando el `MiniportAdapterHandle` del adaptador.
> 
>   

## 5. Pseudocódigo Consolidado

C

```
PNDIS_IO_WORK_ITEM_INTERNAL NdisAllocateIoWorkItem(
    _NDIS_MINIPORT_BLOCK *MiniportAdapterHandle)
{
    PNDIS_IO_WORK_ITEM_INTERNAL NdisWorkItem =
        (PNDIS_IO_WORK_ITEM_INTERNAL)ExAllocatePool2(0x40, 0x30, 0x6977444e);
    if (NdisWorkItem == NULL) {
        return NULL;
    }

    NdisWorkItem->SignatureOrType = 0x300110;
    NdisWorkItem->OwnerHandle = MiniportAdapterHandle;

    UCHAR HeaderType = MiniportAdapterHandle->Header.Type;
    PVOID TargetDeviceObject = NULL;
    PIO_WORKITEM AllocatedIoWorkItem = NULL;

    if (HeaderType == 0x11) {
        if (ndisReferenceMiniport(MiniportAdapterHandle, MPREF_API_IOWORKITEM) != 0x01) {
            goto fail_free;
        }
        TargetDeviceObject = MiniportAdapterHandle->DeviceObject;
        AllocatedIoWorkItem = IoAllocateWorkItem(TargetDeviceObject);
        NdisWorkItem->IoWorkItem = AllocatedIoWorkItem;
        if (AllocatedIoWorkItem == NULL) {
            ndisDereferenceMiniport(MiniportAdapterHandle, MPREF_API_IOWORKITEM);
            goto fail_free_no_deref;
        }
    }
    else if (HeaderType == 0x02) {
        int RefContext[2] = { 0 };
        if (!ndisReferenceRefEx((longlong)&MiniportAdapterHandle->ResetOpen, 3, RefContext)) {
            goto fail_free;
        }
        TargetDeviceObject = MiniportAdapterHandle->field4_0x20.Reserved4.Buffer;
        AllocatedIoWorkItem = IoAllocateWorkItem(TargetDeviceObject);
        NdisWorkItem->IoWorkItem = AllocatedIoWorkItem;
        if (AllocatedIoWorkItem == NULL) {
            ndisDereferenceDriver((_NDIS_M_DRIVER_BLOCK *)MiniportAdapterHandle, 0, MDRVREF_IOWORKITEM);
            return FUN_1400ee0c0();
        }
    }
    else if (HeaderType == 0x04) {
        int RefContext[2] = { 0 };
        if (!ndisReferenceRefEx((longlong)&MiniportAdapterHandle->ShortRef.ReferenceCount, 1, RefContext)) {
            goto fail_free;
        }
        TargetDeviceObject = MiniportAdapterHandle->BaseMiniport;
        AllocatedIoWorkItem = IoAllocateWorkItem(TargetDeviceObject);
        NdisWorkItem->IoWorkItem = AllocatedIoWorkItem;
        if (AllocatedIoWorkItem == NULL) {
            ndisDereferenceFilterDriver((_NDIS_FILTER_DRIVER_BLOCK *)MiniportAdapterHandle, 0, LWFDRV_IOWORKITEM);
            return FUN_1400ee0c0();
        }
    }
    else if (HeaderType == 0x09) {
        char *ContextBlock = MiniportAdapterHandle->MiniportAdapterContext;
        int RefContext[2] = { 0 };
        if (*ContextBlock == 0x02) {
            if (!ndisReferenceRefEx((longlong)(ContextBlock + 0x188), 4, RefContext)) {
                goto fail_free;
            }
            TargetDeviceObject = *(PVOID *)&MiniportAdapterHandle->field4_0x20;
            AllocatedIoWorkItem = IoAllocateWorkItem(TargetDeviceObject);
            NdisWorkItem->IoWorkItem = AllocatedIoWorkItem;
            if (AllocatedIoWorkItem == NULL) {
                ndisDereferenceDriver(ContextBlock, 0, MDRVREF_IOWORKITEMC);
                goto fail_free_no_deref;
            }
        }
        else if (*ContextBlock == 0x04) {
            if (!ndisReferenceRefEx((longlong)(ContextBlock + 0x48), 2, RefContext)) {
                goto fail_free;
            }
            TargetDeviceObject = *(PVOID *)&MiniportAdapterHandle->field4_0x20;
            AllocatedIoWorkItem = IoAllocateWorkItem(TargetDeviceObject);
            NdisWorkItem->IoWorkItem = AllocatedIoWorkItem;
            if (AllocatedIoWorkItem == NULL) {
                ndisDereferenceFilterDriver(ContextBlock, 0, LWFDRV_IOWORKITEMC);
                goto fail_free_no_deref;
            }
        }
        else {
            goto fail_free;
        }
    }
    else {
        goto fail_free;
    }

    if (TargetDeviceObject != NULL) {
        return NdisWorkItem;
    }
    if (NdisWorkItem == NULL) {
        return NULL;
    }

fail_free_no_deref:
fail_free:
    ExFreePoolWithTag(NdisWorkItem, 0);
    return NULL;
}
```

## 6. Campos Clave de `NDIS_IO_WORK_ITEM_INTERNAL`

|**Offset**|**Tamaño**|**Nombre / Tipo**|**Uso observado**|
|---|---|---|---|
|`+0x00`|4B|`DWORD SignatureOrType`|Inicializado a `0x300110`|
|`+0x04`|4B|`DWORD Padding04`|Alineación previa a punteros de 8 bytes en x64|
|`+0x08`|8B|`PVOID OwnerHandle`|Almacena `MiniportAdapterHandle` (`RDI`)|
|`+0x10`|8B|`PIO_WORKITEM IoWorkItem`|Almacena el retorno de `IoAllocateWorkItem`|
|`+0x18`|24B|`UCHAR Reserved18[0x18]`|Completa los `0x30` bytes del bloque asignado|

## 7. Hallazgos

|**#**|**Hallazgo**|**Tipo**|**Detalle**|
|---|---|---|---|
|1|Bloque interno de `0x30` bytes con tag `NDWi`|**Diseño NDIS**|Encapsula el `IO_WORKITEM` del kernel junto al handle dueño y firma `0x300110`|
|2|Adquisición de referencia previa a asignación|**Seguridad**|Evita _use-after-free_ si el objeto NDIS se descarga antes de correr el _work item_|
|3|Soporta 4 tipos de cabecera (`0x11`, `0x02`, `0x04`, `0x09`)|**Arquitectura**|Cubre miniport, driver miniport, filtro LWF y bloque de contexto asociado|
|4|Casts aparentes en ramas no-miniport|**Artefacto RE**|Ghidra muestra `_NDIS_MINIPORT_BLOCK *` en todas las ramas por el tipo del arg 1|
|5|Reutilización de `RAX`/`AL` en desensamblado|**Artefacto RE**|Nombres de variables asignados a `RAX`/`AL` aparecen en instrucciones no relacionadas|

## 8. Contexto de Ejecución

|**Propiedad**|**Valor**|
|---|---|
|Módulo origen|`NDIS.SYS` (PDB disponible)|
|Módulo destino|`rtwlane.sys` vía `PTR_NdisAllocateIoWorkItem_1404cd140` (`14007c15f`)|
|IRQL típico|`<= DISPATCH_LEVEL` (permite reservar recursos antes de diferir a `PASSIVE_LEVEL`)|
|Objeto creado|`PNDIS_IO_WORK_ITEM_INTERNAL` (handle opaco para el miniport)|

## 9. Funciones Vinculadas

### Llamada por (Caller directo)

| **Función / Punto**            | **Dirección / Enlace**    | **Relación**                                    | **Documentada en**                           |
| ------------------------------ | ------------------------- | ----------------------------------------------- | -------------------------------------------- |
| `rtwlane.sys` wrapper / caller | `14007c15f` / `1404cd140` | Invoca `NdisAllocateIoWorkItem` vía puntero IAT | `[[rtwlane_NdisAllocateIoWorkItem_wrapper]]` |

### Llama a (Callees directos)

|**Función**|**Módulo**|**Relación**|**Documentada en**|
|---|---|---|---|
|`ExAllocatePool2`|`NTOSKRNL`|Reserva `0x30` bytes con tag `'NDWi'` (`0x6977444e`)|(externa, kernel)|
|`ndisReferenceMiniport`|`NDIS.SYS`|Toma referencia `MPREF_API_IOWORKITEM` en tipo `0x11`|(interna NDIS)|
|`IoAllocateWorkItem`|`NTOSKRNL`|Crea el `IO_WORKITEM` del kernel asociado al dispositivo|(externa, kernel)|
|`ndisReferenceRefEx`|`NDIS.SYS`|Toma referencia extendida en tipos `0x02`, `0x04`, `0x09`|(interna NDIS)|
|`ExFreePoolWithTag`|`NTOSKRNL`|Libera `NdisWorkItem` en rutas de fallo|(externa, kernel)|

## 10. Preguntas

### ¿En qué campo del contexto del adaptador guarda `rtwlane.sys` el `PNDIS_IO_WORK_ITEM_INTERNAL` devuelto?

**[PENDIENTE]** Revisar el _wrapper_ en `14007c15f` y sus `XREFs` en `rtwlane.sys`.

  

### ¿Qué rutina de `rtwlane.sys` se encola con este _work item_ y qué tarea de `PASSIVE_LEVEL` ejecuta?

**[PENDIENTE]** Trazar hacia arriba desde los llamantes del _wrapper_ hacia `NdisQueueIoWorkItem` / `NdisFreeIoWorkItem`.

  

_Última actualización: análisis estático con Ghidra 12.1.4 + PDB de `NDIS.SYS`._