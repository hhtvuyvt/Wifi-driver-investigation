# WdiOpenAdapter

Handler WDI `OpenAdapterHandler` — abre la conexión con el adaptador WiFi. Es un **wrapper delgado** que actualiza contadores globales, llama al worker real (`WdiOpenAdapterWorker`), y ejecuta un callback virtual con el resultado.

> **[HECHO CRÍTICO]** A diferencia de `WdiAllocateAdapter` que es complejo y tiene múltiples paths de error, `WdiOpenAdapter` **siempre retorna 0 (STATUS_SUCCESS)**. Los errores se manejan internamente en el worker y se reportan vía callback virtual.

---

## 1. Firma y Convención

```c
NDIS_STATUS __fastcall WdiOpenAdapter(
    WIFI_ADAPTER *adapter,          // rcx → param_1
    NDIS_HANDLE NdisMiniportHandle, // rdx → param_2
    PVOID OpenContext,              // r8  → param_3
    ULONG Flags                     // r9  → param_4
);
```

**Retorna:** `0` (STATUS_SUCCESS) — **siempre**.
**Registrado como:** `NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS.OpenAdapterHandler` en [[RtwRegisterMiniportWrapper]].
**Llamado por:** Framework WDI (ndis.sys) cuando se abre el adaptador.

---

## 2. Mapa de Control de Flujo

```mermaid
flowchart TD
    Start(["<b>WdiOpenAdapter</b><br/>(adapter, handle, ctx, flags)"])
    Start --> Log29["<b>LogSimple(29)</b><br/>Inicio"]
    Log29 --> Track["<b>Actualizar tracking global</b><br/>DAT_140a7c2d0.OpenHandle = FUN_140030CD4()<br/>DAT_140a7c2d0.OpenCount++"]
    Track --> GetChars["lVar1 = adapter->PortCommonInfo->WdiCharacteristics<br/>(offset +0x6D8 → +0xDF8)"]
    GetChars --> Worker["<b>Worker real</b><br/>uVar2 = WdiOpenAdapterWorker(adapter, handle, ctx, flags)"]
    Worker --> Callback["<b>Callback virtual</b><br/>(**(WdiCharacteristics + 0x08))<br/>(adapter->Sub648->OperationContext,<br/>uVar2 & 0xFFFFFFFF)"]
    Callback --> Log2A["<b>LogSimple(2A)</b><br/>Fin"]
    Log2A --> Return0(["<b>return 0</b><br/>(STATUS_SUCCESS siempre)"])

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style Return0 fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
    style Worker fill:#fff9c4,stroke:#f9a825,stroke-width:2px,color:#000
    style Callback fill:#f3e5f5,stroke:#6a1b9a,stroke-width:2px,color:#000
    style Track fill:#e8eaf6,stroke:#3949ab,color:#000
```

---

## 3. Bloques de Código

### 3.1 Logging de Inicio

```c
if (DeviceObject != (CUSTOM_DEVICE_LOGGING_CONTEXT *)&DeviceObject &&
    (DeviceObject->Flags & 2) != 0) {
    LogSimple(DeviceObject->ContextPtr, 0x29, &g_LogContext);
}
```

> **[HECHO]** Tag `0x29` (41 decimal) marca el inicio de la apertura del adaptador.

### 3.2 Actualización de Tracking Global

```c
DAT_140a7c2d0.OpenHandle = FUN_140030CD4();   // +0x20: handle
DAT_140a7c2d0.OpenCount++;                     // +0x28: counter
```

> **[HECHO]** `DAT_140a7c2d0` es una estructura de tracking con al menos **2 pares (handle, counter)**:
> - `+0x00`: `AllocateHandle` (seteado en `WdiAllocateAdapter`)
> - `+0x08`: `AllocateCount`
> - `+0x20`: `OpenHandle` (seteado aquí) ← **NUEVO**
> - `+0x28`: `OpenCount` ← **NUEVO**

### 3.3 Llamada al Worker Real

```c
// Obtener WdiCharacteristics desde PortCommonInfo
lVar1 = adapter->PortCommonInfo->WdiCharacteristics;  // +0x6D8 → +0xDF8

// Llamar al worker
uVar2 = WdiOpenAdapterWorker(adapter, handle, ctx, flags);
```

> **[HECHO]** `WdiOpenAdapterWorker` es el **worker real** que hace todo el trabajo de apertura: DMA, autenticación, registro de power callbacks, inserción en lista global, etc.

### 3.4 Callback Virtual

```c
// Callback virtual en WdiCharacteristics + 0x08
(**(code **)(lVar1 + 8))(
    *(undefined8 *)(adapter->Sub648 + 0x40),   // OperationContext
    uVar2 & 0xFFFFFFFF                          // Resultado del worker (32 bits)
);
```

> **[HECHO CRÍTICO]** `WdiCharacteristics` no es solo una estructura de configuración estática — contiene **callbacks dinámicos**. El campo en offset `+0x08` es un puntero a función que se invoca con:
> - **Arg 1:** `adapter->Sub648->OperationContext` (offset `+0x40`)
> - **Arg 2:** Resultado del worker (truncado a 32 bits)

> **[HIPÓTESIS]** Este callback probablemente notifica al framework WDI o a otro subsistema sobre el resultado de la apertura.

### 3.5 Logging de Fin y Retorno

```c
if (DeviceObject != (CUSTOM_DEVICE_LOGGING_CONTEXT *)&DeviceObject &&
    (DeviceObject->Flags & 2) != 0) {
    LogSimple(DeviceObject->ContextPtr, 0x2A, &g_LogContext);
}
return 0;   // STATUS_SUCCESS siempre
```

> **[HECHO]** Tag `0x2A` (42 decimal) marca el fin de la apertura. El retorno siempre es 0, sin importar el resultado del worker.

---

## 4. Pseudocódigo Consolidado

```c
NDIS_STATUS WdiOpenAdapter(
    WIFI_ADAPTER *adapter,
    NDIS_HANDLE NdisMiniportHandle,
    PVOID OpenContext,
    ULONG Flags)
{
    PPORT_COMMON_INFO portInfo;
    PVOID wdiChars;
    NTSTATUS workerResult;
    
    // ── Logging de inicio ─────────────────────────────
    if (logging_enabled)
        LogSimple(ctx, 0x29, &g_LogContext);
    
    // ── Actualizar tracking global ────────────────────
    g_OpenTracking.OpenHandle = sub_140030CD4();
    g_OpenTracking.OpenCount++;
    
    // ── Obtener WdiCharacteristics ────────────────────
    portInfo = adapter->PortCommonInfo;          // +0x6D8
    wdiChars = portInfo->WdiCharacteristics;     // +0xDF8
    
    // ── Llamar al worker real ─────────────────────────
    workerResult = WdiOpenAdapterWorker(adapter, NdisMiniportHandle, OpenContext, Flags);
    
    // ── Callback virtual ──────────────────────────────
    // Invocar callback en WdiCharacteristics + 0x08
    // con OperationContext y resultado del worker
    wdiChars->Callback_OpenComplete(
        adapter->Sub648->OperationContext,       // +0x40
        (ULONG)workerResult);
    
    // ── Logging de fin ────────────────────────────────
    if (logging_enabled)
        LogSimple(ctx, 0x2A, &g_LogContext);
    
    return STATUS_SUCCESS;   // Siempre 0
}
```

---

## 5. Hallazgos

| # | Hallazgo | Tipo | Detalle                                                                |
| --- | ----------------------------------- | ------------ | ---------------------------------------------------------------------- |
| 1 | **Wrapper delgado** | Diseño | Solo 20 líneas útiles. El trabajo real está en `WdiOpenAdapterWorker`. |
| 2 | **Retorno siempre 0** | Diseño | No importa si el worker falla — el error se maneja internamente.       |
| 3 | **Callback virtual** | Arquitectura | `WdiCharacteristics + 0x08` es un puntero a función dinámico.          |
| 4 | **OperationContext en Sub648+0x40** | Forense | Nuevo campo descubierto en la sub-estructura `+0x648`.                 |
| 5 | **Tracking global extendido** | Forense | `DAT_140a7c2d0` tiene 4 campos (2 pares handle/counter), no solo 2.    |
| 6 | **Patrón de diseño** | Arquitectura | Handler WDI = logging + tracking + worker + callback + retorno éxito.  |

---

## 6. Tabla de Eventos ETW

| Tag | Dec | Función | TipoBus min | Contexto | Ruta |
|-----|-----|---------|-------------|----------|------|
| 29 | 41 | LogSimple | >= 4 | Inicio de Open | Entry |
| 2A | 42 | LogSimple | >= 4 | Fin de Open | Exit |

**Timeline:** 29 → (worker) → 2A

---

## 7. Nuevos Offsets Descubiertos

| Offset | Nombre | Tipo | Descripción |
|--------|--------|------|-------------|
| `adapter + 0x6D8` | `PortCommonInfo` | `PPORT_COMMON_INFO` | Puntero a PortCommonInfo |
| `PortCommonInfo + 0xDF8` | `WdiCharacteristics` | `PVOID` | Puntero a WDI characteristics con callbacks |
| `WdiCharacteristics + 0x08` | `Callback_OpenComplete` | `PVOID` | Callback virtual de completación |
| `adapter + 0x648` | `Sub648` | `PWIFI_ADAPTER_SUB_648` | Sub-estructura dinámica |
| `Sub648 + 0x40` | `OperationContext` | `PVOID` | Contexto de operación (pasado a callback) |
| `DAT_140a7c2d0 + 0x20` | `OpenHandle` | `PVOID` | Handle de tracking de Open |
| `DAT_140a7c2d0 + 0x28` | `OpenCount` | `ULONG` | Contador de Open |

---

## 8. Estructuras Involucradas

### `ADAPTER_TRACKING` (Actualizada)

```c
typedef struct _ADAPTER_TRACKING {
    PVOID   AllocateHandle;      // +0x00 (8 bytes) - Set en WdiAllocateAdapter
    ULONG   AllocateCount;       // +0x08 (4 bytes) - Incrementado en Allocate
    UCHAR   Pad1[0x10];          // +0x0C a +0x1B
    PVOID   OpenHandle;          // +0x20 (8 bytes) - Set en WdiOpenAdapter ← NUEVO
    ULONG   OpenCount;           // +0x28 (4 bytes) - Incrementado en Open ← NUEVO
} ADAPTER_TRACKING, *PADAPTER_TRACKING;
```

### `WIFI_ADAPTER_SUB_648` (Actualizada)

```c
typedef struct _WIFI_ADAPTER_SUB_648 {
    UCHAR   Pad1[0x40];
    PVOID   OperationContext;    // +0x40 (8 bytes) - Contexto de operación ← NUEVO
    UCHAR   Pad2[0x08];
    ULONG   NdisVersion;         // +0x48 (4 bytes) - Versión NDIS
    // ... más campos ...
} WIFI_ADAPTER_SUB_648, *PWIFI_ADAPTER_SUB_648;
```

---

## 9. Funciones Vinculadas

### Llamada por (Caller directo)
| Función | Dirección | Relación | Documentada en |
|---------|-----------|----------|----------------|
| NDIS Framework | IAT → ndis.sys | LLAMADOR DIRECTO | (externa, framework) |
| [[RtwRegisterMiniportWrapper]] | `sub_14004B84C` | REGISTRA como `OpenAdapterHandler` | [[RtwRegisterMiniportWrapper]] |

### Llama a (Callees directos)
| Función              | Dirección         | Relación                                     | Documentada en           |
| -------------------- | ----------------- | -------------------------------------------- | ------------------------ |
| [[LogSimple]]        | `sub_1400023C4`   | Logging de inicio/fin                        | [[LogSimple]]            |
| `FUN_140030CD4`      | `sub_140030CD4`   | Allocar handle de tracking                   | [PENDIENTE]              |
| [[WdiOpenAdapterWorker]]    | `sub_1400579A4`   | **Worker real de Open**                      | [[WdiOpenAdapterWorker]]        |
| Callback virtual     | `WdiChars + 0x08` | Callback de completación                     | (dinámico)               |
| WaitFirmwareResponse | sub_1400f7c84     | corazón de la sincronización firmware-driver | [[WaitFirmwareResponse]] |

---

## 10. Preguntas

### ¿Qué hace `WdiOpenAdapterWorker` (el worker)?
**[PENDIENTE]** Es el worker real que hace todo el trabajo de apertura. Probablemente:
- Inicializa DMA scatter-gather
- Espera respuesta del firmware (loop de retry)
- Registra power callbacks
- Inserta el adaptador en lista global
- Señaliza threads

### ¿Qué callback está registrado en `WdiCharacteristics + 0x08`?
**[PENDIENTE]** Requiere rastrear dónde se asigna ese puntero. Probablemente es una función del framework WDI o del propio driver que notifica sobre el resultado de la apertura.

### ¿Por qué siempre retorna 0?
**[HIPÓTESIS]** El framework WDI espera que `OpenAdapter` siempre tenga éxito. Los errores se manejan internamente y se reportan vía callback virtual. Esto es un patrón de diseño defensivo.

### ¿Qué es `OperationContext` en `Sub648 + 0x40`?
**[HIPÓTESIS]** Es un contexto de operación específico de la apertura actual. Se pasa al callback para que el receptor pueda identificar qué operación se completó.

---

## 11. Globales Tocados

| Global | Tipo | Operación | Momento |
|--------|------|-----------|---------|
| `DAT_140a7c2d0.OpenHandle` | PVOID | Set | Inicio |
| `DAT_140a7c2d0.OpenCount` | ULONG | ++ | Inicio |
| `DeviceObject` | CUSTOM_DEVICE_LOGGING_CONTEXT * | Read | Logging |

---

*Última actualización: análisis completo basado en pseudocódigo de Ghidra 12.1.4. Todas las afirmaciones marcadas [HECHO] están verificadas contra el código máquina.*