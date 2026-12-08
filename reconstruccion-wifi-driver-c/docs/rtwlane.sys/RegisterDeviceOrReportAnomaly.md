---
tags:
  - driver
  - realtek
  - function
  - ndis
  - wdf
  - wdi
  - registration
aliases:
  - RegisterDeviceOrReportAnomaly
  - sub_140040950
status: complete
confidence: high
---
# RegisterDeviceOrReportAnomaly

Función principal de inicialización post-bind del driver Realtek Wifi (`rtwlane.sys`).
Ejecuta la creación del driver WDF en modo No-PnP, el registro del miniporte WDI/NDIS, la inicialización de listas enlazadas, y el sistema de logging WPP/ETW. **Siempre retorna 1** sin importar éxito o error — el manejo de errores y limpieza son completamente internos.

> **Nota sobre el nombre:** El nombre `RegisterDeviceOrReportAnomaly` viene del análisis inicial. La función hace mucho más que registrar un dispositivo: es la fase 2 completa de inicialización del driver (el verdadero `DriverEntry` del fabricante tras el enlace con `WDFLDR.SYS`). Internamente la llamamos "RDAR" para abreviar.

---

## 1. Firma y Convención

```c
__int64 __fastcall RegisterDeviceOrReportAnomaly(
    DRIVER_OBJECT *DriverObject,           // rcx
    const UNICODE_STRING *RegistryPath     // rdx
);
```

**Retorna:** `1` siempre (`STATUS_SUCCESS` equivalente para este caller).

**Convención:** `__fastcall` x64 (primeros 4 args en `RCX`, `RDX`, `R8`, `R9`).

---

## 2. Marco de Pila

````

Usa el código con precaución.

┌─────────────────────────────┐  
RSP0 │ dirección de retorno │  
├─────────────────────────────┤  
+020h │ shadowVar1 [2] (ULONG) │ ← shadow space (usado por LogRich)  
+028h │ shadowVar2 (PEVENT_DATA...) │ ← shadow space (usado por LogRich)  
├─────────────────────────────┤  
+040h │ etwData_DriverObject (8B) │ ← dato ETW: DriverObject  
+048h │ DestinationString (16B) │ ← UNICODE_STRING local  
+058h │ wdfConfig [2] (16B) │ ← WDF_DRIVER_CONFIG (Size=0x20)  
+068h │ wdfConfigHigh (16B) │ ← parte alta del config (Flags=2)  
+080h │ ndisInitParams (0x98B) │ ← NDIS_MINIPORT_DRIVER_CHARACTERISTICS  
+120h │ etwDataDesc (16B) │ ← EVENT_DATA_DESCRIPTOR  
+140h │ etwDesc0_ptr (8B) │ ← descriptor 0: puntero  
+148h │ etwDesc0_size (8B) │ ← descriptor 0: tamaño  
+150h │ etwDesc1_ptr (8B) │ ← descriptor 1: puntero  
+158h │ etwDesc1_type (8B) │ ← descriptor 1: tipo  
+160h │ regPathBuffer (8B) │ ← puntero a RegistryPath->Buffer  
+168h │ etwDesc1_data [2] (8B) │ ← descriptor 1: datos  
└─────────────────────────────┘

Frame total: ~0x188 bytes (según layout real de IDA / Ghidra)

````

---

## 3. Mapa de Control de Flujo

```mermaid
flowchart TD
    Start(["<b>RegisterDeviceOrReportAnomaly</b><br/>(DriverObject, RegistryPath)"])
    Start --> Init["<b>Fase 0: Inicialización temprana</b><br/>InitDeviceContext(&g_DeviceContext)<br/>LogEventInit()<br/>g_DeviceContext.CurrentIrp = NULL<br/>RegisterDevicesOrWmi(DriverObject, RegistryPath)<br/>InitCallbackState(&g_InitState, NULL, NULL)"]

    Init --> StateCheck{"g_InitState<br/>> 4?"}
    StateCheck -->|"SÍ"| ETW["<b>ETW Anomaly Report</b><br/>5 descs: DriverObject, Path.Buffer, Path.Length<br/>EtwWriteWrapper(...)"]
    StateCheck -->|"NO"| SkipETW["skip"]
    ETW --> EtwReg
    SkipETW --> EtwReg

    EtwReg["<b>Registrar ETW Provider</b><br/>EtwRegisterIfNotRegistered(<br/>&g_EtwProviderGuid,<br/>EtwEnableCallback,<br/>&g_EtwCallbackContext,<br/>&g_EtwRegHandle)"]
    EtwReg --> Log10{"TipoBus >= 4<br/>&& Flags & 2?"}
    Log10 -->|"SÍ"| LogTag10["<b>LogSimple(tag 10)</b><br/>Pre-init check"]
    Log10 -->|"NO"| InitModules
    LogTag10 --> InitModules

    InitModules["<b>Inicializar módulos y listas</b><br/>InitModuleA()<br/>InitModuleB()<br/>KeInitializeSpinLock(&g_DeviceListLock)<br/>g_DriverObject = DriverObject<br/>InitListHead(&g_DeviceList)<br/>InitListHead(&g_CallbackList)<br/>RtlCopyUnicodeString(...)<br/>InitModuleC()"]

    InitModules --> WdfCreate["<b>WdfDriverCreate (Non-PnP)</b><br/>WDF_DRIVER_CONFIG: Size=0x20, Flags=0x2<br/>via g_WdfDriverCreateFn (FuncTable[0x16C])"]
    WdfCreate --> WdfOK{"wdfStatus >= 0?"}

    WdfOK -->|"NO (FAIL)"| LogRich11["<b>LogRich(tag 11)</b><br/>wdfStatus, 32, wdfConfig[0]<br/>+ _mm_lfence()"]
    LogRich11 --> LABEL35

    WdfOK -->|"SÍ (OK)"| LogTag12["<b>LogSimple(tag 12)</b><br/>WdfDriverCreate OK"]
    LogTag12 --> NdisInit["<b>memset NDIS params</b><br/>(&ndisInitParams, 0, 152 bytes)"]
    NdisInit --> GetVersion["<b>NdisGetVersion()</b>"]
    GetVersion --> VerCheck{"ndisVersion<br/>>= 0x60032<br/>(NDIS 6.50)?"}

    VerCheck -->|"NO"| LogTag17["<b>LogSimple(tag 17)</b><br/>NDIS < 6.50"]
    LogTag17 --> LABEL35

    VerCheck -->|"SÍ"| LogRich16["<b>LogRich(tag 16)</b><br/>ndisVersion, ndisMajor, minor"]
    LogRich16 --> FillParams["<b>Fill NDIS params</b><br/>Header = 0x0098028A (Type=0x8A, Rev=2, Size=0x98)<br/>MajorNdisVersion = HIWORD<br/>MinorNdisVersion = low byte<br/>MaxInterfaces = 1"]
    FillParams --> NdisRegister["<b>RtwRegisterMiniportWrapper</b><br/>_mm_lfence()<br/>status = RtwRegisterMiniportWrapper(<br/>DriverObject, RegistryPath, &ndisInitParams)"]
    NdisRegister --> NdisOK{"status == 0?"}

    NdisOK -->|"NO (FAIL)"| LogError18["<b>LogEventNoName(tag 18)</b><br/>error code"]
    LogError18 --> LABEL36

    NdisOK -->|"SÍ (OK)"| InitAdapter["<b>Init Adapter List</b><br/>InitListHead(&g_AdapterList)"]
    InitAdapter --> LogTag20["<b>LogEventNoName(tag 20)</b><br/>TipoBus >= 5, 0"]
    LogTag20 --> NdisCallbacks["<b>NdisSetupCallbacks</b><br/>(DriverObject, NdisMiniportDriverHandle)"]
    NdisCallbacks --> LABEL41

    LABEL35["<b>LABEL_35</b><br/>status = STATUS_UNSUCCESSFUL<br/>(0xC0000001)"]
    LABEL35 --> LABEL36

    LABEL36["<b>LABEL_36: Error cleanup</b><br/>LogEventNoName(tag 19, status)<br/>savedRegHandle = g_EtwSystemRegHandle<br/>g_EtwSystemRegHandle = 0<br/>g_InitState = 0<br/>EtwUnregister(savedRegHandle)<br/>CleanupCallbackState()"]
    LABEL36 --> LABEL41

    LABEL41["<b>LABEL_41: Exit común</b><br/>InitGlobalDebugContext()<br/>return 1"]

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style LABEL41 fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
    style LABEL35 fill:#ffcdd2,stroke:#c62828,stroke-width:2px,color:#000
    style LABEL36 fill:#ffcdd2,stroke:#c62828,stroke-width:2px,color:#000
    style LogRich11 fill:#ffebee,stroke:#c62828,color:#000
    style LogTag17 fill:#ffebee,stroke:#c62828,color:#000
    style LogError18 fill:#ffebee,stroke:#c62828,color:#000
    style ETW fill:#f3e5f5,stroke:#6a1b9a,color:#000
    style NdisRegister fill:#fff9c4,stroke:#f9a825,stroke-width:2px,color:#000
    style WdfCreate fill:#fff9c4,stroke:#f9a825,stroke-width:2px,color:#000
```

---

## 4. Bloques de Código

### 4.1 Fase 0: Inicialización temprana

```c
InitDeviceContext(&g_DeviceContext);               // inicializar contexto del dispositivo
LogEventInit();                                    // log evento inicial (sub_140AD2188)
g_DeviceContext.CurrentIrp = nullptr;              // limpiar IRP actual
RegisterDevicesOrWmi(DriverObject, RegistryPath);  // registro de devices o WMI
InitCallbackState(&g_InitState, 0, 0);            // init estado callback
```

> **[HECHO]** `InitCallbackState` (`sub_140AD2000`) recibe 3 argumentos confirmados por asm: `(&g_InitState, 0, 0)`. `xor r8d, r8d` / `lea rcx, g_InitState` / `xor edx, edx`.

#### RegisterDevicesOrWmi — dos modos de operación

```c
void RegisterDevicesOrWmi()
{
    if (DeviceObject != &g_DeviceContext) {       // anti-doble-registro
        DeviceObject = &g_DeviceContext;

        if (g_OperationMode == 4) {
            // Modo multi-device: iterar lista de dispositivos
            do {
                v0->Vpb = nullptr;
                g_DeviceRegisterFn(
                    v0->DriverObject, 0,
                    DeviceRegisterCallback, v0, &v0->Vpb);
                v0 = v0->NextDevice;
            } while (v0 != nullptr);
        }
        else if (g_OperationMode == 2) {
            // Modo WMI
            *(&g_DeviceContext.Type) = WmiCallbackHandler;
            IoWMIRegistrationControl(&g_DeviceContext, 0x80010001);
        }
    }
}
```

> **[HECHO]** `g_OperationMode` (en `dword_140A7BB28`) decide el camino: `4` = iterar lista de devices, `2` = registrar WMI. El guard `DeviceObject != &g_DeviceContext` previene doble registro.

### 4.2 ETW Anomaly (g_InitState > 4)

```c
if ((unsigned int)g_InitState > 4) {
    etwData_DriverObject = DriverObject;
    etwDesc0_ptr = &etwData_DriverObject;
    etwDesc0_size = 8;
    etwDesc1_ptr = etwDesc1_data;
    regPathBuffer = RegistryPath->Buffer;
    etwDesc1_data[0] = RegistryPath->Length;
    etwDesc1_type = 2;
    etwDesc1_data[1] = 0;

    EtwWriteWrapper(&g_InitState, &g_EtwEventDesc, 0, 0, 5, &etwDataDesc);
}
```

> **[HECHO]** `g_InitState > 4` es un check de estado anómalo. Reporta un evento ETW con 5 descriptores: `DriverObject`, `RegistryPath->Buffer` y `RegistryPath->Length`.

### 4.3 Registro ETW Provider

```c
EtwRegisterIfNotRegistered(
    &g_EtwProviderGuid,        // GUID del proveedor
    EtwEnableCallback,         // callback de habilitación
    &g_EtwCallbackContext,     // contexto del callback
    &g_EtwRegHandle);          // out: handle de registro
```

> **[HECHO]** Wrapper con guard anti-doble-registro: `if (*RegHandle != 0) return 0; else return EtwRegister(...)`. API estándar de `ntoskrnl.exe`.

### 4.4 Inicialización de módulos y listas

```c
InitModuleA();                           // sub_140165BA8
InitModuleB();                           // sub_14047D5B0

KeInitializeSpinLock(&g_DeviceListLock);
g_DriverObject = DriverObject;

InitializeListHead(&g_DeviceList);
InitializeListHead(&g_CallbackList);

// Copia local de RegistryPath
DestinationString.Length = 0;
DestinationString.MaximumLength = 0x200;
DestinationString.Buffer = &RegistryPathBuffer2;
RtlCopyUnicodeString(&DestinationString, RegistryPath);

InitModuleC();                           // sub_140165C98
```

> **[HECHO]** Tres listas enlazadas + spinlock: `g_DeviceList`, `g_CallbackList` y `g_AdapterList` (esta última se inicializa solo en éxito).

### 4.5 WdfDriverCreate (indirect call via FuncTable)

```c
// WDF_DRIVER_CONFIG local en stack (wdfdriver.h)
wdfConfig[0] = 32;           // Size = 32 (0x20 = sizeof(WDF_DRIVER_CONFIG))
wdfConfig[1] = 0;            // EvtDriverDeviceAdd = NULL (requerido para Non-PnP)
wdfConfigHigh = 0;           // EvtDriverUnload = NULL, DriverPoolTag = 0
DWORD2(wdfConfigHigh) = 2;   // DriverInitFlags = 2 (WdfDriverInitNonPnpDriver)

// Llamada indirecta a WdfDriverCreate (FuncTable índice 0x16C)
wdfStatus = g_WdfDriverCreateFn(
    pWdfGlobals,
    DriverObject,
    RegistryPath,
    NULL,                  // DriverAttributes (WDF_NO_OBJECT_ATTRIBUTES)
    &wdfConfig,            // PWDF_DRIVER_CONFIG
    NULL);                 // Driver (WDF_NO_HANDLE)
```

> **[HECHO]** `g_WdfDriverCreateFn` (en `qword_140A7C7F0`) es el puntero oficial **`pfnWdfDriverCreate`** extraído de la tabla de funciones KMDF (`WdfFunctions[0x16C]`) tras `WdfVersionBind`. Su firma de 6 argumentos coincide exactamente con `WdfDriverCreate` en `wdfdriver.h`.

> **[HECHO]** En `WDF_DRIVER_CONFIG`, `DriverInitFlags = 2` corresponde a la bandera oficial **`WdfDriverInitNonPnpDriver`** (`0x00000002`). Realtek inicializa WDF en modo No-PnP (con `EvtDriverDeviceAdd = NULL`) porque la gestión Plug & Play y de energía de la tarjeta Wi-Fi recae sobre **NDIS/WDI**, usando WDF únicamente como capa auxiliar para objetos de dispositivo PCIe (`WdfDeviceMiniportCreate`).

### 4.6 Validación de versión NDIS

```c
memset(&ndisInitParams, 0, 152);

ndisVersion = NdisGetVersion();        // UINT: major<<16 | minor
ndisMinor = ndisVersion;               // low byte
if (ndisVersion < 0x60032) {          // 6.50 = 0x60032
    LogSimple(..., 17, ...);
    goto LABEL_35;
}
ndisMajor = HIWORD(ndisVersion);

// Fill NDIS_MINIPORT_DRIVER_CHARACTERISTICS (little-endian: 0x0098028A)
ndisInitParams.Header.Type     = 0x8A;   // NDIS_OBJECT_TYPE_MINIPORT_DRIVER_CHARACTERISTICS
ndisInitParams.Header.Revision = 0x02;   // NDIS_MINIPORT_DRIVER_CHARACTERISTICS_REVISION_2

ndisInitParams.Header.Size = 0x0098; // 152 bytes  
ndisInitParams.MajorNdisVersion = ndisMajor;  
ndisInitParams.MinorNdisVersion = ndisMinor;  
ndisInitParams.MaxNumberOfInterfaces = 1;  
```

> **[HECHO]** `0x60032` = NDIS 6.50 (`6*0x10000 + 0x32`, introducido en Windows 10). El driver exige NDIS 6.50 o superior para soportar la interfaz WDI.

> **[HECHO]** El valor de 32 bits `0x0098028A` en memoria _little-endian_ (`8A 02 98 00`) corresponde al `NDIS_OBJECT_HEADER` estándar de `ndis.h`: `Type = 0x8A` (`NDIS_OBJECT_TYPE_MINIPORT_DRIVER_CHARACTERISTICS`), `Revision = 0x02` (`REVISION_2`) y `Size = 0x0098` (152 bytes).

4.7 RtwRegisterMiniportWrapper

`c _mm_lfence(); // memory barrier status = NdisRegisteRtwRegisterMiniportWrapperrMiniport( DriverObject, RegistryPath, &ndisInitParams);`

> **[HECHO]** `_mm_lfence()` antes de la llamada: barrera de memoria que asegura que los parámetros NDIS estén escritos antes del registro. Dentro de `RtwRegisterMiniportWrapper`, Realtek rellena los _handlers_ NDIS y la tabla `NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS` (v1.1.9) antes de invocar `NdisMRegisterWdiMiniportDriver`.

4.8 Éxito: init adapter + callbacks

```c  
InitializeListHead(&g_AdapterList);

if (IsListEmpty(...) && TipoBus >= 5 && Flags & 2)  
LogEventNoName(ContextPtr, 20, &g_LogContext, 0);

NdisSetupCallbacks(DriverObject, NdisMiniportDriverHandle);  
```

> **[HECHO]** El check de logging usa `TipoBus >= 5` aquí (vs `>= 4` en otros). Diferente nivel de verbosidad para éxito vs inicio.

4.9 Cleanup de error (LABEL_35 → LABEL_36)

```c  
LABEL_35:  
status = STATUS_UNSUCCESSFUL; // 0xC0000001

LABEL_36:  
if (IsListEmpty(...) && TipoBus >= 2 && Flags & 2)  
LogEventNoName(ContextPtr, 19, &g_LogContext, status);

savedRegHandle = g_EtwSystemRegHandle;  
g_EtwSystemRegHandle = 0;  
g_InitState = 0;  
EtwUnregister(savedRegHandle);  
CleanupCallbackState();  
```

> **[HECHO]** El error `STATUS_UNSUCCESSFUL` (`0xC0000001`) se asigna en `LABEL_35`. Luego `LABEL_36` hace el cleanup ETW + contexto.

4.10 Exit común (LABEL_41)

`c LABEL_41: InitGlobalDebugContext(); // SIEMPRE se ejecuta return 1; // SIEMPRE retorna 1`

> **[HECHO CRÍTICO]** Todas las rutas convergen en `LABEL_41`. No importa éxito o error: retorna `1`. [[InitGlobalDebugContext]] se ejecuta siempre.

---

5. Pseudocódigo Consolidado

```c  
__int64 RegisterDeviceOrReportAnomaly(  
DRIVER_OBJECT *DriverObject,  
PCUNICODE_STRING RegistryPath)  
{  
// ── Fase 0: Init temprana ─────────────────────────────  
InitDeviceContext(&g_DeviceContext);  
LogEventInit();  
g_DeviceContext.CurrentIrp = NULL;  
RegisterDevicesOrWmi(DriverObject, RegistryPath);  
InitCallbackState(&g_InitState, 0, 0);

// ── ETW anomaly check ─────────────────────────────────  
if ((unsigned int)g_InitState > 4) {  
ETW_REPORT_ANOMALY(DriverObject, RegistryPath);  
}

// ── Registrar ETW Provider ───────────────────────────  
EtwRegisterIfNotRegistered(  
&g_EtwProviderGuid, EtwEnableCallback,  
&g_EtwCallbackContext, &g_EtwRegHandle);

// ── Módulos y listas ─────────────────────────────────  
LOG_CHECK(10, TipoBus >= 4);  
InitModuleA();  
InitModuleB();  
KeInitializeSpinLock(&g_DeviceListLock);  
g_DriverObject = DriverObject;  
InitializeListHead(&g_DeviceList);  
InitializeListHead(&g_CallbackList);  
CopyRegistryPath(&DestinationString, RegistryPath);  
InitModuleC();

// ── WdfDriverCreate (Non-PnP) ────────────────────────  
WDF_DRIVER_CONFIG config = { .Size = 0x20, .Flags = WdfDriverInitNonPnpDriver };  
NTSTATUS wdfStatus = g_WdfDriverCreateFn(  
pWdfGlobals, DriverObject,  
RegistryPath, NULL, &config, NULL);  
if (wdfStatus < 0) {  
LOG_RICH(11, wdfStatus, 32, config.Size);  
goto ERROR_UNSUCCESSFUL;  
}  
LOG_CHECK(12, TipoBus >= 4);

// ── NDIS Version check ───────────────────────────────  
memset(&ndisInitParams, 0, 0x98);  
UINT ndisVersion = NdisGetVersion();  
if (ndisVersion < 0x60032) {  
LOG_CHECK(17, TipoBus >= 2);  
goto ERROR_UNSUCCESSFUL;  
}  
LOG_RICH(16, ndisVersion, HIWORD(ndisVersion), LOWORD(ndisVersion));

// ── NDIS / WDI Register ──────────────────────────────  
ndisInitParams.Header.Type = 0x8A;  
ndisInitParams.Header.Revision = 0x02;  
ndisInitParams.Header.Size = 0x0098;  
ndisInitParams.MajorNdisVersion = HIWORD(ndisVersion);  
ndisInitParams.MinorNdisVersion = (UCHAR)ndisVersion;  
ndisInitParams.MaxNumberOfInterfaces = 1;

_mm_lfence();  
NTSTATUS status = RtwRegisterMiniportWrapper(  
DriverObject, RegistryPath, &ndisInitParams);  
if (status != 0) {  
LOG_ERROR(18, status);  
goto ERROR_CLEANUP;  
}

// ── Éxito ────────────────────────────────────────────  
InitializeListHead(&g_AdapterList);  
LOG_ERROR(20, 0);  
NdisSetupCallbacks(DriverObject, NdisMiniportDriverHandle);  
goto EXIT;

ERROR_UNSUCCESSFUL:  
status = STATUS_UNSUCCESSFUL; // 0xC0000001

ERROR_CLEANUP:  
LOG_ERROR(19, status);  
g_EtwSystemRegHandle = 0;  
g_InitState = 0;  
EtwUnregister(savedHandle);  
CleanupCallbackState();

EXIT:  
InitGlobalDebugContext();  
return 1; // SIEMPRE  
}  
```

---

6. Sistema de Logging

DeviceObject Custom Struct

IDA/Ghidra interpreta el global `DeviceObject` como `_DEVICE_OBJECT` de Windows, pero es nuestro struct custom (`CUSTOM_DEVICE_LOGGING_CONTEXT`):

|Descompilador muestra|Campo real|Offset|Propósito|
|---|---|---|---|
|`DeviceObject != &DeviceObject`|`!IsListEmpty(&g_WdfDeviceObject)`|—|Check si hay device activo|
|`BYTE1(DeviceObject->Timer)`|`TipoBus`|`+0x29`|Nivel de verbosidad (`2`–`5`)|
|`HIDWORD(DeviceObject->Timer)`|`Flags`|`+0x2C`|Bit `1` (`0x2`) = logging habilitado|
|`DeviceObject->AttachedDevice`|`ContextPtr`|`+0x18`|Contexto de logging WPP|

Check estándar de logging

`c if (!IsListEmpty(&g_WdfDeviceObject) // hay device activo && TipoBus >= N // nivel suficiente && (Flags & 2)) { // logging habilitado LogSimple(ContextPtr, TAG, &g_LogContext); }`

|TipoBus mínimo|Propósito|Tags|
|---|---|---|
|`>= 2`|Errores|11, 17, 18, 19|
|`>= 3`|Warnings|72, 73, 75|
|`>= 4`|Info|10, 12, 16|
|`>= 5`|Debug/verbose|20|

---

7. Funciones de Logging

|Función|Dirección|Firma|Tags asignados|Propósito|
|---|---|---|---|---|
|`LogSimple`|`sub_1400023C4`|`(ctx, tag, data)`|10, 12, 17|Log sin datos extra|
|`LogRich`|`sub_14000F1C4`|`(ctx, tag, data, x, y, z)`|11, 16|Log con 3 datos extra|
|`LogEventNoName`|`sub_1400023EC`|`(ctx, tag, data, error)`|18, 19, 20|Log con error code|
|`LogNamedEvent`|`sub_14000F464`|`(ctx, tag, name, event)`|90, 91|Log con nombre de evento|
|`EtwWriteWrapper`|`sub_140001000`|`(handle, desc, ...)`|anomaly|ETW write directo|

---

8. Tabla de Eventos ETW

| Tag | Dec | Función          | TipoBus min | Contexto               | Ruta de código                          |
| --- | --- | ---------------- | ----------- | ---------------------- | --------------------------------------- |
| 10  | 10  | `LogSimple`      | `>= 4`      | Pre-init check         | Después de `EtwRegisterIfNotRegistered` |
| 11  | 11  | `LogRich`        | `>= 2`      | `WdfDriverCreate` FAIL | Error con `_mm_lfence()`                |
| 12  | 12  | `LogSimple`      | `>= 4`      | `WdfDriverCreate` OK   | Post-creación                           |
| 16  | 16  | `LogRich`        | `>= 4`      | NDIS version info      | Post-`NdisGetVersion`                   |
| 17  | 17  | `LogSimple`      | `>= 2`      | NDIS `< 6.50`          | Check de versión                        |
| 18  | 18  | `LogEventNoName` | `>= 2`      | NDIS register FAIL     | Post-`RtwRegisterMiniportWrapper`       |
| 19  | 19  | `LogEventNoName` | `>= 2`      | Error general          | `LABEL_36` (cleanup)                    |
| 20  | 20  | `LogEventNoName` | `>= 5`      | NDIS register OK       | Éxito post-registro                     |

Timelines de ejecución

```
Éxito:              10 → 12 → 16 → 20
WdfDriverCreate:    10 → 11 → 19
NDIS < 6.50:        10 → 12 → 17 → 19
NDIS register fail: 10 → 12 → 16 → 18 → 19
```

---

9. Globales Tocados

|Dirección|Nombre|Tipo|Operación|Momento|
|---|---|---|---|---|
|`g_DeviceContext`|Device context|struct|Init + `CurrentIrp=NULL`|Inicio|
|`g_InitState`|Init state|`DWORD`|Set `0` en cleanup|`LABEL_36`|
|`g_EtwSystemRegHandle`|ETW system handle|`REGHANDLE`|Set `0` en cleanup|`LABEL_36`|
|`g_DriverObject`|DriverObject global|`DRIVER_OBJECT *`|Set `a1`|Post-init|
|`g_DeviceList`|Device list head|`LIST_ENTRY`|`InitializeListHead`|Post-init|
|`g_CallbackList`|Callback list head|`LIST_ENTRY`|`InitializeListHead`|Post-init|
|`g_AdapterList`|Adapter list head|`LIST_ENTRY`|`InitializeListHead`|Éxito|
|`g_DeviceListLock`|SpinLock|`KSPIN_LOCK`|`KeInitializeSpinLock`|Post-init|
|`g_DeviceListHead`|Device list ptr|`LIST_ENTRY *`|Set `&g_DeviceList`|Post-init|
|`g_CallbackListHead`|Callback list ptr|`LIST_ENTRY *`|Set `&g_CallbackList`|Post-init|
|`g_AdapterListHead`|Adapter list ptr|`LIST_ENTRY *`|Set `&g_AdapterList`|Éxito|
|`g_OperationMode`|Modo de operación|`DWORD`|Read (`2`=WMI, `4`=devices)|`RegisterDevicesOrWmi`|
|`g_EtwRegHandle`|ETW provider handle|`REGHANDLE`|Set por `EtwRegister`|Pre-init|
|`g_WdfDriverCreateFn`|Puntero `WdfDriverCreate`|`PFN_WDF_DRIVER_CREATE`|Call (`FuncTable[0x16C]`)|Init WDF|
|`g_GlobalDebugContext`|Debug context|pointer|Set por `InitGlobalDebugContext`|Exit|

---

10. Nuevas Funciones Descubiertas

| Función                      |Dirección|Args|Inferencia|Confianza|
|---|---|---|---|---|
| `LogEventInit`               |`sub_140AD2188`|`()`|Log evento inicial|Media|
| `RegisterDevicesOrWmi`       |`sub_140AD2100`|`(DriverObject, RegistryPath)`|Registro devices o WMI|**Alta**|
| `InitCallbackState`          |`sub_140AD2000`|`(&g_InitState, 0, 0)`|Init estado callback|**Alta**|
| `CleanupCallbackState`       |`sub_140AD208C`|`()`|Cleanup de contexto|Media|
| `EtwRegisterIfNotRegistered` |`sub_140041CF4`|`(guid, cb, ctx, &handle)`|Wrapper `EtwRegister` con guard|**Alta**|
| `EtwEnableCallback`          |`sub_140041BF0`|callback|Callback de ETW|**Alta**|
| `InitModuleA`                |`sub_140165BA8`|`()`|Init módulo A|Baja|
| `InitModuleB`                |`sub_14047D5B0`|`()`|Init módulo B|Baja|
| `InitModuleC`                |`sub_140165C98`|`()`|Init módulo C|Baja|
| `RtwRegisterMiniportWrapper` |`sub_14004B84C`|`(a1, a2, &params)`|Registro NDIS/WDI miniport (`1.1.9`)|**Verificada**|
| `DeviceRegisterCallback`     |`sub_140048BB0`|callback|Callback de registro device|Alta|
| `WmiCallbackHandler`         |`sub_140AD2290`|callback|WMI callback|**Alta**|
| `InitGlobalDebugContext`     |`sub_140148410`|`()`|Init debug context (`1128B`)|**Alta**|
| `NdisSetupCallbacks`         |`sub_14047DF28`|`(a1, NdisHandle)`|Setup NDIS callbacks|**Alta**|

---

11. Estructuras Involucradas

WDF_DRIVER_CONFIG (en stack, 0x20 bytes)

`c typedef struct _WDF_DRIVER_CONFIG { ULONG Size; // +0x00 = 32 (0x20) PVOID EvtDriverDeviceAdd; // +0x08 = NULL (obligatorio para Non-PnP) PVOID EvtDriverUnload; // +0x10 = NULL ULONG DriverInitFlags; // +0x18 = 2 (WdfDriverInitNonPnpDriver) ULONG DriverPoolTag; // +0x1C = 0 } WDF_DRIVER_CONFIG;`

NDIS_MINIPORT_DRIVER_CHARACTERISTICS (en stack, 0x98 bytes)

`c typedef struct _NDIS_MINIPORT_DRIVER_CHARACTERISTICS { NDIS_OBJECT_HEADER Header; // +0x00 = 0x0098028A (little-endian: 8A 02 98 00) // Header.Type = 0x8A (NDIS_OBJECT_TYPE_MINIPORT_DRIVER_CHARACTERISTICS) // Header.Revision = 0x02 (NDIS_MINIPORT_DRIVER_CHARACTERISTICS_REVISION_2) // Header.Size = 0x0098 (152 bytes) UCHAR MajorNdisVersion; // +0x04 = 6 UCHAR MinorNdisVersion; // +0x05 = 50 (0x32) USHORT MaxNumberOfInterfaces; // +0x06 = 1 // +0x08..+0x97: Handlers NDIS rellenados dentro de RtwRegisterMiniportWrapper } NDIS_MINIPORT_DRIVER_CHARACTERISTICS;`

EVENT_DATA_DESCRIPTOR (para ETW)

`c typedef struct _EVENT_DATA_DESCRIPTOR { ULONGLONG Ptr; // puntero al dato ULONG Size; // tamaño del dato ULONG Reserved; // tipo } EVENT_DATA_DESCRIPTOR;`

---

12. Hallazgos

|#|Hallazgo|Tipo|Detalle|
|---|---|---|---|
|1|**Return 1 siempre**|**Diseño**|Nunca falla al caller. Cleanup es interno.|
|2|`g_WdfDriverCreateFn` es `WdfDriverCreate`|**KMDF**|Llamada indirecta via `WdfFunctions[0x16C]` tras `WdfVersionBind`.|
|3|`Flags = 2` (`WdfDriverInitNonPnpDriver`)|**Arquitectura**|WDF opera en modo No-PnP; NDIS/WDI gestiona PnP y energía.|
|4|`_mm_lfence()` antes de NDIS register|**Defensivo**|Memory barrier contra race conditions en escritura de params.|
|5|`DeviceObject` es struct custom|**Ofuscación**|IDA/Ghidra lo interpreta como `_DEVICE_OBJECT` estándar.|
|6|NDIS 6.50 requerido|**Requisito**|`0x60032` = major 6, minor 50 (mínimo para WDI en Windows 10).|
|7|`0x0098028A` `NDIS_OBJECT_HEADER`|**Formato**|`Type=0x8A`, `Revision=0x02`, `Size=0x0098` (152 bytes).|
|8|3 listas enlazadas + spinlock|**Arquitectura**|`DeviceList`, `CallbackList`, `AdapterList`.|
|9|`g_InitState > 4` anomaly|**Defensivo**|Reporta anomalía ETW si el estado inicial es inesperado.|
|10|Cleanup `EtwUnregister` siempre|**Correcto**|Libera handle ETW en cualquier ruta de error.|
|11|`RegisterDevicesOrWmi` dual mode|**Arquitectura**|Modo `4` = lista de devices, modo `2` = registro WMI.|
|12|Anti-doble-registro en múltiples sitios|**Defensivo**|`cmovnz`, `*a4 != 0`, `DeviceObject != &ctx`.|

---

13. Preguntas

¿Qué hace `InitModuleA`, `InitModuleB`, `InitModuleC`?

**[SIN RESOLVER]** Tres funciones sin argumentos que inicializan módulos internos. Probablemente de networking/WiFi. **[PENDIENTE]** Analizar cada una.

¿Qué hace `InitCallbackState` con los 3 argumentos?

**[HIPÓTESIS]** Inicializa un estado de callback con un callback nulo (`0, 0`). El `g_InitState > 4` sugiere que hay un estado enumerado (`0`–`4` = normal, `>4` = anómalo). **[PENDIENTE]** Analizar.

¿Cuál es el GUID real de `g_EtwProviderGuid`?

**[PENDIENTE]** Leer los 16 bytes en `0x1404D33E8` para identificar el proveedor ETW. Se puede cruzar con la base de datos de GUIDs de Windows o con `logman query providers`.

¿Qué hace `CleanupCallbackState`?

**[HIPÓTESIS]** Libera recursos del callback registrado por `InitCallbackState`. Es el inverso. **[PENDIENTE]** Analizar.

¿Qué es `dword_140594EB9`?

**[HIPÓTESIS]** `EventDescriptor` para ETW. Es un struct de 16 bytes con ID, versión, channel, level, opcode, task, keyword. **[PENDIENTE]** Leer los datos para confirmar.

---

14. Flujo de Llamadas Desde/Para

```
DriverEntry
  └─ RegisterDeviceOrReportAnomaly(DriverObject, RegistryPath)
       ├─ InitDeviceContext()
       ├─ LogEventInit()
       ├─ RegisterDevicesOrWmi()
       │    ├─ [modo 4] g_DeviceRegisterFn() por cada device
       │    └─ [modo 2] IoWMIRegistrationControl()
       ├─ InitCallbackState()
       ├─ EtwRegisterIfNotRegistered()
       │    └─ EtwRegister() [ntoskrnl]
       ├─ InitModuleA() + InitModuleB() + InitModuleC()
       ├─ KeInitializeSpinLock()
       ├─ RtlCopyUnicodeString()
       ├─ WdfDriverCreate() [indirect via FuncTable[0x16C], Non-PnP]
       ├─ NdisGetVersion()
       ├─ RtwRegisterMiniportWrapper()
       │    └─ NdisMRegisterWdiMiniportDriver() [WDI 1.1.9]
       │         └─ N6PciWdiAllocateAdapter() [Callback WDI inicial]
       ├─ NdisSetupCallbacks()
       └─ InitGlobalDebugContext()
```

---

15. Funciones Vinculadas

Llamada por (Caller directo)

|Función|Dirección|Relación|Documentada en|
|---|---|---|---|
|[[DriverEntry]]|`sub_14007BD80`|Llama directamente a esta función (Gate 3 y rama NULL)|[[DriverEntry]]|

Llama a (Callees directos)

| Función                      | Dirección         | Relación                                           | Documentada en             |
| ---------------------------- | ----------------- | -------------------------------------------------- | -------------------------- |
| [[InitDeviceContext]]        | `sub_140041xxx`   | Inicializa el contexto del dispositivo             | [PENDIENTE]                |
| `LogEventInit`               | `sub_140AD2188`   | Log evento inicial                                 | [PENDIENTE]                |
| [[RegisterDevicesOrWmi]]     | `sub_140AD2100`   | Registro de devices o WMI                          | [PENDIENTE]                |
| [[InitCallbackState]]        | `sub_140AD2000`   | Inicializa el estado del callback ETW              | [[InitCallbackState]]      |
| [[EtwWriteWrapper]]          | `sub_140001000`   | Escritura ETW directa (en ruta de anomalía)        | [[EtwWriteWrapper]]        |
| `EtwRegisterIfNotRegistered` | `sub_140041CF4`   | Wrapper de registro ETW con guard                  | [PENDIENTE]                |
| [[LogSimple]]                | `sub_1400023C4`   | Logging estándar (múltiples instancias)            | [[LogSimple]]              |
| `InitModuleA`                | `sub_140165BA8`   | Inicialización de módulo A                         | [PENDIENTE]                |
| `InitModuleB`                | `sub_14047D5B0`   | Inicialización de módulo B                         | [PENDIENTE]                |
| `KeInitializeSpinLock`       | IAT → `ntoskrnl`  | Inicializa spinlock de lista de dispositivos       | (externa, framework)       |
| `RtlCopyUnicodeString`       | IAT → `ntoskrnl`  | Copia `RegistryPath` localmente                    | (externa, framework)       |
| `InitModuleC`                | `sub_140165C98`   | Inicialización de módulo C                         | [PENDIENTE]                |
| `g_WdfDriverCreateFn`        | `qword_140A7C7F0` | Llamada indirecta a `WdfDriverCreate` (Non-PnP)    | (framework WDF)            |
| [[LogRich]]                  | `sub_14000F1C4`   | Logging con parámetros extra (ruta de error)       | [[LogRich]]                |
| [[LogEventNoName]]           | `sub_1400023EC`   | Logging de errores (ruta de error)                 | [[LogEventNoName]]         |
| `EtwUnregister`              | IAT → `ntoskrnl`  | Limpieza de registro ETW (ruta de error)           | (externa, framework)       |
| [[CleanupCallbackState]]     | `sub_140AD208C`   | Limpieza de contexto (ruta de error)               | [[CleanupCallbackState]]   |
| `memset_wrapper`             | `stubs.c`         | Limpieza de buffer NDIS                            | [[memset_wrapper]]         |
| `NdisGetVersion`             | IAT → `ndis.sys`  | Obtiene versión de NDIS (`>= 6.50`)                | (externa, framework)       |
| [[RtwRegisterMiniportWrapper]]     | `sub_14004B84C`   | Registra el miniport WDI `1.1.9` y sus 18 handlers | [[RtwRegisterMiniportWrapper]]   |
| [[NdisSetupCallbacks]]       | `sub_14047DF28`   | Configura callbacks de NDIS                        | [[NdisSetupCallbacks]]     |
| [[InitGlobalDebugContext]]   | `sub_140148410`   | Inicializa contexto de debug (siempre al final)    | [[InitGlobalDebugContext]] |

---

_Última actualización: análisis completo basado en desensamblado binario (x64, IDA Free decompiler + Ghidra 12.1.4 cross-reference). Todas las afirmaciones marcadas [HECHO] están verificadas contra el código máquina y las cabeceras oficiales del WDK (`wdfdriver.h`, `ndis.h`)._
