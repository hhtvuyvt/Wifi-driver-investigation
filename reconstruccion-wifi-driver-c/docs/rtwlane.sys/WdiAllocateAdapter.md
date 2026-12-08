---
tags:
  - driver
  - realtek
  - function
  - wdi
  - wifi
aliases:
  - WdiAllocateAdapter, sub_140055FF0, AllocateAdapterHandler
status: complete
confidence: high
---
# WdiAllocateAdapter

Handler WDI `AllocateAdapterHandler` — crea e inicializa el contexto del adaptador Wi-Fi (`PWIFI_ADAPTER`), configura propiedades del dispositivo y WDF, detecta y prepara el hardware/bus PCI, crea hilos de trabajo y *work items* (incluyendo [[InitPlatformWorkItemsAndTimers]]), rellena la estructura de salida `OutContext` y ejecuta `RtRollbackAndCleanupAdapterResources` ante cualquier fallo.

> **[HECHO]** El bloque principal del adaptador (`PWIFI_ADAPTER`) tiene **8,502,928 bytes (`0x81B690`)**. Los accesos a offsets altos (como `+0x62CF00` o `+0x8181A4`) o subestructuras de plataforma/HAL (`Adapter->HalData` y `*(Adapter->Pad_698 + 0x40)`) reflejan la amplitud del contexto del adaptador y la representación plana de Ghidra.

---

## 1. Firma y Convención

```c
NDIS_STATUS __fastcall WdiAllocateAdapter(
    NDIS_HANDLE MiniportAdapterHandle,   // RCX
    PVOID       WdiParams,               // RDX (parámetros WDI)
    PVOID       WdiAdapterContext,       // R8  (contiene ResourceList en +0x08)
    PVOID       WdiCharacteristics,      // R9  (WdiVersion en +0x04)
    PVOID       OutContext               // Stack (estructura de salida WDI)
);
````

**Retorna:** `NDIS_STATUS` (`0` / `STATUS_SUCCESS` o código de error NDIS/NTSTATUS). **Registrado como:** `AllocateAdapterHandler` en [[RtwRegisterMiniportWrapper]] (`NdisMRegisterWdiMiniportDriver`). **Llamado por:** Framework WDI / NDIS durante la creación del adaptador.

  

## 2. Mapa de Control de Flujo

Mermaid

```
flowchart TD
    Start(["<b>WdiAllocateAdapter</b><br/>(MiniportAdapterHandle, WdiParams, WdiAdapterContext, WdiCharacteristics, OutContext)"])
    Start --> Log24["<b>LogSimple(0x18)</b><br/>Inicio"]
    Log24 --> Alloc["<b>FUN_140030cd4()</b><br/>Recurso inicial"]
    Alloc --> Counter["++DAT_140a7c2d0.Count<br/>DAT_140a7c2d0.Handle = v8"]
    Counter --> ETW{"g_InitState<br/>> 4?"}
    ETW -->|"SÍ"| ETWReport["<b>EtwWriteWrapper</b><br/>WdiCharacteristics+4"]
    ETW -->|"NO"| AllocCtx
    ETWReport --> AllocCtx
    AllocCtx["<b>AllocateAdapterContext</b><br/>(&Adapter, MiniportAdapterHandle)<br/>~8.5 MB (0x81b690)"]
    AllocCtx --> AllocOK{"Status == 0?"}
    AllocOK -->|"FAIL"| Cleanup
    AllocOK -->|"OK"| State1["<b>Paso 1</b><br/>LargeZeroBuffer[0x1fc] = '1'<br/>ZeroBuffer(LargeZeroBuffer+0x200, 2000)"]
    State1 --> GetVer["<b>NdisGetVersion()</b><br/>HalSubCtx->NdisVersionInitFlag |= 1<br/>HalSubCtx->NdisVersion = ver"]
    GetVer --> WdiVer["<b>Check WDI version</b><br/>WdiVersion = *(WdiCharacteristics+4)<br/>if WdiVersion < 0x10109: LogEventDword(0x1a)"]
    WdiVer --> GetDev["<b>NdisMGetDeviceProperty</b><br/>PDO, FDO, NextDO<br/>DeviceStackDepth = NextDO->StackSize + 1"]
    GetDev --> WdfCreate["<b>WDF / FuncTable</b><br/>(*DAT_140a7ca90)(...)"]
    WdfCreate --> WdfOK{"status < 0?"}
    WdfOK -->|"FAIL"| Log27["<b>LogEventNoName(0x1b)</b>"]
    Log27 --> Cleanup
    WdfOK -->|"OK"| Log28["<b>LogEventNoName(0x1c)</b>"]
    Log28 --> State3["<b>Paso 3</b><br/>FUN_140030340(Adapter)<br/>FUN_14000fd6c(Adapter)<br/>FUN_14000cc80(Adapter)"]
    State3 --> Init1["<b>FUN_140045424(Adapter)</b><br/>Init HW step 1"]
    Init1 --> Init1OK{"Status == 0?"}
    Init1OK -->|"FAIL"| Log29["<b>LogEventNoName(0x1d)</b>"] --> Cleanup
    Init1OK -->|"OK"| Config["<b>N6PciFindAdapter</b><br/>(Adapter, *(SavedWdiContext+8), &ErrorCode, &ErrorValue)"]
    Config --> ConfigOK{"Status == 0?"}
    ConfigOK -->|"FAIL"| Log30["<b>LogEventNoName(0x1e)</b>"] --> Cleanup
    ConfigOK -->|"OK"| State11["<b>Paso 0x0b (11)</b>"]
    State11 --> PcICheck{"Adapter->HardwareChipType<br/>== 0x39?"}
    PcICheck -->|"SÍ"| N6Check{"FUN_140199404()<br/>== 1?"}
    N6Check -->|"SÍ"| Log31["<b>LogSimple(0x1f)</b>"]
    Log31 --> FailPCI
    PcICheck -->|"NO"| PreCheck
    N6Check -->|"NO"| PreCheck
    PreCheck["<b>FUN_1400f72e4(Adapter, HardwareChipType)</b><br/>Resource availability check"]
    PreCheck --> PreOK{"== 1?"}
    PreOK -->|"SÍ"| Log32["<b>LogSimple(0x20)</b><br/>Status = -0x3fffff66"]
    Log32 --> Cleanup
    PreOK -->|"NO"| Init2["<b>FUN_140196ca0(Adapter)</b><br/>Stub_DevicePnP_CancelOidHandler()<br/>FUN_1400f7be8(&Adapter->MiniportAdapterHandle)"]
    Init2 --> State4["<b>Paso 4</b>"]
    State4 --> InitHW["<b>RtwInitHardwarePhase4(Adapter)</b>"]
    InitHW --> InitHWOK{"Status == 0?"}
    InitHWOK -->|"FAIL"| Log33["<b>LogEventNoName(0x21)</b>"] --> Cleanup
    InitHWOK -->|"OK"| Init3["<b>Init components</b><br/>FUN_140199e7c(Adapter)<br/>HalSubCtx->MagicValue_13DC = 0x926<br/>FUN_140010ea8 / 04c4b8 / 47955c"]
    Init3 --> Cond1{"Pad_62CF00[0x2af]<br/>!= 0?"}
    Cond1 -->|"SÍ"| Cond1Act["FUN_14016128c(Adapter)"]
    Cond1 -->|"NO"| Cond2
    Cond1Act --> Cond2
    Cond2{"Pad_62CF00[0x2b5..0x2b7]<br/>!= 0?"}
    Cond2 -->|"SÍ"| Cond2Act["FUN_14015fa2c(Adapter)"]
    Cond2 -->|"NO"| Cond3
    Cond2Act --> Cond3
    Cond3{"Pad_62CF00[0x2b1..0x2b2]<br/>!= 0?"}
    Cond3 -->|"SÍ"| Cond3Act["FUN_1401625d0(Adapter)"]
    Cond3 -->|"NO"| Init4
    Cond3Act --> Init4
    Init4["<b>FUN_1400f7ff8(Adapter)</b><br/>Pre-PCI check"]
    Init4 --> PciCheck{"*(subEntry+0x20) == 1<br/>&& FUN_140112328() != 0?"}
    PciCheck -->|"SÍ"| Log34["<b>LogNamedEvent(0x22)</b><br/>'N6PciWdiAllocateAdapter'"]
    Log34 --> FailPCI
    PciCheck -->|"NO"| Init5["<b>More inits</b><br/>FUN_1400f4848 / 0b1458 / 1d9c54 /<br/>4796f0 / 47c004 / 0469a8 /<br/>(*Adapter->VirtualCallTable)() / FUN_140030154"]
    Init5 --> Threads["<b>Crear Threads & Work Items</b>"]
    Threads --> RxThread["<b>RxHandleInterruptThread</b><br/>if Pad_62CF00[600] != 0:<br/>RtCreateWorkerThread(..., Pad_8181A4+0x122c, ..., 2000, 0)<br/>FUN_14047b790(...)"]
    RxThread --> IntThread["<b>InterruptThread</b><br/>if Pad_8181A4[0x128c] != 0:<br/>RtCreateWorkerThread(..., Pad_8181A4+0x1294, ..., 2000, 0)"]
    IntThread --> WorkItems["<b>InitPlatformWorkItemsAndTimers(Adapter)</b><br/>FUN_1404817e8(Adapter)"]
    WorkItems --> State13["<b>Paso 0x0d (13)</b><br/>FUN_140041fe4(Adapter)"]
    State13 --> FinalOK{"Status == 0?"}
    FinalOK -->|"FAIL"| Log35["<b>LogSimple(0x23)</b>"] --> Cleanup
    FinalOK -->|"OK"| State7["<b>Paso 7</b><br/>Check Adapter->PnPFlag_ADD"]
    State7 --> PnpCheck{"Adapter->PnPFlag_ADD<br/>== 0?"}
    PnpCheck -->|"NO"| Log36["<b>LogSimple(0x24)</b>"] --> FailPCI
    PnpCheck -->|"SÍ"| Success["<b>ÉXITO</b><br/>InitializePlatformWorkItem(PnpWorkItem)<br/>TaskThread & PropertyThread<br/>OutContext = {0x1c029e, Adapter, 0x140, 5}<br/>Adapter->IsActive_EEA = 1<br/>LogSimple(0x25)"]
    FailPCI["<b>FAIL PCI / WDI</b><br/>UNK_140a7ddd8 |= 0x10 (si chip 0x39)<br/>Status = -0x3ffefffa / -0x3fffffff"]
    FailPCI --> Cleanup
    Cleanup["<b>Cleanup</b><br/>LogSimple(0x26)<br/>ETW report (g_InitState > 1)<br/>Snapshot desde Adapter[1].Pad_A4+0x24<br/>RtRollbackAndCleanupAdapterResources(Adapter, &CleanupSnapshot)"]
    Cleanup --> End(["return Status"])
```

## 3. Secuencia de Pasos / State Machine

En el pseudocódigo de Ghidra, los pasos se registran de forma secuencial en `Adapter[1].Pad_A4 + (ulonglong)Adapter[1].Pad_A4[0x24] * 4 + 0x28` incrementando `Adapter[1].Pad_A4[0x24]` (a diferencia de la nota previa que indicaba `0x81B55C` como array `ULONG`):

  

|**Orden**|**Valor**|**Después de**|**Descripción**|
|---|---|---|---|
|1|`1` (`0x01`)|`AllocateAdapterContext` + `ZeroBuffer`|Contexto principal reservado y preparado|
|2|`3` (`0x03`)|`FUN_140030340` / `0fd6c` / `0cc80`|Inicialización previa a configuración de bus/HW|
|3|`11` (`0x0b`)|`N6PciFindAdapter`|Detección/configuración PCI completada|
|4|`4` (`0x04`)|`FUN_1400f7be8` / antes de `RtwInitHardwarePhase4`|Fase de preparación de hardware|
|5|`13` (`0x0d`)|`InitPlatformWorkItemsAndTimers`|_Work items_ y _timers_ de plataforma inicializados|
|6|`7` (`0x07`)|`FUN_140041fe4` (`Status == 0`)|Verificación final previa a `PnpWorkItem` y hilos WDI|

## 4. Hilos y _Work Items_ Creados

|**Objeto**|**Rutina / Callback**|**Contexto / Handle**|**Stack**|**Prioridad**|**Condición / Notas**|
|---|---|---|---|---|---|
|`RxHandleInterruptThread`|`RxHandleInterruptThreadProc`|`Adapter->Pad_8181A4 + 0x122c`|`2000`|`1`|Si `Adapter->Pad_62CF00[600] != 0`; seguido de `FUN_14047b790`|
|`InterruptThread`|`InterruptThreadProc`|`Adapter->Pad_8181A4 + 0x1294`|`2000`|`1`|Si `Adapter->Pad_8181A4[0x128c] != 0`|
|`PnpWorkItem`|`PnpWorkItemCallback`|`Adapter->Pad_A4 + 0x314`|—|—|Creado vía `InitializePlatformWorkItem` si `Adapter->PnPFlag_ADD == 0`|
|`TaskThread`|`WdiTaskThreadProc`|`PlatformSubCtx + 0xe08`|`0`|`1`|Creado tras `PnpWorkItem`; seguido de `FUN_14047b3f8`|
|`PropertyThread`|`WdiPropertyThreadProc`|`PlatformSubCtx + 0xe68`|`0`|`1`|Creado tras `TaskThread`; seguido de `FUN_14047b3f8`|

> **[HECHO]** `RtCreateWorkerThread` crea los hilos del adaptador y `InitializePlatformWorkItem` configura el _work item_ de PnP pasando `Adapter` como contexto.
> 
>   

## 5. PnP Work Item y Versiones NDIS / WDI

C

```
if (Adapter->PnPFlag_ADD == '\0') {
    InitializePlatformWorkItem(
        Adapter,
        (PRTW_WORK_ITEM_CTX)(Adapter->Pad_A4 + 0x314),
        PnpWorkItemCallback,
        Adapter,
        "PnpWorkItem");
}
```

C

```
HalSubCtx = Adapter->HalData;
HalSubCtx->NdisVersionInitFlag |= 1;
HalSubCtx->NdisVersion = NdisGetVersion();

WdiVersion = *(ULONG *)((longlong)WdiCharacteristics + 4);
if (WdiVersion < 0x10109) {
    LogEventDword(g_TraceProvider->ContextPtr, 0x1a, &DAT_1404d39a0, WdiVersion);
}
*(ULONG *)((longlong)PlatformSubCtx + 0x1268) = WdiVersion;
HalSubCtx->NdisVersion = 0x60032;
```

> **[HECHO]** Si `WdiVersion < 0x10109` (`1.1.9`), se emite un registro de advertencia (`0x1a`) sin abortar por ese motivo únicamente, y se fija `0x60032` (NDIS 6.50) en `HalSubCtx->NdisVersion`.
> 
>   

## 6. Device Objects y WDF

C

```
Adapter->MiniportAdapterHandle = MiniportAdapterHandle;
NdisMGetDeviceProperty(
    MiniportAdapterHandle,
    &Adapter->PhysicalDeviceObject,
    &Adapter->FunctionalDeviceObject,
    &Adapter->NextDeviceObject);

Adapter->DeviceStackDepth = Adapter->NextDeviceObject->StackSize + '\x01';
```

> **[HECHO]** `NdisMGetDeviceProperty` obtiene los punteros de dispositivo (`PDO`, `FDO`, `NextDO`) y `DeviceStackDepth` suma `1` al `StackSize` del `NextDeviceObject`.
> 
>   

## 7. Condicionales de Init (Flags)

C

```
// Condicional 1: Adapter->Pad_62CF00[0x2af]
if (Adapter->Pad_62CF00[0x2af] != '\0') {
    FUN_14016128c((longlong)Adapter);
}

// Condicional 2: Adapter->Pad_62CF00[0x2b5..0x2b7]
if ((Adapter->Pad_62CF00[0x2b5] != '\0') ||
    (Adapter->Pad_62CF00[0x2b6] != '\0') ||
    (Adapter->Pad_62CF00[0x2b7] != '\0')) {
    FUN_14015fa2c((longlong)Adapter);
}

// Condicional 3: Adapter->Pad_62CF00[0x2b1..0x2b2]
if ((Adapter->Pad_62CF00[0x2b1] != '\0') || (Adapter->Pad_62CF00[0x2b2] != '\0')) {
    FUN_1401625d0((longlong)Adapter);
}

// Condicional 4: HalSubCtx->PostInitExtraFlag
if (HalSubCtx->PostInitExtraFlag != '\0') {
    FUN_14007646c((longlong)Adapter);
}
```

> **[HIPÓTESIS]** Flags de capacidades o configuraciones de hardware/protocolo evaluadas durante la inicialización.
> 
>   

## 8. Validaciones PCI / WDI y Códigos de Error

C

```
if ((Adapter->HardwareChipType == 0x39) &&
    ((int)FUN_140199404(&Adapter->MiniportAdapterHandle) == 1)) {
    LogSimple(g_TraceProvider->ContextPtr, 0x1f, &DAT_1404d39a0);
    UNK_140a7ddd8._8_4_ = UNK_140a7ddd8._8_4_ | 0x10;
    Status = -0x3ffefffa; // 0xC0010006
}

if ((*(char *)(subEntry + 0x20) == '\x01') &&
    ((int)FUN_140112328((longlong)Adapter) != 0)) {
    LogNamedEvent(g_TraceProvider->ContextPtr, 0x22, &DAT_1404d39a0, "N6PciWdiAllocateAdapter");
    Status = -0x3fffffff; // 0xC0000001
}
```

> **[HECHO]** La cadena `"N6PciWdiAllocateAdapter"` y `N6PciFindAdapter` confirman la ruta PCI sobre NDIS 6 / WDI. Los valores negativos en la decompilación (`-0x3ffefffa`, `-0x3fffff66`, `-0x3fffffff`) corresponden a constantes `NTSTATUS` / NDIS interpretadas con signo de 32 bits.
> 
>   

## 9. Parámetros de Salida (`OutContext`)

C

```
*(undefined4 *)OutContext = 0x1c029e;
*(undefined4 *)((longlong)OutContext + 0x10) = 0x140;
*(undefined4 *)((longlong)OutContext + 0x18) = 5;
*(PWIFI_ADAPTER *)((longlong)OutContext + 8) = Adapter;
Adapter->IsActive_EEA = '\x01';
```

> **[HECHO]** `OutContext` recibe la cabecera/identificador `0x1c029e`, el puntero `Adapter` en `+0x08`, `0x140` en `+0x10` y `5` en `+0x18`, mientras `Adapter->IsActive_EEA` se marca en `1`.
> 
>   

## 10. Cleanup y State Snapshot

C

```
if (Adapter != NULL) {
    local_e8 = *(undefined8 *)(Adapter[1].Pad_A4 + 0x24);
    uStack_e0 = *(undefined8 *)(Adapter[1].Pad_A4 + 0x2c);
    local_b0 = *(undefined4 *)(Adapter[1].Pad_A4 + 0x5c);
    local_d8 = *(undefined8 *)(Adapter[1].Pad_A4 + 0x34);
    uStack_d0 = *(undefined8 *)(Adapter[1].Pad_A4 + 0x3c);
    local_c8 = *(undefined4 *)(Adapter[1].Pad_A4 + 0x44);
    uStack_c4 = *(undefined4 *)(Adapter[1].Pad_A4 + 0x48);
    uStack_c0 = *(undefined4 *)(Adapter[1].Pad_A4 + 0x4c);
    uStack_bc = *(undefined4 *)(Adapter[1].Pad_A4 + 0x50);
    local_b8 = *(undefined8 *)(Adapter[1].Pad_A4 + 0x54);
    RtRollbackAndCleanupAdapterResources(Adapter, &local_e8);
}
```

> **[HECHO]** Si `Adapter != NULL` en la ruta de salida/error, se empaqueta un bloque desde `Adapter[1].Pad_A4 + 0x24` (`0x3c` bytes cubiertos) y se pasa a `RtRollbackAndCleanupAdapterResources`.
> 
>   

## 11. Renombrado y Retipado Sugerido

- **Parámetros:**
    
    - `MiniportAdapterHandle` (`NDIS_HANDLE`)
        
    - `WdiParams` (`PVOID`)
        
    - `WdiAdapterContext` (`PVOID`)
        
    - `WdiCharacteristics` (`PVOID`)
        
    - `OutContext` (`PVOID`)
        
- **Variables locales:**
    
    - `Adapter` (`PWIFI_ADAPTER`) — contexto principal del adaptador
        
    - `HalSubCtx` (`PWIFI_ADAPTER_SUB_648`) — `Adapter->HalData`
        
    - `PlatformSubCtx` (`PVOID`) — `*(PVOID *)(Adapter->Pad_698 + 0x40)` (subcontexto de plataforma / `+0x648`)
        
    - `SavedWdiContext` (`PVOID`) — copia de `WdiAdapterContext` (`ResourceList` en `+0x08`)
        
    - `WdiVersion` (`ULONG`) — versión leída desde `WdiCharacteristics + 4`
        
    - `Status` (`NDIS_STATUS`) — estado unificado de retorno
        
    - `ErrorCode` / `ErrorValue` (`int`) — salidas pasadas a `N6PciFindAdapter` y `FUN_1400f4848`
        
    - `CleanupSnapshot` — bloque en pila (`local_e8`..`local_b0`) pasado a `RtRollbackAndCleanupAdapterResources`
        

## 12. Pseudocódigo Limpio y Retipado

C

```
NDIS_STATUS WdiAllocateAdapter(
    NDIS_HANDLE MiniportAdapterHandle,
    PVOID       WdiParams,
    PVOID       WdiAdapterContext,
    PVOID       WdiCharacteristics,
    PVOID       OutContext)
{
    PWIFI_ADAPTER         Adapter = NULL;
    PWIFI_ADAPTER_SUB_648 HalSubCtx = NULL;
    PVOID                 PlatformSubCtx = NULL;
    PVOID                 SavedWdiContext = WdiAdapterContext;
    NDIS_STATUS           Status = 0;
    ULONG                 WdiVersion = 0;
    int                   ErrorValue = 0;
    int                   ErrorCode = 0;

    if ((g_TraceProvider != (CUSTOM_DEVICE_LOGGING_CONTEXT *)&g_TraceProvider) &&
        ((g_TraceProvider->KeywordMask & 2) != 0)) {
        LogSimple(g_TraceProvider->ContextPtr, 0x18, &DAT_1404d39a0);
    }

    DAT_140a7c2d0._0_8_ = FUN_140030cd4();
    DAT_140a7c2d0._8_4_ = DAT_140a7c2d0._8_4_ + 1;

    if (4 < g_InitState) {
        ULONG versionArg = *(ULONG *)((longlong)WdiCharacteristics + 4);
        /* EtwWriteWrapper con versionArg */
    }

    Status = AllocateAdapterContext(&Adapter, MiniportAdapterHandle);
    if (Status != 0) {
        Adapter = NULL;
        goto CLEANUP;
    }

    Adapter->LargeZeroBuffer[0x1fc] = '1';
    ZeroBuffer(Adapter->LargeZeroBuffer + 0x200, 2000);
    /* Registro de paso 1 en Adapter[1].Pad_A4 */

    HalSubCtx = Adapter->HalData;
    HalSubCtx->NdisVersionInitFlag |= 1;
    HalSubCtx->NdisVersion = NdisGetVersion();

    PlatformSubCtx = *(PVOID *)(Adapter->Pad_698 + 0x40);
    *(undefined8 *)((longlong)PlatformSubCtx + 0x1260) = 0;
    *(PVOID *)((longlong)PlatformSubCtx + 0xdf8) = WdiCharacteristics;

    WdiVersion = *(ULONG *)((longlong)WdiCharacteristics + 4);
    if ((WdiVersion < 0x10109) &&
        (g_TraceProvider != (CUSTOM_DEVICE_LOGGING_CONTEXT *)&g_TraceProvider) &&
        (2 < g_TraceProvider->Level) && ((g_TraceProvider->KeywordMask & 2) != 0)) {
        LogEventDword(g_TraceProvider->ContextPtr, 0x1a, &DAT_1404d39a0, WdiVersion);
    }
    *(ULONG *)((longlong)PlatformSubCtx + 0x1268) = WdiVersion;
    HalSubCtx->NdisVersion = 0x60032;

    Adapter->MiniportAdapterHandle = MiniportAdapterHandle;
    NdisMGetDeviceProperty(
        MiniportAdapterHandle,
        &Adapter->PhysicalDeviceObject,
        &Adapter->FunctionalDeviceObject,
        &Adapter->NextDeviceObject);
    Adapter->DeviceStackDepth = Adapter->NextDeviceObject->StackSize + 1;

    /* Creación de objeto WDF y fases previas a PCI */
    FUN_140030340((longlong)Adapter);
    FUN_14000fd6c((longlong)Adapter);
    FUN_14000cc80((longlong)Adapter);

    Status = FUN_140045424((ulonglong)Adapter);
    if (Status != 0) goto CLEANUP;

    Status = N6PciFindAdapter(
        Adapter,
        *(PNDIS_RESOURCE_LIST *)((longlong)SavedWdiContext + 8),
        &ErrorCode,
        &ErrorValue);
    if (Status != 0) goto CLEANUP;

    if ((Adapter->HardwareChipType == 0x39) &&
        ((int)FUN_140199404(&Adapter->MiniportAdapterHandle) == 1)) {
        UNK_140a7ddd8._8_4_ |= 0x10;
        Status = -0x3ffefffa;
        goto CLEANUP;
    }

    if (HalSubCtx->InterruptThreadEnableFlag != '\0') {
        Adapter->Pad_8181A4[0x128c] = '\x01';
        Adapter->Pad_8181A4[0x12fc] = HalSubCtx->InterruptConfigByte;
    }

    if (FUN_1400f72e4((longlong)Adapter, Adapter->HardwareChipType)) {
        Status = -0x3fffff66;
        goto CLEANUP;
    }

    FUN_140196ca0((longlong)Adapter);
    Stub_DevicePnP_CancelOidHandler();
    FUN_1400f7be8(&Adapter->MiniportAdapterHandle);

    Status = (NDIS_STATUS)RtwInitHardwarePhase4(Adapter);
    if (Status != 0) goto CLEANUP;

    FUN_140199e7c((longlong)Adapter);
    HalSubCtx->MagicValue_13DC = 0x926;
    FUN_140010ea8((longlong)Adapter);
    FUN_14004c4b8((longlong)Adapter);
    FUN_14047955c((longlong)Adapter);

    /* Inicializaciones condicionales de capacidades */
    if (Adapter->Pad_62CF00[0x2af] != '\0') FUN_14016128c((longlong)Adapter);
    if (Adapter->Pad_62CF00[0x2b5] != '\0' ||
        Adapter->Pad_62CF00[0x2b6] != '\0' ||
        Adapter->Pad_62CF00[0x2b7] != '\0') {
        FUN_14015fa2c((longlong)Adapter);
    }
    if (Adapter->Pad_62CF00[0x2b1] != '\0' || Adapter->Pad_62CF00[0x2b2] != '\0') {
        FUN_1401625d0((longlong)Adapter);
    }

    FUN_1400f7ff8((longlong)Adapter);

    {
        longlong subEntry = *(longlong *)((longlong)PlatformSubCtx + 0x88c8);
        if ((*(char *)(subEntry + 0x20) == '\x01') &&
            ((int)FUN_140112328((longlong)Adapter) != 0)) {
            LogNamedEvent(g_TraceProvider->ContextPtr, 0x22, &DAT_1404d39a0, "N6PciWdiAllocateAdapter");
            Status = -0x3fffffff;
            goto CLEANUP;
        }
        FUN_1400f4848((longlong)Adapter, subEntry, (undefined *)&ErrorCode, (char *)&ErrorValue);
    }

    FUN_1400b1458((longlong)Adapter);
    FUN_1401d9c54(Adapter);
    FUN_1404796f0((longlong)Adapter);
    FUN_14047c004((longlong)Adapter);
    FUN_1400469a8((longlong)Adapter);
    (*Adapter->VirtualCallTable)();
    FUN_140030154((longlong)Adapter);

    if (Adapter->Pad_62CF00[600] != '\0') {
        RtCreateWorkerThread(
            Adapter, (undefined8 *)(Adapter->Pad_8181A4 + 0x122c),
            RxHandleInterruptThreadProc, "RxHandleInterruptThread", 1, 2000, 0);
        FUN_14047b790((longlong)Adapter, (longlong)(Adapter->Pad_8181A4 + 0x122c), '\0', 0);
    }

    if (Adapter->Pad_8181A4[0x128c] != '\0') {
        RtCreateWorkerThread(
            Adapter, (undefined8 *)(Adapter->Pad_8181A4 + 0x1294),
            InterruptThreadProc, "InterruptThread", 1, 2000, 0);
    }

    InitPlatformWorkItemsAndTimers(Adapter);
    FUN_1404817e8((longlong)Adapter);

    Status = (NDIS_STATUS)FUN_140041fe4((longlong)Adapter);
    if (Status != 0) goto CLEANUP;

    if (Adapter->PnPFlag_ADD == '\0') {
        InitializePlatformWorkItem(
            Adapter, (PRTW_WORK_ITEM_CTX)(Adapter->Pad_A4 + 0x314),
            PnpWorkItemCallback, Adapter, "PnpWorkItem");

        Adapter->Pad_3EC[0x34] = '\x01';
        RtCreateWorkerThread(
            Adapter, (undefined8 *)((longlong)PlatformSubCtx + 0xe08),
            WdiTaskThreadProc, "TaskThread", 1, 0, 0);
        FUN_14047b3f8((longlong)Adapter, (longlong)PlatformSubCtx + 0xe08, '\0', 0);

        RtCreateWorkerThread(
            Adapter, (undefined8 *)((longlong)PlatformSubCtx + 0xe68),
            WdiPropertyThreadProc, "PropertyThread", 1, 0, 0);
        FUN_14047b3f8((longlong)Adapter, (longlong)PlatformSubCtx + 0xe68, '\0', 0);

        if (HalSubCtx->PostInitExtraFlag != '\0') {
            FUN_14007646c((longlong)Adapter);
        }

        *(undefined4 *)OutContext = 0x1c029e;
        *(undefined4 *)((longlong)OutContext + 0x10) = 0x140;
        *(undefined4 *)((longlong)OutContext + 0x18) = 5;
        *(PWIFI_ADAPTER *)((longlong)OutContext + 8) = Adapter;
        Adapter->IsActive_EEA = '\x01';
        return Status;
    }

    Status = -0x3ffefffa;

CLEANUP:
    if (Adapter != NULL) {
        RtRollbackAndCleanupAdapterResources(Adapter, &CleanupSnapshot);
    }
    return Status;
}
```

## 13. Tabla de Eventos ETW / Log

|**Tag (Hex)**|**Dec**|**Función**|**Contexto / Ruta**|
|---|---|---|---|
|`0x18`|24|`LogSimple`|Inicio de `WdiAllocateAdapter`|
|`0x19`|25|`LogEventDword`|Traza de `WdiCharacteristics + 4` tras inicializar contexto|
|`0x1a`|26|`LogEventDword`|Advertencia si `WdiVersion < 0x10109`|
|`0x1b`|27|`LogEventNoName`|Error en llamada WDF (`DAT_140a7ca90 < 0`)|
|`0x1c`|28|`LogEventNoName`|Éxito en llamada WDF (`DAT_140a7ca90 >= 0`)|
|`0x1d`|29|`LogEventNoName`|Error en `FUN_140045424`|
|`0x1e`|30|`LogEventNoName`|Error en `N6PciFindAdapter`|
|`0x1f`|31|`LogSimple`|Fallo en chequeo de chip `0x39` (`FUN_140199404 == 1`)|
|`0x20`|32|`LogSimple`|Fallo en chequeo previo de recursos (`FUN_1400f72e4 == 1`)|
|`0x21`|33|`LogEventNoName`|Error en `RtwInitHardwarePhase4`|
|`0x22`|34|`LogNamedEvent`|Error `"N6PciWdiAllocateAdapter"` (`FUN_140112328 != 0`)|
|`0x23`|35|`LogSimple`|Error en `FUN_140041fe4`|
|`0x24`|36|`LogSimple`|`Adapter->PnPFlag_ADD != 0`|
|`0x25`|37|`LogSimple`|Inicialización completada con éxito|
|`0x26`|38|`LogSimple`|Ruta de salida por fallo / limpieza|

## 14. Estructura del Adaptador (Campos Observados en Esta Función)

> **[HECHO]** Tamaño total de `WIFI_ADAPTER` / `RTW_ADAPTER_CTX`: **8,502,928 bytes (`0x81b690`)**. Los campos listados abajo reflejan los miembros y _pads_ ya tipados o referenciados en `WdiAllocateAdapter` sin forzar _offsets_ contradictorios.
> 
>   

C

```
typedef struct _WIFI_ADAPTER {
    NDIS_HANDLE           MiniportAdapterHandle;
    PDEVICE_OBJECT        PhysicalDeviceObject;
    PDEVICE_OBJECT        FunctionalDeviceObject;
    PDEVICE_OBJECT        NextDeviceObject;
    UCHAR                 DeviceStackDepth;
    PWIFI_ADAPTER_SUB_648 HalData;
    PVOID                 VirtualCallTable;
    UCHAR                 PnPFlag_ADD;
    UCHAR                 IsActive_EEA;
    UCHAR                 Pad_A4[0x...];
    UCHAR                 Pad_3EC[0x...];
    UCHAR                 Pad_698[0x...];
    UCHAR                 Pad_62CF00[0x...];
    UCHAR                 Pad_8181A4[0x...];
    UCHAR                 LargeZeroBuffer[0x...];
} WIFI_ADAPTER, *PWIFI_ADAPTER;
```

## 15. Hallazgos

|**#**|**Hallazgo**|**Tipo**|**Detalle**|
|---|---|---|---|
|1|**Estructura de 8,502,928 bytes (`0x81b690`)**|Arquitectura|Contexto principal del adaptador con subestructuras de plataforma/HAL|
|2|**Registro secuencial de pasos de init**|Diseño|Escribe pasos `1`, `3`, `11`, `4`, `13` y `7` en `Adapter[1].Pad_A4`|
|3|**Hilos y _work items_ del adaptador**|Arquitectura|Crea hilos RX, interrupción, tareas y propiedades, además de `PnpWorkItem` e `InitPlatformWorkItemsAndTimers`|
|4|**Validaciones PCI / WDI**|Hardware/Bus|Combina `N6PciFindAdapter`, chequeo de chip `0x39` y validación `"N6PciWdiAllocateAdapter"`|
|5|**Chequeo de versión WDI (`0x10109`)**|Compatibilidad|Emite advertencia `0x1a` si la versión es menor a `0x10109` y fija `0x60032` en `HalSubCtx->NdisVersion`|
|6|**Llamada virtual en el adaptador**|Despacho|Invoca `(*Adapter->VirtualCallTable)()` tras inicializar los módulos principales|
|7|**Bloques condicionales de capacidades**|Configuración|Evalúa flags en `Adapter->Pad_62CF00` y `HalSubCtx->PostInitExtraFlag`|
|8|**_Rollback_ con _snapshot_**|Limpieza|Invoca `RtRollbackAndCleanupAdapterResources` pasando un bloque extraído de `Adapter[1].Pad_A4 + 0x24`|

## 16. Preguntas Pendientes

- **¿Qué hace exactamente cada función de inicialización llamada en `WdiAllocateAdapter`?** Prioridades: `AllocateAdapterContext`, `N6PciFindAdapter`, `RtwInitHardwarePhase4`, `RxHandleInterruptThreadProc` e `InitPlatformWorkItemsAndTimers`.
    
- **¿Qué rutina reside en `Adapter->VirtualCallTable`?** Verificar cómo se puebla ese puntero durante la inicialización[cite: 1].
    
- **¿Qué significan los flags en `Adapter->Pad_62CF00` (`+0x2af`, `+0x2b1..+0x2b2`, `+0x2b5..+0x2b7`, `[600]`) y `Adapter->Pad_8181A4` (`+0x128c`)?**[cite: 1]
    
- **¿Cómo procesa `RtRollbackAndCleanupAdapterResources` el _snapshot_ y qué recursos libera?**[cite: 1]
    

## 17. Funciones Vinculadas

### Llamadores / Registro

|**Función**|**Dirección / Referencia**|**Relación**|
|---|---|---|
|NDIS / Framework WDI|`ndis.sys`|Invoca `AllocateAdapterHandler` al crear el adaptador|
|[[RtwRegisterMiniportWrapper]]|—|Registra `WdiAllocateAdapter` en `NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS`|
|[[RealtekDriverMain]]|—|Llama a `RtwRegisterMiniportWrapper` tras inicializar WDF y validar NDIS|

### Llamadas Clave desde `WdiAllocateAdapter`

|**Función**|**Propósito en WdiAllocateAdapter**|
|---|---|
|`AllocateAdapterContext`|Reserva e inicializa el contexto principal `Adapter` (`PWIFI_ADAPTER`)|
|`NdisMGetDeviceProperty`|Obtiene `PDO`, `FDO` y `NextDO` del adaptador|
|`FUN_140030340` / `FUN_14000fd6c` / `FUN_14000cc80`|Rutinas previas a la configuración de bus/HW (paso `3`)|
|`FUN_140045424`|Paso inicial previo a `N6PciFindAdapter`|
|`N6PciFindAdapter`|Detecta/configura recursos PCI del adaptador|
|`FUN_140199404` / `FUN_1400f72e4`|Validaciones de chip (`0x39`) y recursos|
|`FUN_140196ca0` / `FUN_1400f7be8` / `RtwInitHardwarePhase4`|Preparación y fase 4 de inicialización de hardware|
|`FUN_140199e7c` / `FUN_140010ea8` / `FUN_14004c4b8` / `FUN_14047955c`|Inicialización de módulos/componentes tras fase de hardware|
|`FUN_14016128c` / `FUN_14015fa2c` / `FUN_1401625d0` / `FUN_14007646c`|Inicializaciones condicionales según flags|
|`FUN_140112328` / `FUN_1400f4848`|Validación PCI/WDI (`"N6PciWdiAllocateAdapter"`) y continuación de init|
|`RtCreateWorkerThread`|Crea `RxHandleInterruptThread`, `InterruptThread`, `TaskThread` y `PropertyThread`|
|[[InitPlatformWorkItemsAndTimers]]|Inicializa _work items_ y _timers_ de plataforma (conecta con la ruta de energía RF)|
|`InitializePlatformWorkItem`|Inicializa `PnpWorkItem` con `PnpWorkItemCallback`|
|`FUN_1404817e8` / `FUN_140041fe4`|Pasos posteriores a `InitPlatformWorkItemsAndTimers` (pasos `13` y `7`)|
|`RtRollbackAndCleanupAdapterResources`|Limpieza y _rollback_ ante error usando el _snapshot_ del estado|
|`LogSimple` / `LogEventDword` / `LogEventNoName` / `LogNamedEvent` / `EtwWriteWrapper`|Trazas y eventos de diagnóstico|

_Última actualización: revisión completa y corrección de offsets, nombres, tipos y secciones frente a la decompilación de Ghidra y la documentación previa._