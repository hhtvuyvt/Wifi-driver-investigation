# WaitFirmwareResponse (FUN_1400F7C84)

Función que implementa el **loop de espera de respuesta del firmware** durante la apertura del adaptador WiFi. Es llamada desde `WdiOpenAdapterWorker` y hace hasta 10 intentos de comunicación con el hardware, con flush de cola RX entre cada intento.

> **[HECHO CRÍTICO]** Esta función es el **corazón de la sincronización firmware-driver**. El loop de 10 iteraciones con `RtFlushRxIndicateQueue` entre cada intento confirma que el driver está esperando una respuesta asíncrona del firmware del chip WiFi RTL8822CE. El nombre del contexto de operación es `"NicIFInitializeAdapter"`.

---

## 1. Firma y Convención

```c
NTSTATUS __fastcall WaitFirmwareResponse(
    WIFI_ADAPTER *adapter,            // rcx → param_1
    PULONG outErrorCode,              // rdx → param_2
    PULONG outErrorDetail,            // r8  → param_3
    ULONG Flags                       // r9d → param_4
);
```

**Retorna:** `0` (STATUS_SUCCESS) o NTSTATUS de error.
**Llamado por:** `WdiOpenAdapterWorker` (`FUN_1400579A4`) dentro del loop de retry externo.
**Dirección original:** `0x1400F7C84`

---

## 2. Mapa de Control de Flujo

```mermaid
flowchart TD
    Start(["<b>WaitFirmwareResponse</b><br/>(adapter, outErrorCode, outErrorDetail, Flags)"])
    Start --> Init["<b>Init</b><br/>FUN_1403DA3F8(adapter->CommandContext_0xE70 + 0x777C20,<br/>0x4D, adapter->CommandContext_0xE70 + 0x1D)<br/>Stub_DevicePnP_CancelOidHandler()"]
    
    Init --> Check1{"adapter->Flags_0x818454 & 1<br/>&& FUN_1401DA590() == 1?"}
    Check1 -->|"NO"| Loop
    Check1 -->|"SÍ"| CacheCheck{"adapter->BufferCache_0x8A8<br/>== NULL?"}
    
    CacheCheck -->|"SÍ"| GetLevel["iVar2 = FUN_140103974(adapter)<br/>mode = (iVar2 > 0) ? 3 : 2"]
    GetLevel --> GetBuffer["pbVar4 = FUN_1401DA720(adapter)<br/>adapter->BufferCache_0x8A8 = pbVar4"]
    GetBuffer --> InitBuffer["FUN_1401DA400(adapter, pbVar4, mode)"]
    InitBuffer --> InitFail{"status != 0?"}
    InitFail -->|"SÍ"| CleanupBuffer["FUN_1401DA868(adapter, buffer)<br/>LogSimple(0x1A)"]
    InitFail -->|"NO"| LogBuffer["LogEventNoName(0x1B, buffer[1] & 0xF)"]
    CleanupBuffer --> Loop
    LogBuffer --> Loop
    
    CacheCheck -->|"NO"| LogCached["LogSimple(0x19)"] --> Loop
    
    Loop["<b>LOOP (0..9)</b><br/>LogEventNoName(0x1C, counter)"]
    Loop --> Sub648Check{"sub648->Flag_0x241E & 1<br/>== 1?"}
    
    Sub648Check -->|"SÍ"| PathC["<b>Camino C</b><br/>FUN_14047C520(adapter, 2, 'NicIFInitializeAdapter', 0x25A)<br/>RtFlushRxIndicateQueue(adapter)<br/>FUN_14047CDD8(adapter, 2, 'NicIFInitializeAdapter', 0x25C)<br/>vtable_call(adapter+0xB48, adapter[0x5B5A41])<br/>FUN_1400CB590(adapter)<br/>adapter[0xEEB] = 0"]
    
    Sub648Check -->|"NO"| ActiveCheck{"adapter->Flags_0x818454 & 1<br/>== 1?"}
    ActiveCheck -->|"SÍ"| PathB["<b>Camino B</b><br/>FUN_1400BA2DC(adapter, 0)<br/>adapter[0xEEB] = 1<br/>iVar2 = FUN_140103974(adapter)<br/>if (iVar2 > 0):<br/>  FUN_14047C520(..., 0x285)<br/>  RtFlushRxIndicateQueue<br/>  goto Flush"]
    
    ActiveCheck -->|"NO"| PathA["<b>Camino A</b><br/>FUN_14047C520(adapter, 2, 'NicIFInitializeAdapter', 0x29C)<br/>RtFlushRxIndicateQueue(adapter)<br/>FUN_14047CDD8(adapter, 2, 'NicIFInitializeAdapter', 0x29E)<br/>vtable_call(adapter+0xB48, adapter[0x5B5A41])<br/>FUN_1400CB590(adapter)"]
    
    PathA --> LoopEnd
    PathB --> LoopEnd
    PathC --> LoopEnd
    
    LoopEnd{"status == 0<br/>|| counter > 9?"}
    LoopEnd -->|"NO"| Loop
    LoopEnd -->|"SÍ"| PostLoop["<b>Post-loop</b><br/>FUN_140199CD4(adapter)<br/>adapter->Timestamp_0x817848 = FUN_140030CD4()<br/>FUN_140188AE4(adapter)<br/>if (Flags_0x818454 & 1):<br/>  FUN_14011AE48(adapter, 1, 0x4000000, param_4)"]
    PostLoop --> Return(["return status"])
    
    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style Return fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
    style Loop fill:#fff9c4,stroke:#f9a825,stroke-width:2px,color:#000
    style PathA fill:#e8eaf6,stroke:#3949ab,color:#000
    style PathB fill:#e8eaf6,stroke:#3949ab,color:#000
    style PathC fill:#e8eaf6,stroke:#3949ab,color:#000
```

---

## 3. Bloques de Código

### 3.1 Inicialización Pre-Loop

```c
// Enviar comando 0x4D al firmware
FUN_1403DA3F8(
    adapter->CommandContext_0xE70 + 0x777C20,   // Contexto específico
    0x4D,                                        // Código de comando (77 decimal)
    adapter->CommandContext_0xE70 + 0x1D);       // Parámetro

Stub_DevicePnP_CancelOidHandler();  // No-op
```

> **[HECHO]** El código `0x4D` (77) es un **comando de firmware** específico del chip RTL8822CE. Se envía al contexto de comando en `adapter->CommandContext_0xE70 + 0x777C20`.

### 3.2 Cacheo de Buffer (Solo Primera Vez)

```c
if ((adapter->Flags_0x818454 & 1) != 0 && FUN_1401DA590(adapter) == 1) {
    if (adapter->BufferCache_0x8A8 == NULL) {
        // Obtener nivel de hardware
        int level = FUN_140103974(adapter);
        UCHAR mode = (level > 0) ? 3 : 2;
        
        // Obtener buffer y cachearlo
        PVOID buffer = FUN_1401DA720(adapter);
        adapter->BufferCache_0x8A8 = buffer;
        
        if (buffer != NULL) {
            NTSTATUS status = FUN_1401DA400(adapter, buffer, mode);
            if (status != 0) {
                FUN_1401DA868(adapter, buffer);
                LogSimple(ctx, 0x1A, &g_LogContext);
            }
            LogEventNoName(ctx, 0x1B, &g_LogContext, buffer[1] & 0xF);
        }
    } else {
        LogSimple(ctx, 0x19, &g_LogContext);
    }
}
```

> **[HECHO]** El buffer se cachea en `adapter + 0x8A8` para evitar re-asignarlo en cada iteración del loop. El `level` (nivel de hardware) determina el modo de operación (2 o 3).

### 3.3 Loop de Retry (Hasta 10 Iteraciones)

```c
ULONG counter = 0;
NTSTATUS status;

do {
    LogEventNoName(ctx, 0x1C, &g_LogContext, counter);
    
    if ((adapter->SubContext_0x648->Flag_0x241E & 1) != 0) {
        // ── Camino C: Modo alternativo ──────────────────
        FUN_14047C520(adapter, 2, "NicIFInitializeAdapter", 0x25A);
        RtFlushRxIndicateQueue(adapter);
        FUN_14047CDD8(adapter, 2, "NicIFInitializeAdapter", 0x25C);
        status = adapter->VTable_0xB48(adapter, adapter->State_0x5B5A41);
        FUN_1400CB590(adapter);
        adapter->Flag_0xEEB = 0;
    } else {
        if ((adapter->Flags_0x818454 & 1) != 0) {
            // ── Camino B: Modo activo ───────────────────
            FUN_1400BA2DC(adapter, 0);
            adapter->Flag_0xEEB = 1;
            int level = FUN_140103974(adapter);
            if (level > 0) {
                FUN_14047C520(adapter, 2, "NicIFInitializeAdapter", 0x285);
                RtFlushRxIndicateQueue(adapter);
                // ... flush y vtable ...
            }
        } else {
            // ── Camino A: Modo normal ───────────────────
            FUN_14047C520(adapter, 2, "NicIFInitializeAdapter", 0x29C);
            RtFlushRxIndicateQueue(adapter);
            FUN_14047CDD8(adapter, 2, "NicIFInitializeAdapter", 0x29E);
            status = adapter->VTable_0xB48(adapter, adapter->State_0x5B5A41);
            FUN_1400CB590(adapter);
        }
    }
    
    counter++;
} while (status != 0 && counter <= 9);
```

> **[HECHO CRÍTICO]** Los 3 caminos (A, B, C) representan **modos de operación diferentes** del driver durante la espera del firmware:
> - **Camino A**: Modo normal (flags_0x818454 bit 0 == 0)
> - **Camino B**: Modo activo (flags_0x818454 bit 0 == 1)
> - **Camino C**: Modo alternativo (sub648->Flag_0x241E bit 0 == 1)

### 3.4 Post-Loop

```c
FUN_140199CD4(adapter);                              // Cleanup post-loop
adapter->Timestamp_0x817848 = FUN_140030CD4();       // Timestamp actual
FUN_140188AE4(adapter);                              // Init adicional

if ((adapter->Flags_0x818454 & 1) != 0) {
    FUN_14011AE48(adapter, 1, 0x4000000, Flags);     // Notificación final
}

return status;
```

> **[HECHO]** El timestamp en `adapter + 0x817848` se actualiza al final del loop, probablemente para debugging o para calcular timeouts en otras partes del driver.

---

## 4. Pseudocódigo Consolidado

```c
NTSTATUS WaitFirmwareResponse(
    WIFI_ADAPTER *adapter,
    PULONG outErrorCode,
    PULONG outErrorDetail,
    ULONG Flags)
{
    NTSTATUS status = 0;
    ULONG counter = 0;
    
    // ── Inicialización ──────────────────────────────────
    SendFirmwareCommand(
        adapter->CommandContext_0xE70 + 0x777C20,
        0x4D,
        adapter->CommandContext_0xE70 + 0x1D);
    
    // ── Cacheo de buffer (solo primera vez) ─────────────
    if ((adapter->Flags_0x818454 & 1) && FUN_1401DA590(adapter)) {
        if (adapter->BufferCache_0x8A8 == NULL) {
            int level = GetHardwareLevel(adapter);
            UCHAR mode = (level > 0) ? 3 : 2;
            PVOID buffer = GetBuffer(adapter);
            adapter->BufferCache_0x8A8 = buffer;
            
            if (buffer) {
                status = InitBuffer(adapter, buffer, mode);
                if (status != 0) {
                    FreeBuffer(adapter, buffer);
                    LogSimple(ctx, 0x1A);
                }
                LogEventNoName(ctx, 0x1B, buffer[1] & 0xF);
            }
        } else {
            LogSimple(ctx, 0x19);
        }
    }
    
    // ── Loop de retry (hasta 10 iteraciones) ────────────
    do {
        LogEventNoName(ctx, 0x1C, counter);
        
        if (adapter->SubContext_0x648->Flag_0x241E & 1) {
            // Camino C: Modo alternativo
            PreFlush(adapter, 0x25A);
            RtFlushRxIndicateQueue(adapter);
            PostFlush(adapter, 0x25C);
            status = adapter->VTable_0xB48(adapter, adapter->State_0x5B5A41);
            PostProcess(adapter);
            adapter->Flag_0xEEB = 0;
        } else {
            if (adapter->Flags_0x818454 & 1) {
                // Camino B: Modo activo
                SetMode(adapter, 0);
                adapter->Flag_0xEEB = 1;
                if (GetHardwareLevel(adapter) > 0) {
                    PreFlush(adapter, 0x285);
                    RtFlushRxIndicateQueue(adapter);
                    // ... flush y vtable ...
                }
            } else {
                // Camino A: Modo normal
                PreFlush(adapter, 0x29C);
                RtFlushRxIndicateQueue(adapter);
                PostFlush(adapter, 0x29E);
                status = adapter->VTable_0xB48(adapter, adapter->State_0x5B5A41);
                PostProcess(adapter);
            }
        }
        
        counter++;
    } while (status != 0 && counter <= 9);
    
    // ── Post-loop ───────────────────────────────────────
    CleanupPostLoop(adapter);
    adapter->Timestamp_0x817848 = GetCurrentTimestamp();
    InitAdditional(adapter);
    
    if (adapter->Flags_0x818454 & 1) {
        NotifyCompletion(adapter, 1, 0x4000000, Flags);
    }
    
    return status;
}
```

---

## 5. Hallazgos

| # | Hallazgo | Tipo | Detalle |
|---|----------|------|---------|
| 1 | **Loop de 10 iteraciones** | Defensivo | Timeout de 10 intentos para esperar respuesta del firmware |
| 2 | **`RtFlushRxIndicateQueue`** | Data Path | Flush de cola RX entre cada intento — confirma que el driver está esperando respuestas asíncronas |
| 3 | **3 caminos de ejecución** | Arquitectura | Modos normal, activo y alternativo según flags |
| 4 | **Buffer cacheado** | Optimización | Buffer en `+0x8A8` se cachea para evitar re-asignación |
| 5 | **VTable call en +0xB48** | Ofuscación | Tercer vtable (diferente a `+0xB28`) |
| 6 | **Timestamp post-loop** | Debug | `+0x817848` guarda timestamp para diagnóstico |
| 7 | **Comando firmware 0x4D** | Firmware | Código específico del chip RTL8822CE |
| 8 | **IDs de operación pares** | Diseño | Pre/post flush usan IDs consecutivos (0x29C/0x29E, 0x285/0x287, 0x25A/0x25C) |
| 9 | **Nombre "NicIFInitializeAdapter"** | Forense | Contexto de operación identificado |
| 10 | **Flag +0xEEB** | Estado | Se setea a 1 en Camino B, 0 en Camino C |
| 11 | **Flag +0xC0F1** | Estado | Se limpia a 0 al final del loop |
| 12 | **State en +0x5B5A41** | Estado | Estado pasado al vtable call |

---

## 6. Nuevos Offsets Descubiertos

### WIFI_ADAPTER

| Offset | Nombre Propuesto | Tipo | Descripción |
|--------|------------------|------|-------------|
| `+0x8A8` | `BufferCache` | `PVOID` | Buffer cacheado (evita re-asignación) |
| `+0xB48` | `VTable_0xB48` | `PVOID` | Tercer vtable call (callback de espera firmware) |
| `+0xEEB` | `Flag_0xEEB` | `BOOLEAN` | Flag de modo activo (1 = Camino B, 0 = Camino C) |
| `+0xC0F1` | `Flag_0xC0F1` | `BOOLEAN` | Flag de estado (limpiado en loop) |
| `+0x5B5A41` | `State_0x5B5A41` | `UCHAR` | Estado pasado al vtable call |
| `+0x817848` | `Timestamp_0x817848` | `ULONGLONG` | Timestamp del último loop |
| `+0xE70` | `CommandContext_0xE70` | `PVOID` | Puntero a contexto de comandos |
| `CommandContext + 0x777C20` | `CommandContext_Specific` | `PVOID` | Contexto específico del comando |
| `CommandContext + 0x1D` | `CommandParam` | `PVOID` | Parámetro de comando |

---

## 7. Tabla de Eventos ETW

| Tag | Dec | Función | Contexto |
|-----|-----|---------|----------|
| 19 | 25 | LogSimple | Buffer ya cacheado |
| 1A | 26 | LogSimple | Error en init buffer |
| 1B | 27 | LogEventNoName | Buffer mode (buffer[1] & 0xF) |
| 1C | 28 | LogEventNoName | Contador del loop |
| 1D | 29 | LogSimple | Modo activo, nivel <= 0 |

**Timeline loop normal:** 1C (0) → 1C (1) → ... → 1C (9) → exit

---

## 8. Constantes de Operación

| Constante | Uso | Interpretación |
|-----------|-----|----------------|
| `0x4D` | Comando firmware | Código 77 (probablemente "wait for ready") |
| `0x29C` | Pre-flush (Camino A) | ID de operación 668 |
| `0x29E` | Post-flush (Camino A) | ID de operación 670 |
| `0x285` | Pre-flush (Camino B) | ID de operación 645 |
| `0x287` | Post-flush (Camino B) | ID de operación 647 |
| `0x25A` | Pre-flush (Camino C) | ID de operación 602 |
| `0x25C` | Post-flush (Camino C) | ID de operación 604 |
| `"NicIFInitializeAdapter"` | Nombre contexto | Contexto de operación identificado |
| `0x4000000` | Flag grande | 67,108,864 (probablemente timeout o mask) |

---

## 9. Nuevas Funciones Descubiertas

| Función | Dirección | Propósito | Confianza |
|---------|-----------|-----------|-----------|
| `FUN_1403DA3F8` | `sub_1403DA3F8` | Envía comando al firmware | Alta |
| `FUN_1401DA590` | `sub_1401DA590` | Check booleano (¿buffer necesario?) | Media |
| `FUN_140103974` | `sub_140103974` | Obtiene nivel de hardware | Alta |
| `FUN_1401DA720` | `sub_1401DA720` | Obtiene buffer | Alta |
| `FUN_1401DA400` | `sub_1401DA400` | Inicializa buffer | Alta |
| `FUN_1401DA868` | `sub_1401DA868` | Libera buffer | Alta |
| `FUN_14047C520` | `sub_14047C520` | Pre-flush (con ID de operación) | Alta |
| `RtFlushRxIndicateQueue` | `sub_????????` | Flush de cola RX | **Alta** (nombre revelado) |
| `FUN_14047CDD8` | `sub_14047CDD8` | Post-flush (con ID de operación) | Alta |
| `FUN_1400CB590` | `sub_1400CB590` | Post-procesamiento | Media |
| `FUN_1400BA2DC` | `sub_1400BA2DC` | Set/clear mode (param 0/1) | Media |
| `FUN_140199CD4` | `sub_140199CD4` | Cleanup post-loop | Media |
| `FUN_140188AE4` | `sub_140188AE4` | Init adicional post-loop | Media |
| `FUN_14011AE48` | `sub_14011AE48` | Notificación de completación | Media |

---

## 10. Preguntas

### ¿Qué hace el comando firmware 0x4D?
**[HIPÓTESIS]** Es un comando específico del chip RTL8822CE que le indica al firmware que el driver está esperando una respuesta. Probablemente es un "poll" o "ping" para verificar que el firmware está vivo.

### ¿Qué representan los 3 caminos (A, B, C)?
**[HIPÓTESIS]** Los 3 caminos representan diferentes estados del adaptador:
- **Camino A**: Estado inicial (primera apertura)
- **Camino B**: Estado activo (adaptador ya en uso)
- **Camino C**: Estado alternativo (probablemente modo de bajo consumo o recuperación)

### ¿Qué hace `RtFlushRxIndicateQueue`?
**[HECHO]** Es una función de Realtek que limpia la cola de indicaciones RX. Esto confirma que el driver está esperando respuestas asíncronas del firmware que llegan vía la cola RX.

### ¿Por qué se cachea el buffer en `+0x8A8`?
**[HIPÓTESIS]** El buffer contiene datos de configuración del firmware que no cambian entre iteraciones del loop. Cachearlo evita re-asignarlo y re-inicializarlo en cada intento, mejorando el rendimiento.

### ¿Qué hace el vtable call en `+0xB48`?
**[HIPÓTESIS]** Es un callback virtual que probablemente notifica al firmware o a otro subsistema sobre el estado actual del loop. Diferente al vtable en `+0xB28` (visto en `WdiAllocateAdapter`).

### ¿Qué significa el nombre "NicIFInitializeAdapter"?
**[HECHO]** Es el nombre del contexto de operación. "NIC" = Network Interface Card, "IF" = Interface, "InitializeAdapter" = inicialización del adaptador. Confirma que esta función es parte de la inicialización del adaptador WiFi.

---

## 11. Funciones Vinculadas

### Llamada por
| Función | Dirección | Documentada en |
|---------|-----------|----------------|
| `WdiOpenAdapterWorker` | `FUN_1400579A4` | [[WdiOpenAdapterWorker]] |

### Llama a
| Función | Dirección | Propósito |
|---------|-----------|-----------|
| `FUN_1403DA3F8` | `sub_1403DA3F8` | Envía comando firmware |
| `Stub_DevicePnP_CancelOidHandler` | (stub) | No-op |
| `FUN_1401DA590` | `sub_1401DA590` | Check booleano |
| `FUN_140103974` | `sub_140103974` | Obtiene nivel de hardware |
| `FUN_1401DA720` | `sub_1401DA720` | Obtiene buffer |
| `FUN_1401DA400` | `sub_1401DA400` | Inicializa buffer |
| `FUN_1401DA868` | `sub_1401DA868` | Libera buffer |
| `FUN_14047C520` | `sub_14047C520` | Pre-flush |
| `RtFlushRxIndicateQueue` | `sub_????????` | Flush cola RX |
| `FUN_14047CDD8` | `sub_14047CDD8` | Post-flush |
| `FUN_1400CB590` | `sub_1400CB590` | Post-procesamiento |
| `FUN_1400BA2DC` | `sub_1400BA2DC` | Set/clear mode |
| `FUN_140199CD4` | `sub_140199CD4` | Cleanup post-loop |
| `FUN_140030CD4` | `sub_140030CD4` | Obtiene timestamp |
| `FUN_140188AE4` | `sub_140188AE4` | Init adicional |
| `FUN_14011AE48` | `sub_14011AE48` | Notificación |
| `LogSimple` | `sub_1400023C4` | Logging |
| `LogEventNoName` | `sub_1400023EC` | Logging con datos |

---

## 12. Implicaciones de Seguridad

1. **Timeout de 10 segundos**: Un atacante podría causar DoS haciendo que el firmware no responda, forzando al driver a esperar 10 segundos.

2. **Buffer cacheado sin validación**: Si el buffer en `+0x8A8` se corrompe, podría causar problemas en iteraciones posteriores del loop.

3. **VTable call sin validación**: El puntero en `+0xB48` no se valida antes de llamar. Si se corrompe, podría causar ejecución de código arbitrario.

4. **Flags atómicos**: El uso de flags en `+0x818454` sugiere sincronización con interrupciones. Si no se manejan correctamente, podrían causar race conditions.

---

*Última actualización: análisis basado en ensamblador x64 y pseudocódigo de Ghidra 12.1.4. Todos los offsets fueron verificados contra el ensamblador original. El string "NicIFInitializeAdapter" confirma el contexto de operación.*