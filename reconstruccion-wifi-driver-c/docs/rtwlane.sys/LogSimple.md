---
tags: [driver, realtek, function, logging, etw, kernel, windows]
aliases: [LogSimple, sub_1400023C4]
status: complete
confidence: high
---
# LogSimple

Wrapper mínimo del sistema de logging del driver. Envía un evento
ETW **sin datos extra** a través del dispatcher central
`g_LogDispatchFn`. Es la función de logging **más usada** en todo
el driver.

> **[HECHO]** `LogSimple` es simplemente `LogRich` sin descriptores
> de datos. Ambos usan el mismo EventType `43`. La diferencia está
> solo en los datos adjuntos.

---

## 1. Relación con otras funciones

| Función                           | Rol                   | Relación                                         |
| --------------------------------- | --------------------- | ------------------------------------------------ |
| [[LogRich]]                       | Log con 3 datos extra | Misma función interna, más descriptores          |
| [[LogEventNoName]]                | Log con 1 error code  | Misma función interna, 1 descriptor              |
| [[LogNamedEvent]]                 | Log con string        | Misma función interna, string descriptor         |
| `g_LogDispatchFn`                 | Dispatcher central    | **Todas** las funciones de logging llaman a esta |
| [[RegisterDeviceOrReportAnomaly]] | Usuaria principal     | Tags 10, 12, 17                                  |
| [[WdiAllocateAdapter]]            | Usuaria               | Tags 24, 31, 32, 35, 36, 37, 38                  |

---

## 2. Firma y Convención

```c
__int64 __fastcall LogSimple(
    __int64         a1,    // rcx → ContextPtr (DeviceObject->ContextPtr)
    unsigned __int16 a2,   // rdx → Tag (ETW event tag)
    __int64         a3);   // r8  → LogData (contexto de logging)
```

**Retorna:** resultado de `g_LogDispatchFn`.

**Dirección original:** `0x1400023C4`

---

## 3. Código Decompilado

```c
__int64 LogSimple(__int64 a1, unsigned __int16 a2, __int64 a3)
{
    return g_LogDispatchFn(
        a1,     // ContextPtr
        43,     // EventType (0x2B)
        a3,     // LogData
        a2,     // Tag
        0       // Sin descriptores de datos
    );
}
```

---

## 4. Código Ensamblado

```x64asm
LogSimple proc near
    mov     rax, cs:g_LogDispatchFn   ; destino para CFG
    mov     edx, 2Bh                   ; EventType = 43
    movzx   r9d, r8w                   ; Tag (arg2 original → r9)
    ; r8 = LogData (arg3 ya está en r8)
    ; rcx = ContextPtr (arg1 ya está en rcx)
    xor     r10d, r10d                 ; terminator = 0
    call    cs:__guard_dispatch_icall_fptr  ; CFG indirect call
    retn
LogSimple endp
```

> **[HECHO]** La llamada usa `__guard_dispatch_icall_fptr` (Control
> Flow Guard). El destino real se carga en `rax` y el CFG lo valida
> antes del salto indirecto.

---

## 5. Mapa de Control de Flujo

```mermaid
flowchart LR
    Start(["<b>LogSimple</b><br/>(ctx, tag, data)"])
    Start --> Dispatch["<b>g_LogDispatchFn</b><br/>EventType=43<br/>LogData, Tag<br/>0 descriptores<br/>Terminator=0"]
    Dispatch --> End(["return result"])

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style Dispatch fill:#fff9c4,stroke:#f9a825,stroke-width:2px,color:#000
    style End fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
```

---

## 6. Sistema de Logging Completo

### `g_LogDispatchFn` — Dispatcher central

```c
typedef NTSTATUS (*PFN_LOG_DISPATCH)(
    PVOID           ContextPtr,    // arg1: DeviceObject->ContextPtr
    ULONG           EventType,     // arg2: 43 (simple y rich)
    PVOID           LogData,       // arg3: contexto de logging
    ULONG           Tag,           // arg4: ETW tag
    PVOID           Desc0,         // arg5: descriptor de datos
    ULONG           Size0,         // arg6: tamaño
    PVOID           Desc1,         // arg7: descriptor de datos
    ULONG           Size1,         // arg8: tamaño
    PVOID           Desc2,         // arg9: descriptor de datos
    ULONG           Size2,         // arg10: tamaño
    PVOID           Terminator     // arg11: 0 = fin
);
```

### Patrón de las 4 funciones de logging

| Función | EventType | Descriptores | Terminador |
|---------|-----------|-------------|------------|
| **`LogSimple`** | `43` | **0** | `0` |
| `LogEventNoName` | `43` | 1 (error, 4B) | `0` |
| `LogRich` | `43` | 3 (x, y, z; 4B c/u) | `0` |
| `LogNamedEvent` | `43` | 1 (string) | `0` |

**[HECHO]** Todas usan el **mismo EventType `43`**. La diferencia
es solo el número de descriptores de datos adjuntos. El patrón de
`(puntero, tamaño)` es idéntico a `EtwWriteWrapper`.

---

## 7. Tags ETW usados con LogSimple

| Tag | Contexto | Función que llama | TipoBus min |
|-----|----------|-------------------|-------------|
| 10 | Pre-init check | [[RegisterDeviceOrReportAnomaly]] | >= 4 |
| 12 | WdfDriverCreate OK | [[RegisterDeviceOrReportAnomaly]] | >= 4 |
| 17 | NDIS < 6.50 | [[RegisterDeviceOrReportAnomaly]] | >= 2 |
| 24 | WdiAllocateAdapter inicio | [[WdiAllocateAdapter]] | >= 4 |
| 31 | PCI check fail | [[WdiAllocateAdapter]] | >= 4 |
| 32 | Insufficient resources | [[WdiAllocateAdapter]] | >= 4 |
| 35 | Post-init fail | [[WdiAllocateAdapter]] | >= 2 |
| 36 | Pre-check fail | [[WdiAllocateAdapter]] | >= 4 |
| 37 | Alloc success | [[WdiAllocateAdapter]] | >= 4 |
| 38 | Alloc cleanup | [[WdiAllocateAdapter]] | >= 4 |

---

## 8. Check de logging (patrón repetido)

Cada llamada a `LogSimple` está protegida por el mismo triple check:

```c
if (DeviceObject != (PDEVICE_OBJECT)&DeviceObject    // lista no vacía
    && BYTE1(DeviceObject->Timer) >= N                // TipoBus >= nivel
    && (HIDWORD(DeviceObject->Timer) & 2) != 0)       // Flags bit 1
{
    LogSimple(DeviceObject->AttachedDevice, TAG, &g_LogContext);
}
```

| Campo real | Offset | Propósito |
|-----------|--------|-----------|
| `IsListEmpty(&g_DeviceListHead_Sentinel)` | — | ¿Hay device activo? |
| `TipoBus` | +0x29 | Nivel de verbosidad (2-5) |
| `Flags` | +0x2C | Bit 1 = logging general habilitado |
| `ContextPtr` | +0x18 | Contexto para el log |

---

## 9. Globales Tocados

| Global | Operación | Detalle |
|--------|-----------|---------|
| `g_LogDispatchFn` (`0x140A7BB08`) | Read (call) | Dispatcher central de logging |

---

## 10. Hallazgos

| # | Hallazgo | Tipo | Detalle |
|---|----------|------|---------|
| 1 | Wrapper de 1 línea | **Simplicidad** | Solo llama a `g_LogDispatchFn` |
| 2 | EventType `43` (0x2B) | **Formato** | Mismo para LogSimple y LogRich |
| 3 | 0 descriptores de datos | **Diferencia con LogRich** | La única diferencia |
| 4 | CFG indirect call | **Seguridad** | `__guard_dispatch_icall_fptr` protege la llamada |
| 5 | Patrón variadic descriptors | **Arquitectura** | `(ptr, size)` pairs + terminator, como ETW |
| 6 | Tag como `unsigned __int16` | **Formato** | Máximo 65535 tags |

---

## 11. Preguntas

### ¿Quién llena `g_LogDispatchFn`?

**[HIPÓTESIS alta]** Probablemente `InitCallbackState` o
`RegisterDevicesOrWmi`. El puntero está en `0x140A7BB08` y se
inicializa durante la fase temprana de `RegisterDeviceOrReportAnomaly`.
**[PENDIENTE]** Verificar en `InitCallbackState`.

### ¿Qué hace `g_LogDispatchFn` internamente?

**[HIPÓTESIS alta]** Probablemente un `EtwWrite` con los
descriptores empaquetados. Es el equivalente al `EtwWriteWrapper`
pero con un formato de log más estructurado.

### ¿Por qué EventType `43`?

**[HIPÓTESIS]** `43` = `0x2B`. Podría ser un opcode ETW o un
tipo de evento custom del framework. **[PENDIENTE]** Verificar
contra documentación ETW de Windows.

---

## 12. Funciones Vinculadas

| Función                           | Dirección       | Relación               | Documentada en                    |
| --------------------------------- | --------------- | ---------------------- | --------------------------------- |
| `g_LogDispatchFn`                 | `0x140A7BB08`   | Dispatcher central     | (data)                            |
| [[LogRich]]                       | `sub_14000F1C4` | Versión con 3 extras   | [[LogRich]]                       |
| [[LogEventNoName]]                | `sub_1400023EC` | Versión con error code | [[LogEventNoName]]                |
| [[LogNamedEvent]]                 | `sub_14000F464` | Versión con string     | [[LogNamedEvent]]                 |
| [[RegisterDeviceOrReportAnomaly]] | `sub_140040950` | Usuaria principal      | [[RegisterDeviceOrReportAnomaly]] |
| [[WdiAllocateAdapter]]            | `sub_140055FF0` | Usuaria                | [[WdiAllocateAdapter]]            |
| [[DeviceObject]]                  | `0x1405A4000`   | Source del ContextPtr  | DeviceObject struct               |

---

*Última actualización: análisis completo basado en desensamblado binario
(x64, IDA Free decompiler + asm verification). Todas las afirmaciones
marcadas [HECHO] están verificadas contra el código máquina.*