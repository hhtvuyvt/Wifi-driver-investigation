---
tags:
  - driver
  - realtek
  - function
  - ndis
  - wdi
  - wifi
  - registration
aliases:
  - sub_14004B84C
  - WDI Registration
  - RtwRegisterMiniportWrapper
status: complete
confidence: high
---
# RtwRegisterMiniportWrapper

Función wrapper propietaria de Realtek que registra el driver con el subsistema de red de Windows utilizando el modelo **WDI (WiFi Driver Interface)**. 

> **[HECHO CRÍTICO]** Esta función revela que `rtwlane.sys` **no es un miniport NDIS genérico**. Es un miniport WDI específico para WiFi (introducido en Windows 10). La API real que se invoca es `NdisMRegisterWdiMiniportDriver`, no `NdisMRegisterMiniport`.

---

## 1. Firma y Convención

```c
NDIS_STATUS __fastcall RtwRegisterMiniportWrapper(
    PDRIVER_OBJECT DriverObject,                      // rcx
    PCUNICODE_STRING RegistryPath,                    // rdx
    PNDIS_MINIPORT_DRIVER_CHARACTERISTICS NdisChars   // r8 (Estructura de 152 bytes / 0x98)
);
```

**Retorna:** `NDIS_STATUS` (Resultado de `NdisMRegisterWdiMiniportDriver`).
**Llamada desde:** [[RegisterDeviceOrReportAnomaly]] (Gate 3 de la inicialización).

---

## 2. Mapa de Control de Flujo

```mermaid
flowchart TD
    Start(["<b>RtwRegisterMiniportWrapper</b><br/>(DriverObject, RegistryPath, NdisChars)"])

    Start --> NdisFill["<b>1. Llenar NDIS callbacks</b><br/>10 handlers en NdisChars<br/>(Initialize, Halt, OidRequest, Send, etc.)"]

    NdisFill --> WdiFill["<b>2. Llenar WDI handlers</b><br/>9 handlers WiFi + 2 NULL<br/>(Allocate/Free/Open/Close Adapter,<br/>TalTxRx, HangDiagnose, Start/Stop)<br/><br/>WDI Version = 0x10109 (1.1.9)"]

    WdiFill --> Register["<b>3. NdisMRegisterWdiMiniportDriver</b><br/>(DriverObject, RegistryPath,<br/>&g_DriverObject, NdisChars,<br/>&WdiChars, &NdisMiniportDriverHandle)"]

    Register --> End(["return result"])

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style End fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
    style Register fill:#f3e5f5,stroke:#6a1b9a,stroke-width:2px,color:#000
    style WdiFill fill:#fff9c4,stroke:#f9a825,stroke-width:2px,color:#000
```

---

## 3. Bloques de Código y Desglose Forense

### 3.1 Llenado de `NDIS_MINIPORT_DRIVER_CHARACTERISTICS`
La estructura `NdisChars` (152 bytes / `0x98`) ya viene parcialmente inicializada desde `RegisterDeviceOrReportAnomaly` (con el header `0x0098028A`). Esta función solo llena los punteros a los handlers:

```c
// Asignación de handlers NDIS (offsets verificados)
NdisChars->InitializeHandlerEx         = MiniportInitializeEx;         // +0x10 (sub_1400463C0)
NdisChars->HaltHandlerEx               = MiniportHaltEx;               // +0x28 (sub_140042790)
NdisChars->OidRequestHandler           = MiniportOidRequest;           // +0x40 (sub_1400445D0)
NdisChars->SendNetBufferListsHandler   = MiniportSendNetBufferLists;   // +0x68 (sub_140045890)
NdisChars->ReturnNetBufferListsHandler = MiniportReturnNetBufferLists; // +0x70 (sub_140044C60)
NdisChars->CancelSendHandler           = MiniportCancelSend;           // +0x78 (sub_140046520)
NdisChars->CheckForHangHandler         = MiniportNoop;                 // +0x80 (nullsub_1)
NdisChars->ResetHandler                = MiniportReset;                // +0x88 (sub_14003AFF0)
NdisChars->DevicePnPEventNotifyHandler = MiniportNoop;                 // +0x90 (nullsub_1)
NdisChars->ShutdownHandlerEx           = NULL;                         // +0x60
```
> **[HECHO]** `nullsub_1` es una función vacía (solo `retn`). Se usa intencionalmente para callbacks NDIS opcionales que el driver no necesita implementar (como `CheckForHang`), evitando que NDIS haga llamadas inválidas.

### 3.2 Llenado de `NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS`
Esta estructura se construye localmente en la pila. Su header es `0x007001C0`.

```c
NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS WdiChars = {0};

// Desglose forense del Header (Little-Endian: C0 01 70 00)
WdiChars.Header.Type     = 0xC0; // NDIS_OBJECT_TYPE_MINIPORT_DRIVER_WDI_CHARACTERISTICS
WdiChars.Header.Revision = 0x01; // NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS_REVISION_1
WdiChars.Header.Size     = 0x70; // 112 bytes (tamaño exacto de la estructura)

WdiChars.WdiVersion = 0x00010109; // WDI 1.1.9 (Major=1, Minor=1, Build=9)

// Asignación de handlers WDI
WdiChars.AllocateAdapterHandler       = WdiAllocateAdapter;       // +0x08
WdiChars.FreeAdapterHandler           = WdiFreeAdapter;           // +0x10
WdiChars.OpenAdapterHandler           = WdiOpenAdapter;           // +0x18
WdiChars.CloseAdapterHandler          = WdiCloseAdapter;          // +0x20
WdiChars.TalTxRxInitializeHandler     = WdiTalTxRxInitialize;     // +0x28
WdiChars.TalTxRxDeinitializeHandler   = WdiTalTxRxDeinitialize;   // +0x30
WdiChars.HangDiagnoseHandler          = WdiHangDiagnose;          // +0x38
WdiChars.StartOperationHandler        = WdiStartOperation;        // +0x40
WdiChars.StopOperationHandler         = WdiStopOperation;         // +0x48
WdiChars.PostPauseHandler             = NULL;                     // +0x50
WdiChars.LeIdleNotificationHandler    = NULL;                     // +0x58
```
> **[HECHO]** `WdiVersion = 0x10109` (65801 en decimal) confirma que el driver utiliza la versión interna **WDI 1.1.9** de Microsoft, no la WDI 1.0 pública inicial.

### 3.3 Registro Final con NDIS
```c
return NdisMRegisterWdiMiniportDriver(
    DriverObject,
    RegistryPath,
    &g_DriverObject,                 // NdisDriverContext
    NdisChars,                       // Puntero a la estructura NDIS de 152 bytes
    &WdiChars,                       // Puntero a la estructura WDI de 112 bytes
    &NdisMiniportDriverHandle);      // Out: Handle del driver registrado
```

---

## 4. Pseudocódigo Consolidado

```c
NDIS_STATUS RtwRegisterMiniportWrapper(
    PDRIVER_OBJECT DriverObject,
    PCUNICODE_STRING RegistryPath,
    PNDIS_MINIPORT_DRIVER_CHARACTERISTICS NdisChars)
{
    NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS WdiChars = {0};
    
    // 1. Configurar Header WDI
    WdiChars.Header.Type     = 0xC0;
    WdiChars.Header.Revision = 0x01;
    WdiChars.Header.Size     = 0x70;
    WdiChars.WdiVersion      = 0x00010109; // WDI 1.1.9

    // 2. Rellenar callbacks NDIS (la estructura ya viene con Header=0x0098028A)
    NdisChars->InitializeHandlerEx         = MiniportInitializeEx;
    NdisChars->HaltHandlerEx               = MiniportHaltEx;
    NdisChars->OidRequestHandler           = MiniportOidRequest;
    NdisChars->SendNetBufferListsHandler   = MiniportSendNetBufferLists;
    NdisChars->ReturnNetBufferListsHandler = MiniportReturnNetBufferLists;
    NdisChars->CancelSendHandler           = MiniportCancelSend;
    NdisChars->CheckForHangHandler         = MiniportNoop;
    NdisChars->ResetHandler                = MiniportReset;
    NdisChars->DevicePnPEventNotifyHandler = MiniportNoop;
    NdisChars->ShutdownHandlerEx           = NULL;

    // 3. Rellenar handlers WDI
    WdiChars.AllocateAdapterHandler       = WdiAllocateAdapter;
    WdiChars.FreeAdapterHandler           = WdiFreeAdapter;
    WdiChars.OpenAdapterHandler           = WdiOpenAdapter;
    WdiChars.CloseAdapterHandler          = WdiCloseAdapter;
    WdiChars.TalTxRxInitializeHandler     = WdiTalTxRxInitialize;
    WdiChars.TalTxRxDeinitializeHandler   = WdiTalTxRxDeinitialize;
    WdiChars.HangDiagnoseHandler          = WdiHangDiagnose;
    WdiChars.StartOperationHandler        = WdiStartOperation;
    WdiChars.StopOperationHandler         = WdiStopOperation;
    // PostPauseHandler y LeIdleNotificationHandler permanecen en NULL

    // 4. Registro oficial
    return NdisMRegisterWdiMiniportDriver(
        DriverObject,
        RegistryPath,
        &g_DriverObject,
        NdisChars,
        &WdiChars,
        &NdisMiniportDriverHandle);
}
```

---

## 5. Tabla de Handlers NDIS (10 callbacks)

| Offset | Handler Original | Renombrado | Descripción |
|--------|------------------|------------|-------------|
| `+0x10` | `sub_1400463C0` | `MiniportInitializeEx` | Inicializar adaptador |
| `+0x28` | `sub_140042790` | `MiniportHaltEx` | Detener adaptador |
| `+0x40` | `sub_1400445D0` | `MiniportOidRequest` | Manejar OID requests |
| `+0x60` | `NULL` | — | Shutdown (no implementado) |
| `+0x68` | `sub_140045890` | `MiniportSendNetBufferLists` | Enviar paquetes de red |
| `+0x70` | `sub_140044C60` | `MiniportReturnNetBufferLists` | Devolver paquetes |
| `+0x78` | `sub_140046520` | `MiniportCancelSend` | Cancelar envío |
| `+0x80` | `nullsub_1` | `MiniportNoop` | CheckForHang (vacío) |
| `+0x88` | `sub_14003AFF0` | `MiniportReset` | Reset del miniport |
| `+0x90` | `nullsub_1` | `MiniportNoop` | PnP event (vacío) |

---

## 6. Tabla de Handlers WDI (9 handlers + 2 NULL)

| Handler | Original | Renombrado | Descripción |
|---------|----------|------------|-------------|
| `AllocateAdapterHandler` | `sub_140055FF0` | [[WdiAllocateAdapter]] | Asignar adaptador WiFi |
| `FreeAdapterHandler` | `sub_140056B70` | `WdiFreeAdapter` | Liberar adaptador |
| `OpenAdapterHandler` | `sub_140056CE0` | `WdiOpenAdapter` | Abrir conexión WiFi |
| `CloseAdapterHandler` | `sub_140056A40` | `WdiCloseAdapter` | Cerrar conexión |
| `TalTxRxInitializeHandler` | `sub_1400572B0` | `WdiTalTxRxInitialize` | Init TX/RX (Transport Abstraction Layer) |
| `TalTxRxDeinitializeHandler` | `sub_1400571A0` | `WdiTalTxRxDeinitialize` | Deinit TX/RX |
| `HangDiagnoseHandler` | `sub_140057FD0` | `WdiHangDiagnose` | Diagnóstico de hang del firmware |
| `StartOperationHandler` | `sub_140056DA0` | `WdiStartOperation` | Iniciar operación WiFi |
| `StopOperationHandler` | `sub_140056FC0` | `WdiStopOperation` | Detener operación |
| `PostPauseHandler` | `NULL` | — | No implementado |
| `LeIdleNotificationHandler` | `NULL` | — | No implementado |

---

## 7. Versiones y Headers (Validación Forense)

| Campo | Decimal | Hex | Descomposición Little-Endian |
|-------|---------|-----|------------------------------|
| **NDIS Header** | 9831050 | `0x0098028A` | `Type=0x8A`, `Revision=0x02`, `Size=0x0098` (152 B) |
| **WDI Header** | 7340480 | `0x007001C0` | `Type=0xC0`, `Revision=0x01`, `Size=0x0070` (112 B) |
| **WDI Version** | 65801 | `0x10109` | `Major=1`, `Minor=1`, `Build=9` |

> **[HECHO]** La descomposición del NDIS Header (`0x0098028A`) confirma que el compilador escribió los 4 bytes del `NDIS_OBJECT_HEADER` de una sola vez. En little-endian, el byte `0x8A` (Type) va primero, seguido de `0x02` (Revision) y `0x0098` (Size).

---

## 8. Estructuras Involucradas

### `NDIS_MINIPORT_DRIVER_CHARACTERISTICS` (152 bytes / `0x98`)
```c
typedef struct _NDIS_MINIPORT_DRIVER_CHARACTERISTICS {
    NDIS_OBJECT_HEADER  Header;                         // +0x00 (0x0098028A)
    UCHAR               MajorNdisVersion;               // +0x04
    UCHAR               MinorNdisVersion;               // +0x05
    USHORT              MaxNumberOfInterfaces;          // +0x06
    UCHAR               Reserved1[8];                   // +0x08
    PVOID               InitializeHandlerEx;            // +0x10
    UCHAR               Reserved2[0x10];                // +0x18
    PVOID               HaltHandlerEx;                  // +0x28
    UCHAR               Reserved3[0x10];                // +0x30
    PVOID               OidRequestHandler;              // +0x40
    UCHAR               Reserved4[0x18];                // +0x48
    PVOID               ShutdownHandlerEx;              // +0x60
    PVOID               SendNetBufferListsHandler;      // +0x68
    PVOID               ReturnNetBufferListsHandler;    // +0x70
    PVOID               CancelSendHandler;              // +0x78
    PVOID               CheckForHangHandler;            // +0x80
    PVOID               ResetHandler;                   // +0x88
    PVOID               DevicePnPEventNotifyHandler;    // +0x90
} NDIS_MINIPORT_DRIVER_CHARACTERISTICS; // Tamaño total: 0x98 (152)
```

### `NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS` (112 bytes / `0x70`)
```c
typedef struct _NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS {
    NDIS_OBJECT_HEADER  Header;                         // +0x00 (0x007001C0)
    ULONG               WdiVersion;                     // +0x04 (0x10109)
    PVOID               AllocateAdapterHandler;         // +0x08
    PVOID               FreeAdapterHandler;             // +0x10
    PVOID               OpenAdapterHandler;             // +0x18
    PVOID               CloseAdapterHandler;            // +0x20
    PVOID               TalTxRxInitializeHandler;       // +0x28
    PVOID               TalTxRxDeinitializeHandler;     // +0x30
    PVOID               HangDiagnoseHandler;            // +0x38
    PVOID               StartOperationHandler;          // +0x40
    PVOID               StopOperationHandler;           // +0x48
    PVOID               PostPauseHandler;               // +0x50
    PVOID               LeIdleNotificationHandler;      // +0x58
} NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS; // Tamaño total: 0x70 (112)
```

---

## 9. Hallazgos Arquitectónicos

| # | Hallazgo | Tipo | Detalle |
|---|----------|------|---------|
| 1 | **Driver WDI (WiFi Driver Interface)** | **Crítico** | Usa `NdisMRegisterWdiMiniportDriver`, no `NdisMRegisterMiniport`. Es el estándar moderno de Windows 10/11 para WiFi. |
| 2 | **WDI 1.1.9** | **Versión** | `0x10109` = Major 1, Minor 1, Build 9. Versión interna de Microsoft, posterior a la WDI 1.0 pública. |
| 3 | **19 Handlers de WiFi** | **Arquitectura** | 10 callbacks NDIS genéricos + 9 handlers WDI específicos + 2 NULL. |
| 4 | **`nullsub_1` para callbacks opcionales** | **Diseño** | `CheckForHang` y `PnPEvent` no se implementan; se usa una función vacía para evitar crashes por punteros nulos en NDIS. |
| 5 | **Arquitectura Híbrida (WDF + NDIS/WDI)** | **Diseño** | Como se vio en `RegisterDeviceOrReportAnomaly`, WDF se usa con `WdfDriverInitNonPnpDriver` (Flags=2). Esto significa que **NDIS/WDI es el dueño del ciclo de vida PnP y de Energía**, mientras que WDF solo se usa como biblioteca de utilidades (timers, work items). |
| 6 | **Asignación en orden inverso** | **Optimización** | El compilador asigna los punteros de los handlers de mayor a menor offset, una optimización común de MSVC para mejorar la localidad del caché. |

---

## 10. Preguntas Pendientes

### ¿Qué hace cada handler WDI prioritario?
**[PENDIENTE]** Son el core del driver WiFi. El análisis prioritario debe seguir este orden:
1. `WdiAllocateAdapter` (`sub_140055FF0`): Primero en ejecutarse, crea el adaptador.
2. `WdiOpenAdapter` (`sub_140056CE0`): Abre la conexión WiFi.
3. `MiniportInitializeEx` (`sub_1400463C0`): Inicialización del miniport NDIS.
4. `WdiStartOperation` (`sub_140056DA0`): Inicia la operación WiFi.
5. `MiniportSendNetBufferLists` (`sub_140045890`): Ruta de datos de envío de paquetes.

### ¿Qué es "TAL" en `TalTxRxInitializeHandler`?
**[HIPÓTESIS]** TAL = **"Transport Abstraction Layer"**. Es la capa de abstracción de transporte TX/RX del WiFi que comunica el stack WDI de Windows con el firmware/hardware específico de Realtek.

---

## 11. Funciones Vinculadas (Regla de Oro)

### Llamada por (Caller directo)
| Función | Dirección | Relación | Documentada en |
|---------|-----------|----------|----------------|
| [[RegisterDeviceOrReportAnomaly]] | `sub_140040950` | Llama directamente (Gate 3) | [[RegisterDeviceOrReportAnomaly]] |

### Llama a (Callees directos)
| Función                          | Dirección       | Binario       | Relación                    | Documentada en         |
| -------------------------------- | --------------- | ------------- | --------------------------- | ---------------------- |
| `NdisMRegisterWdiMiniportDriver` | IAT             | `ndis.sys`    | API oficial de registro WDI | (externa)              |
| [[WdiAllocateAdapter]]           | `sub_140055FF0` | `rtwlane.sys` | Handler WDI principal       | [[WdiAllocateAdapter]] |
| [[WdiOpenAdapter]]               | `sub_140056CE0` | `rtwlane.sys` | Handler WDI                 | [PENDIENTE]            |
| `MiniportInitializeEx`           | `sub_1400463C0` | `rtwlane.sys` | Callback NDIS               | [PENDIENTE]            |
| `MiniportSendNetBufferLists`     | `sub_140045890` | `rtwlane.sys` | Callback NDIS (Data Path)   | [PENDIENTE]            |

---

*Última actualización: Análisis validado con evidencia forense de little-endian y constantes oficiales del WDK de Microsoft.*
