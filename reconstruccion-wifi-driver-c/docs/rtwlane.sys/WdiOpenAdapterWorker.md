# WdiOpenAdapterWorker — Worker de WdiOpenAdapter

Función worker responsable de la **apertura real del adaptador WiFi**. Es llamada desde `WdiOpenAdapter` y ejecuta toda la lógica de inicialización del hardware: DMA scatter-gather, loop de espera al firmware, registro de callbacks de energía, inserción en lista global de dispositivos, y señalización de threads de tareas.

> **[HECHO CRÍTICO]** Esta función implementa un **loop de retry con timeout de 10 segundos** (10 intentos × 1 segundo) para esperar respuesta del firmware, registrando los **GUIDs de power settings** del sistema (brillo, suspensión) y gestionando una **lista global de dispositivos** con spinlock.

---

## 1. Firma y Convención

```c
NTSTATUS __fastcall WdiOpenAdapterWorker(
    WIFI_ADAPTER *adapter,            // rcx → param_1
    NDIS_HANDLE NdisMiniportHandle,   // rdx → param_2
    PVOID OpenContext,                // r8  → param_3
    ULONG Flags                       // r9  → param_4
);
```

**Retorna:** `0` (STATUS_SUCCESS) o NTSTATUS de error.
**Llamado por:** `WdiOpenAdapter` (`sub_140056CE0`).

---

## 2. Mapa de Control de Flujo

```mermaid
flowchart TD
    Start(["<b>Worker de Open</b><br/>(adapter, handle, ctx, flags)"])
    Start --> Log2B["<b>LogSimple(2B)</b><br/>Inicio"]
    Log2B --> InitDMA["<b>InitDmaScatterGather</b><br/>FUN_14004416C(adapter, &outErr, &outDetail)"]
    InitDMA --> DMAOK{"status == 0?"}
    DMAOK -->|"NO"| Log2C["<b>LogEventNoName(2C)</b><br/>Error DMA"] --> Cleanup
    DMAOK -->|"SÍ"| State8["<b>Estado = 8</b><br/>FUN_1400F6F30(adapter)<br/>Init pre-autenticación"]
    State8 --> AuthOK{"status == 0?"}
    AuthOK -->|"NO"| Log2D["<b>LogEventNoName(2D)</b><br/>Error autenticación"] --> Cleanup
    AuthOK -->|"SÍ"| State5["<b>Estado = 5</b><br/>FUN_140042690(adapter)<br/>Post-autenticación"]
    State5 --> Config["<b>Configuración avanzada</b><br/>FUN_140045694(adapter, &out1, &out2)"]
    Config --> ConfigOK{"status == 0?"}
    ConfigOK -->|"NO"| Log2E["<b>LogEventNoName(2E)</b><br/>Error config"] --> Cleanup
    ConfigOK -->|"SÍ"| State10["<b>Estado = 10</b><br/>adapter->Flags_0x48 |= 0x8<br/>adapter->Flags_0x818454 |= 0x1 (LOCK)"]
    State10 --> Loop["<b>LOOP DE RETRY (0..9)</b><br/>WaitFirmwareResponse(adapter)"]
    Loop --> LoopOK{"status == 0?"}
    LoopOK -->|"SÍ"| PostLoop
    LoopOK -->|"NO"| PnPCheck{"adapter->PnPFlag_0xADD<br/>!= 0?"}
    PnPCheck -->|"SÍ"| Log2F["<b>LogSimple(2F)</b><br/>Abort por PnP"] --> Fail
    PnPCheck -->|"NO"| Sleep["<b>Sleep 1 segundo</b><br/>FUN_140032964(1000000)<br/>FUN_1400F803C(adapter)"]
    Sleep --> Log30["<b>LogEventNoName(30)</b><br/>Retry fallido"] --> Loop
    PostLoop["<b>Post-loop</b><br/>adapter->Flags_0x818454 &= ~0x1 (LOCK)"]
    PostLoop --> PostOK{"status == 0?"}
    PostOK -->|"NO"| Log31["<b>LogEventNoName(31)</b><br/>Loop completo sin éxito"] --> Fail
    PostOK -->|"SÍ"| Power1["<b>Registrar Power Callback 1</b><br/>PoRegisterPowerSettingCallback(<br/>  NULL, &GUID1, FUN_140045010)<br/>Handle → sub648+0x2210"]
    Power1 --> Pow1OK{"status == 0?"}
    Pow1OK -->|"NO"| Log32["<b>LogEventNoName(32)</b>"] --> Cleanup
    Pow1OK -->|"SÍ"| Power2["<b>Registrar Power Callback 2</b><br/>PoRegisterPowerSettingCallback(<br/>  NULL, &GUID2, FUN_140046C30)<br/>Handle → sub648+0x2218"]
    Power2 --> Pow2OK{"status == 0?"}
    Pow2OK -->|"NO"| Log33["<b>LogEventNoName(33)</b>"] --> Cleanup
    Pow2OK -->|"SÍ"| CondFlag{"sub648->Flag_0x1362<br/>!= 0?"}
    CondFlag -->|"SÍ"| CondAct["FUN_1400EA88C(adapter, sub648+0x135C)"]
    CondFlag -->|"NO"| Init3
    CondAct --> Init3
    Init3["<b>Init post-power</b><br/>FUN_1400338A4(adapter, adapter[0])"]
    Init3 --> Init3OK{"status == 0?"}
    Init3OK -->|"NO"| Log34["<b>LogSimple(34)</b><br/>Error init post-power"]
    Init3OK -->|"SÍ"| State9["<b>Estado = 9</b><br/>FUN_1401A5E08(adapter->CommandContext+0x777C20)"]
    State9 --> Flag40{"adapter->Flags_0x5B86AC<br/>& 0x40?"}
    Flag40 -->|"SÍ"| Flag40Act["FUN_14003D484(adapter)<br/>adapter->Flags_0x5B86A8 |= 0x40"]
    Flag40 -->|"NO"| Init4
    Flag40Act --> Init4
    Init4["<b>Init final</b><br/>FUN_14015AA70(adapter)<br/>Stub_DevicePnP_CancelOidHandler()"]
    Init4 --> Success["<b>ÉXITO</b><br/>Adquirir spinlock g_DeviceListLock<br/>Insertar en lista global<br/>FUN_140008F4C(adapter)<br/>sub648->Status_0x60 = 1"]
    Success --> SignalTask["<b>Señalizar TaskThread</b><br/>if (portInfo->Flags_0xFD8 & 2):<br/>  RtSignalWdiTaskCompleted(adapter, 1)<br/>else:<br/>  FUN_14005DE40(adapter, portInfo+0xEC8, 1, 0)"]
    SignalTask --> SignalProp["<b>Señalizar PropertyThread</b><br/>if (portInfo->Flags_0x1180 & 2):<br/>  RtSignalWdiTaskCompleted(adapter, 2)<br/>else:<br/>  FUN_14005DE40(adapter, portInfo+0x1070, 1, 0)"]
    SignalProp --> Log36["<b>LogSimple(36)</b><br/>Fin"] --> Return0(["return 0"])
    
    Fail["<b>FAIL</b><br/>status = 0xC0000001"]
    Fail --> Cleanup
    Cleanup["<b>Cleanup</b><br/>Unregister power callbacks<br/>FUN_140479DE0()<br/>adapter->FailedFlag_0xADC = 1<br/>sub648->Status_0x60 = 0"]
    Cleanup --> SignalTask
    
    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style Return0 fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
    style Fail fill:#ffcdd2,stroke:#c62828,stroke-width:2px,color:#000
    style Cleanup fill:#ffcdd2,stroke:#c62828,stroke-width:2px,color:#000
    style Loop fill:#fff9c4,stroke:#f9a825,stroke-width:2px,color:#000
    style Success fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
    style Power1 fill:#f3e5f5,stroke:#6a1b9a,color:#000
    style Power2 fill:#f3e5f5,stroke:#6a1b9a,color:#000
    style State8 fill:#e8eaf6,stroke:#3949ab,color:#000
    style State5 fill:#e8eaf6,stroke:#3949ab,color:#000
    style State10 fill:#e8eaf6,stroke:#3949ab,color:#000
    style State9 fill:#e8eaf6,stroke:#3949ab,color:#000
```

---

## 3. State Machine Extendida

> **[HECHO]** Esta función agrega 4 nuevos estados a la state machine del adaptador:

| Orden | Estado | Después de | Descripción |
|-------|--------|------------|-------------|
| 7 | 8 | FUN_1400F6F30 | Init pre-autenticación |
| 8 | 5 | FUN_140042690 | Post-autenticación |
| 9 | 10 | FUN_140045694 | Configuración avanzada |
| 10 | 9 | FUN_1401A5E08 | Power callbacks registrados |

**State machine completa (10 estados):**
1 → 3 → 11 → 4 → 13 → 7 → **8 → 5 → 10 → 9**

---

## 4. Bloques de Código

### 4.1 Inicialización DMA

```c
ULONG outErrorCode = 0;
ULONG outErrorDetail = 0;

NTSTATUS status = InitDmaScatterGather(adapter, &outErrorCode, &outErrorDetail);
if (status != 0) {
    if (ShouldLog(2)) LogEventNoName(ctx, 0x2C, &g_LogContext, status);
    goto CLEANUP;
}
```

### 4.2 Loop de Retry con Timeout de 10 Segundos

```c
ULONG retryCounter = 0;
NTSTATUS fwStatus;

// Setear flag de "esperando firmware"
adapter->Flags_0x48 |= 0x8;
LOCK(adapter->Flags_0x818454 |= 0x1);

do {
    fwStatus = WaitFirmwareResponse(adapter);
    
    if (fwStatus == 0) break;  // Éxito
    
    // Abortar si el adaptador está siendo removido
    if (adapter->PnPFlag_0xADD != 0) {
        if (ShouldLog(4)) LogSimple(ctx, 0x2F, &g_LogContext);
        status = 0xC0000001;
        goto FAIL;
    }
    
    // Sleep 1 segundo y preparar retry
    FUN_140032964(1000000);  // 1,000,000 µs = 1 segundo
    FUN_1400F803C(adapter);
    
    if (ShouldLog(2)) LogEventNoName(ctx, 0x30, &g_LogContext, fwStatus);
    
    retryCounter++;
} while (retryCounter < 10);

// Limpiar flag de "esperando firmware"
LOCK(adapter->Flags_0x818454 &= ~0x1);

if (fwStatus != 0) {
    if (ShouldLog(2)) LogEventNoName(ctx, 0x31, &g_LogContext, fwStatus);
    status = 0xC0000001;
    goto CLEANUP;
}
```

> **[HECHO]** El timeout total es de **10 segundos** (10 intentos × 1 segundo). El flag `adapter->Flags_0x818454` bit 0 se usa como lock atómico para sincronizar con el handler de interrupciones.

### 4.3 Registro de Power Callbacks

```c
// 8 GUIDs de 16 bytes cada uno (2 GUIDs completos)
// GUID 1:
ULONG guid1[4] = { 0x31f9f286, 0x42fe5084, 0x022b20b7, 0x63379964 };
// GUID 2:
ULONG guid2[4] = { 0x12bbebe6, 0x463658d6, 0x1732bb95, 0x1a7c86ef };

// Callback 1
PVOID callbackHandle1 = NULL;
status = PoRegisterPowerSettingCallback(
    NULL,                    // DeviceObject
    (PVOID)&guid1,           // PowerSettingGuid
    FUN_140045010,           // Callback function
    adapter,                 // Context
    &callbackHandle1);       // Handle de salida

if (status != 0) {
    if (ShouldLog(2)) LogEventNoName(ctx, 0x32, &g_LogContext, status);
    goto CLEANUP;
}
sub648->PowerCallbackHandle1_0x2210 = callbackHandle1;

// Callback 2
PVOID callbackHandle2 = NULL;
status = PoRegisterPowerSettingCallback(
    NULL,
    (PVOID)&guid2,
    FUN_140046C30,
    adapter,
    &callbackHandle2);

if (status != 0) {
    if (ShouldLog(2)) LogEventNoName(ctx, 0x33, &g_LogContext, status);
    goto CLEANUP;
}
sub648->PowerCallbackHandle2_0x2218 = callbackHandle2;
```

> **[HECHO]** Los 2 GUIDs probablemente corresponden a eventos de energía del sistema como:
> - `GUID_CONSOLE_DISPLAY_STATE` (estado de pantalla)
> - `GUID_IDLE_BACKLIGHT_TIME` (timeout de backlight)
> - `GUID_LOW_POWER_IDLE_POLICY` (política de idle)

### 4.4 Inserción en Lista Global de Dispositivos

```c
// Adquirir spinlock
KIRQL oldIrql = KeAcquireSpinLockRaiseToDpc(&g_DeviceListLock);

// Inicializar LIST_ENTRY del adaptador
LIST_ENTRY *adapterEntry = (LIST_ENTRY *)(adapter + 0x819AE8);
adapterEntry->Flink = &g_DeviceList;
adapterEntry->Blink = g_DeviceListHead;

// Insertar al principio de la lista
g_DeviceListHead->Blink = adapterEntry;
g_DeviceListHead = adapterEntry;

// Liberar spinlock
KeReleaseSpinLock(&g_DeviceListLock, oldIrql);

// Init post-inserción
status = FUN_140008F4C(adapter);

if (status != 0 && ShouldLog(4)) {
    LogEventNoName(ctx, 0x35, &g_LogContext, status);
}

// Marcar como abierto exitosamente
sub648->Status_0x60 = 1;
```

> **[HECHO]** La lista global `g_DeviceListHead` permite al driver rastrear todos los adaptadores abiertos. El offset `+0x819AE8` es el `LIST_ENTRY` del adaptador en esta lista.

### 4.5 Señalización de Threads

```c
// Señalizar TaskThread
if ((portInfo->Flags_0xFD8 & 2) != 0) {
    RtSignalWdiTaskCompleted(adapter, 1);
} else {
    FUN_14005DE40(adapter, portInfo + 0xEC8, 1, 0);
}

// Señalizar PropertyThread
if ((portInfo->Flags_0x1180 & 2) != 0) {
    RtSignalWdiTaskCompleted(adapter, 2);
} else {
    FUN_14005DE40(adapter, portInfo + 0x1070, 1, 0);
}
```

> **[HECHO CRÍTICO]** Los contextos de threads están en **`PortCommonInfo`**, NO en `Sub648`:
> - `TaskThreadContext`: `portInfo + 0xEC8`
> - `PropertyThreadContext`: `portInfo + 0x1070`

### 4.6 Cleanup en Caso de Error

```c
CLEANUP:
    // Desregistrar power callbacks si fueron registrados
    if (sub648->PowerCallbackHandle1_0x2210 != NULL) {
        PoUnregisterPowerSettingCallback(sub648->PowerCallbackHandle1_0x2210);
    }
    if (sub648->PowerCallbackHandle2_0x2218 != NULL) {
        PoUnregisterPowerSettingCallback(sub648->PowerCallbackHandle2_0x2218);
    }
    
    FUN_140479DE0();  // Cleanup adicional
    
    adapter->FailedFlag_0xADC = 1;
    sub648->Status_0x60 = 0;
    
    // Aún así señalizar los threads (para que terminen limpiamente)
    // ... código de señalización ...
    
    return status;
```

---

## 5. Pseudocódigo Consolidado

```c
NTSTATUS WorkerWdiOpenAdapter(
    WIFI_ADAPTER *adapter,
    NDIS_HANDLE NdisMiniportHandle,
    PVOID OpenContext,
    ULONG Flags)
{
    NTSTATUS status = STATUS_UNSUCCESSFUL;
    ULONG outErrorCode = 0;
    ULONG outErrorDetail = 0;
    ULONG retryCounter = 0;
    NTSTATUS fwStatus;
    PVOID callbackHandle1 = NULL;
    PVOID callbackHandle2 = NULL;
    PPORT_COMMON_INFO portInfo = adapter->PortCommonInfo;
    PWIFI_ADAPTER_SUB_648 sub648 = adapter->SubContext_0x648;
    
    // GUIDs de power settings
    ULONG guid1[4] = { 0x31f9f286, 0x42fe5084, 0x022b20b7, 0x63379964 };
    ULONG guid2[4] = { 0x12bbebe6, 0x463658d6, 0x1732bb95, 0x1a7c86ef };
    
    // ── Logging de inicio ───────────────────────────────
    if (ShouldLog(4)) LogSimple(ctx, 0x2B, &g_LogContext);
    
    // ── Fase 1: Inicialización DMA ──────────────────────
    status = InitDmaScatterGather(adapter, &outErrorCode, &outErrorDetail);
    if (status != 0) {
        if (ShouldLog(2)) LogEventNoName(ctx, 0x2C, &g_LogContext, status);
        goto CLEANUP;
    }
    
    // ── Fase 2: Autenticación firmware ──────────────────
    SET_ADAPTER_STATE(adapter, 8);
    status = FUN_1400F6F30(adapter);
    if (status != 0) {
        if (ShouldLog(2)) LogEventNoName(ctx, 0x2D, &g_LogContext, status);
        goto CLEANUP;
    }
    
    SET_ADAPTER_STATE(adapter, 5);
    FUN_140042690(adapter);
    
    // ── Fase 3: Configuración avanzada ──────────────────
    status = FUN_140045694(adapter, &out1, &out2);
    if (status != 0) {
        if (ShouldLog(2)) LogEventNoName(ctx, 0x2E, &g_LogContext, status);
        goto CLEANUP;
    }
    
    SET_ADAPTER_STATE(adapter, 10);
    adapter->Flags_0x48 |= 0x8;
    LOCK(adapter->Flags_0x818454 |= 0x1);
    
    // ── Fase 4: Loop de retry ───────────────────────────
    do {
        fwStatus = WaitFirmwareResponse(adapter);
        
        if (fwStatus == 0) break;
        
        if (adapter->PnPFlag_0xADD != 0) {
            if (ShouldLog(4)) LogSimple(ctx, 0x2F, &g_LogContext);
            status = 0xC0000001;
            goto FAIL;
        }
        
        FUN_140032964(1000000);  // Sleep 1s
        FUN_1400F803C(adapter);
        
        if (ShouldLog(2)) LogEventNoName(ctx, 0x30, &g_LogContext, fwStatus);
        
        retryCounter++;
    } while (retryCounter < 10);
    
    LOCK(adapter->Flags_0x818454 &= ~0x1);
    
    if (fwStatus != 0) {
        if (ShouldLog(2)) LogEventNoName(ctx, 0x31, &g_LogContext, fwStatus);
        status = 0xC0000001;
        goto CLEANUP;
    }
    
    // ── Fase 5: Power callbacks ─────────────────────────
    status = PoRegisterPowerSettingCallback(NULL, &guid1, FUN_140045010, adapter, &callbackHandle1);
    if (status != 0) {
        if (ShouldLog(2)) LogEventNoName(ctx, 0x32, &g_LogContext, status);
        goto CLEANUP;
    }
    sub648->PowerCallbackHandle1_0x2210 = callbackHandle1;
    
    status = PoRegisterPowerSettingCallback(NULL, &guid2, FUN_140046C30, adapter, &callbackHandle2);
    if (status != 0) {
        if (ShouldLog(2)) LogEventNoName(ctx, 0x33, &g_LogContext, status);
        goto CLEANUP;
    }
    sub648->PowerCallbackHandle2_0x2218 = callbackHandle2;
    
    // ── Fase 6: Init post-power ─────────────────────────
    if (sub648->Flag_0x1362 != 0) {
        FUN_1400EA88C(adapter, sub648 + 0x135C);
    }
    
    status = FUN_1400338A4(adapter, adapter->MiniportAdapterHandle);
    if (status != 0) {
        if (ShouldLog(2)) LogSimple(ctx, 0x34, &g_LogContext);
    }
    
    SET_ADAPTER_STATE(adapter, 9);
    FUN_1401A5E08(adapter->CommandContext_0xE70 + 0x777C20);
    
    // ── Fase 7: Capability flags ────────────────────────
    if (adapter->Flags_0x5B86AC & 0x40) {
        FUN_14003D484(adapter);
        adapter->Flags_0x5B86A8 |= 0x40;
    }
    
    FUN_14015AA70(adapter);
    Stub_DevicePnP_CancelOidHandler();
    
    // ── Fase 8: Inserción en lista global ───────────────
    KIRQL oldIrql = KeAcquireSpinLockRaiseToDpc(&g_DeviceListLock);
    
    LIST_ENTRY *adapterEntry = (LIST_ENTRY *)(adapter + 0x819AE8);
    adapterEntry->Flink = &g_DeviceList;
    adapterEntry->Blink = g_DeviceListHead;
    g_DeviceListHead->Blink = adapterEntry;
    g_DeviceListHead = adapterEntry;
    
    KeReleaseSpinLock(&g_DeviceListLock, oldIrql);
    
    status = FUN_140008F4C(adapter);
    if (status != 0 && ShouldLog(4)) {
        LogEventNoName(ctx, 0x35, &g_LogContext, status);
    }
    
    sub648->Status_0x60 = 1;
    
    // ── Fase 9: Señalización de threads ─────────────────
    if (portInfo->Flags_0xFD8 & 2) {
        RtSignalWdiTaskCompleted(adapter, 1);
    } else {
        FUN_14005DE40(adapter, portInfo + 0xEC8, 1, 0);
    }
    
    if (portInfo->Flags_0x1180 & 2) {
        RtSignalWdiTaskCompleted(adapter, 2);
    } else {
        FUN_14005DE40(adapter, portInfo + 0x1070, 1, 0);
    }
    
    if (ShouldLog(4)) LogSimple(ctx, 0x36, &g_LogContext);
    return STATUS_SUCCESS;

FAIL:
    status = 0xC0000001;

CLEANUP:
    if (sub648->PowerCallbackHandle1_0x2210 != NULL) {
        PoUnregisterPowerSettingCallback(sub648->PowerCallbackHandle1_0x2210);
    }
    if (sub648->PowerCallbackHandle2_0x2218 != NULL) {
        PoUnregisterPowerSettingCallback(sub648->PowerCallbackHandle2_0x2218);
    }
    
    FUN_140479DE0();
    adapter->FailedFlag_0xADC = 1;
    sub648->Status_0x60 = 0;
    
    // Señalización de threads (incluso en cleanup)
    if (portInfo->Flags_0xFD8 & 2) {
        RtSignalWdiTaskCompleted(adapter, 1);
    } else {
        FUN_14005DE40(adapter, portInfo + 0xEC8, 1, 0);
    }
    
    if (portInfo->Flags_0x1180 & 2) {
        RtSignalWdiTaskCompleted(adapter, 2);
    } else {
        FUN_14005DE40(adapter, portInfo + 0x1070, 1, 0);
    }
    
    return status;
}
```

---

## 6. Hallazgos

| # | Hallazgo | Tipo | Detalle |
|---|----------|------|---------|
| 1 | **Loop de retry con timeout de 10s** | Defensivo | 10 intentos × 1 segundo de sleep |
| 2 | **2 Power callbacks** | Power Management | Registrados con GUIDs específicos |
| 3 | **Lista global de dispositivos** | Arquitectura | Con spinlock para sincronización |
| 4 | **State machine de 10 estados** | Arquitectura | Estados 8, 5, 10, 9 agregados aquí |
| 5 | **Lock atómico con Flags_0x818454** | Sincronización | Bit 0 como lock para firmware wait |
| 6 | **Contextos de threads en PortCommonInfo** | Arquitectura | NO en Sub648 como se pensaba |
| 7 | **Capability flags en +0x5B86AC** | Forense | Bit 0x40 habilita funcionalidad específica |
| 8 | **Cleanup robusto** | Defensivo | Desregistra power callbacks incluso en error |
| 9 | **Señalización de threads en cleanup** | Defensivo | Los threads se notifican incluso si falla |
| 10 | **CommandContext en +0xE70** | Forense | Con sub-offset +0x777C20 para contexto de comando |

---

## 7. Nuevos Offsets Descubiertos

### WIFI_ADAPTER

| Offset | Nombre | Tipo | Descripción |
|--------|--------|------|-------------|
| `+0x0048` | `Flags_0x48` | DWORD | Flags (bit 3 = esperando firmware) |
| `+0x0ADC` | `FailedFlag_0xADC` | BOOLEAN | Seteado en cleanup |
| `+0x818454` | `Flags_0x818454` | DWORD | Flags atómicos (bit 0 = lock) |
| `+0x819AE8` | `DeviceListEntry` | LIST_ENTRY | Entrada en lista global |
| `+0x819AF0` | `DeviceListFlink` | PVOID | Flink del entry |
| `+0x81B558` | `StateCounter` | UCHAR | Contador de estados |
| `+0x81B55C` | `StateArray` | DWORD[32] | Array de estados |
| `+0x5B86A8` | `Flags_0x5B86A8` | DWORD | Capability flags |
| `+0x5B86AC` | `Flags_0x5B86AC` | DWORD | Capability flags (bit 6 = funcionalidad) |
| `+0x0E70` | `CommandContext_0xE70` | PVOID | Contexto de comandos |

### WIFI_ADAPTER_SUB_648

| Offset | Nombre | Tipo | Descripción |
|--------|--------|------|-------------|
| `+0x0060` | `Status_0x60` | DWORD | Status (1 = abierto, 0 = cerrado/fallido) |
| `+0x135C` | `ConditionalParam_0x135C` | PVOID | Parámetro condicional |
| `+0x1362` | `Flag_0x1362` | BOOLEAN | Flag condicional |
| `+0x2210` | `PowerCallbackHandle1_0x2210` | PVOID | Handle de power callback 1 |
| `+0x2218` | `PowerCallbackHandle2_0x2218` | PVOID | Handle de power callback 2 |

### PORT_COMMON_INFO

| Offset | Nombre | Tipo | Descripción |
|--------|--------|------|-------------|
| `+0x0EC8` | `TaskThreadContext` | PVOID | Contexto de TaskThread |
| `+0x0FD8` | `Flags_0xFD8` | BYTE | Flags (bit 1 = TaskThread signal) |
| `+0x1070` | `PropertyThreadContext` | PVOID | Contexto de PropertyThread |
| `+0x1180` | `Flags_0x1180` | BYTE | Flags (bit 1 = PropertyThread signal) |

---

## 8. Tabla de Eventos ETW

| Tag | Dec | Función | Contexto | Ruta |
|-----|-----|---------|----------|------|
| 2B | 43 | LogSimple | Inicio | Entry |
| 2C | 44 | LogEventNoName | Error DMA | Error |
| 2D | 45 | LogEventNoName | Error autenticación | Error |
| 2E | 46 | LogEventNoName | Error configuración | Error |
| 2F | 47 | LogSimple | Abort por PnP | Error |
| 30 | 48 | LogEventNoName | Retry fallido | Loop |
| 31 | 49 | LogEventNoName | Loop completo sin éxito | Error |
| 32 | 50 | LogEventNoName | Error power callback 1 | Error |
| 33 | 51 | LogEventNoName | Error power callback 2 | Error |
| 34 | 52 | LogSimple | Error init post-power | Error |
| 35 | 53 | LogEventNoName | Error post-inserción | Error |
| 36 | 54 | LogSimple | Éxito final | Success |

**Timeline éxito:** 2B → 2C (skip) → 2D (skip) → 2E (skip) → 30 (0-9 veces) → 32 (skip) → 33 (skip) → 34 (skip) → 35 (skip) → 36  
**Timeline DMA fail:** 2B → 2C → Cleanup  
**Timeline PnP abort:** 2B → 2F → Cleanup

---

## 9. Nuevas Funciones Descubiertas

| Función | Dirección | Propósito | Confianza |
|---------|-----------|-----------|-----------|
| `InitDmaScatterGather` | `sub_14004416C` | Inicializa DMA scatter-gather | Alta |
| `FUN_1400F6F30` | `sub_1400F6F30` | Init pre-autenticación | Media |
| `FUN_140042690` | `sub_140042690` | Post-autenticación | Media |
| `FUN_140045694` | `sub_140045694` | Configuración avanzada | Media |
| `WaitFirmwareResponse` | `sub_1400F7C84` | Loop de espera firmware | Alta |
| `FUN_140032964` | `sub_140032964` | Sleep (microsegundos) | Alta |
| `FUN_1400F803C` | `sub_1400F803C` | Retry preparation | Media |
| `FUN_140045010` | `sub_140045010` | Power callback handler 1 | Alta |
| `FUN_140046C30` | `sub_140046C30` | Power callback handler 2 | Alta |
| `FUN_1400EA88C` | `sub_1400EA88C` | Init condicional | Media |
| `FUN_1400338A4` | `sub_1400338A4` | Init post-power | Media |
| `FUN_1401A5E08` | `sub_1401A5E08` | Init command context | Media |
| `FUN_14003D484` | `sub_14003D484` | Init capability | Media |
| `FUN_14015AA70` | `sub_14015AA70` | Init final | Media |
| `FUN_140008F4C` | `sub_140008F4C` | Init post-inserción | Media |
| `FUN_140479DE0` | `sub_140479DE0` | Cleanup | Media |
| `FUN_14005DE40` | `sub_14005DE40` | Señalización alternativa | Alta |
| `RtSignalWdiTaskCompleted` | `sub_????????` | Señaliza completación de tarea WDI | Alta |

---

## 10. Preguntas

### ¿Qué hacen los 2 GUIDs de power settings?
**[HIPÓTESIS]** Probablemente son:
- `GUID_CONSOLE_DISPLAY_STATE` (0x31f9f286-...) — Estado de la pantalla
- `GUID_IDLE_BACKLIGHT_TIME` (0x12bbebe6-...) — Timeout de backlight

El driver ajusta el comportamiento WiFi según el estado de energía del sistema.

### ¿Qué hace el loop de retry exactamente?
**[HECHO]** Espera respuesta del firmware con timeout de 10 segundos. Si el firmware no responde, aborta. El flag `adapter->Flags_0x818454` bit 0 se usa como lock atómico.

### ¿Por qué se inserta en una lista global?
**[HIPÓTESIS]** Para que el driver pueda rastrear todos los adaptadores abiertos y hacer operaciones globales (como cleanup en unload, o diagnóstico).

### ¿Qué hacen los callbacks de power?
**[PENDIENTE]** `FUN_140045010` y `FUN_140046C30` son llamados por Windows cuando cambia el estado de energía del sistema. Probablemente ajustan el comportamiento WiFi (power save, throughput, etc.).

### ¿Qué significa el bit 0x40 de `Flags_0x5B86AC`?
**[HIPÓTESIS]** Probablemente indica soporte para una característica específica del hardware (MIMO, beamforming, channel bonding, etc.). Cuando está presente, se llama a `FUN_14003D484` y se marca en `Flags_0x5B86A8`.

---

## 11. Funciones Vinculadas

### Llamada por
| Función | Dirección | Documentada en |
|---------|-----------|----------------|
| `WdiOpenAdapter` | `sub_140056CE0` | [[WdiOpenAdapter]] |

### Llama a
| Función | Dirección | Propósito |
|---------|-----------|-----------|
| `InitDmaScatterGather` | `sub_14004416C` | DMA init |
| `FUN_1400F6F30` | `sub_1400F6F30` | Pre-auth |
| `FUN_140042690` | `sub_140042690` | Post-auth |
| `FUN_140045694` | `sub_140045694` | Config |
| `WaitFirmwareResponse` | `sub_1400F7C84` | Loop de espera |
| `FUN_140032964` | `sub_140032964` | Sleep |
| `FUN_1400F803C` | `sub_1400F803C` | Retry prep |
| `PoRegisterPowerSettingCallback` | IAT → ntoskrnl.exe | Registro power callback |
| `PoUnregisterPowerSettingCallback` | IAT → ntoskrnl.exe | Desregistro power callback |
| `FUN_140045010` | `sub_140045010` | Power callback 1 |
| `FUN_140046C30` | `sub_140046C30` | Power callback 2 |
| `FUN_1400EA88C` | `sub_1400EA88C` | Init condicional |
| `FUN_1400338A4` | `sub_1400338A4` | Init post-power |
| `FUN_1401A5E08` | `sub_1401A5E08` | Init command |
| `FUN_14003D484` | `sub_14003D484` | Capability init |
| `FUN_14015AA70` | `sub_14015AA70` | Init final |
| `Stub_DevicePnP_CancelOidHandler` | (stub) | No-op |
| `KeAcquireSpinLockRaiseToDpc` | IAT → ntoskrnl.exe | Adquirir spinlock |
| `KeReleaseSpinLock` | IAT → ntoskrnl.exe | Liberar spinlock |
| `FUN_140008F4C` | `sub_140008F4C` | Post-insert init |
| `FUN_140479DE0` | `sub_140479DE0` | Cleanup |
| `FUN_14005DE40` | `sub_14005DE40` | Señalización |
| `RtSignalWdiTaskCompleted` | `sub_????????` | Señal WDI |
| `LogSimple` | `sub_1400023C4` | Logging |
| `LogEventNoName` | `sub_1400023EC` | Logging con datos |

---

## 12. Implicaciones de Seguridad

1. **Timeout de 10 segundos**: Un atacante podría causar DoS haciendo que el firmware no responda, forzando al driver a esperar 10 segundos.

2. **Lista global sin validación**: Si un atacante puede corromper `g_DeviceListHead`, podría causar corrupción de memoria en el kernel.

3. **Power callbacks**: Los handlers de power son puntos potenciales de ataque si no validan correctamente los parámetros.

4. **Lock atómico**: El uso de `LOCK` prefix en x86 es correcto para sincronización, pero si el flag se corrompe, podría causar deadlocks.

---

*Última actualización: análisis basado en ensamblador x64 y pseudocódigo de Ghidra 12.1.4. Los offsets fueron verificados contra el ensamblador original. Las correcciones críticas incluyen: StateCounter en `+0x81B558` (no `+0x1036AB`), TaskThreadContext en `PortCommonInfo + 0xEC8` (no `Sub648 + 0x28BC`), PropertyThreadContext en `PortCommonInfo + 0x1070`.*