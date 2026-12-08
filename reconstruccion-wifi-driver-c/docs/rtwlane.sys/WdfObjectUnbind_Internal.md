# WdfObjectUnbind_Internal

**Binario de origen:** `WDFLDR.SYS` (Framework WDF de Microsoft)

Función interna del framework WDF responsable de la **eliminación segura** de un objeto de una lista enlazada doble durante el proceso de desvinculación. Implementa protecciones estándar de seguridad en modo kernel.

> **[HECHO CRÍTICO]** Esta función pertenece al framework WDF, NO al driver de Realtek. Las funciones de logging (`sub_14000547C`) y la protección `__fastfail(3u)` son mecanismos estándar de Microsoft para garantizar la integridad del framework durante el teardown.

---

## 1. Firma y Convención

```c
NTSTATUS __fastcall WdfObjectUnbind_Internal(
    PVOID WdfObject,      // rcx → a1
    PVOID ContextOrFlags  // rdx → a2
);
```

**Retorna:** `NTSTATUS` (0 en éxito).
**Convención:** `__fastcall` x64.
**Binario:** `WDFLDR.SYS`.

---

## 2. Mapa de Control de Flujo

```mermaid
flowchart TD
    Start(["<b>WdfObjectUnbind_Internal</b><br/>(WdfObject, Context)"])
    Start --> VTableCheck["Llamada a VTable del objeto<br/>(Offset 96 + 32)"]
    VTableCheck --> Telemetry1["Wdf_LogTelemetry<br/>Evaluar estado de DeviceObject"]
    
    Telemetry1 --> Lock["KeEnterCriticalRegion()<br/>ExAcquireResourceExclusiveLite(ListLock)"]
    Lock --> ListSearch["Buscar 'WdfObject' en la lista doble<br/>(Inicio en v2 + 104)"]
    
    ListSearch --> Found{"¿Encontrado?"}
    Found -->|"SÍ"| IntegrityCheck{"¿Integridad de lista OK?<br/>(Flink/Blink válidos)"}
    IntegrityCheck -->|"NO"| FastFail["__fastfail(3u)<br/>FAST_FAIL_CORRUPT_LIST_ENTRY"]
    
    IntegrityCheck -->|"SÍ"| Remove["Eliminar de la lista de forma segura"]
    Remove --> Unlock1["ExReleaseResourceLite()<br/>KeLeaveCriticalRegion()"]
    Unlock1 --> CleanupObj["Limpieza específica del objeto"]
    
    Found -->|"NO"| Telemetry2["Wdf_LogError<br/>Objeto no encontrado"]
    CleanupObj --> Telemetry3
    Telemetry2 --> Telemetry3
    
    Telemetry3["Wdf_LogTelemetry final"] --> FinalLock["KeEnterCriticalRegion()<br/>ExAcquireResourceExclusiveLite(GlobalLock)"]
    FinalLock --> IncRef["++RefCount (Offset 0)"]
    IncRef --> FinalUnlock["ExReleaseResourceLite()<br/>KeLeaveCriticalRegion()"]
    FinalUnlock --> FinalCleanup["Limpieza final del objeto"]
    FinalCleanup --> Nullify["WdfObject->ParentPtr (Offset 40) = 0<br/>KeSetEvent(Event)"]
    Nullify --> End["Retornar 0"]

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style FastFail fill:#ffcdd2,stroke:#c62828,stroke-width:3px,color:#000
```

---

## 3. Hallazgos Arquitectónicos

| # | Hallazgo | Tipo | Detalle |
|---|----------|------|---------|
| 1 | **Protección `__fastfail(3u)`** | **Seguridad Kernel** | Estándar de Microsoft para prevenir explotación de corrupción de listas enlazadas. |
| 2 | **Logging Interno de WDF** | **Framework** | `Wdf_LogTelemetry` registra el estado del `DeviceObject` del framework durante el teardown. |
| 3 | **Sincronización Estricta** | **Diseño** | Uso correcto de `KeEnterCriticalRegion` y locks exclusivos para proteger listas y contadores. |

---

## 4. Funciones Vinculadas (Regla de Oro)

**Binario:** `WDFLDR.SYS`

### Llama a (Callees directos)
| Función | Dirección | Binario | Relación | Documentada en |
|---------|-----------|---------|----------|----------------|
| `KeEnterCriticalRegion` | IAT | `ntoskrnl.exe` | Deshabilita APCs | (externa) |
| `ExAcquireResourceExclusiveLite`| IAT | `ntoskrnl.exe` | Adquiere lock | (externa) |
| `ExReleaseResourceLite` | IAT | `ntoskrnl.exe` | Libera lock | (externa) |
| `KeLeaveCriticalRegion` | IAT | `ntoskrnl.exe` | Restaura APCs | (externa) |
| `__fastfail` | Intrinsic | `ntoskrnl.exe` | Terminación forzada | (externa) |
| `Wdf_LogTelemetry` | `sub_14000547C` | `WDFLDR.SYS` | Logging interno de WDF | [PENDIENTE] |
| `Wdf_LogError` | `sub_140008CD8` | `WDFLDR.SYS` | Logging de errores de WDF | [PENDIENTE] |
| `KeSetEvent` | IAT | `ntoskrnl.exe` | Señaliza evento | (externa) |
