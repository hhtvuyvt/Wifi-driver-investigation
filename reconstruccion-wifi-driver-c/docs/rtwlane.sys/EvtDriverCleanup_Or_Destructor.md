# EvtDriverCleanup_Or_Destructor

Función responsable de la **destrucción simétrica y segura** de los recursos vinculados en `DriverEntry`. Su propósito es deshacer el registro de clases WDF y liberar la vinculación con el framework KMDF, actuando como el mecanismo de rollback en caso de fallo o durante la descarga del driver.

> **[HECHO CRÍTICO]** Esta función no solo llama a la API de WDF, sino que el driver implementa un **wrapper de telemetría personalizado** para registrar (log) el proceso de desvinculación, demostrando un nivel inusual de rastreo interno por parte de Realtek.

---

## 1. Firma y Convención

```c
NTSTATUS __fastcall EvtDriverCleanup_Or_Destructor(void);
```

**Retorna:** `NTSTATUS` (El resultado de la desvinculación de WDF).
**Convención:** `__fastcall` x64.
**Llamado por:** [[DriverEntry]] (en la ruta de error de los Gates 1 o 2).

---

## 2. Mapa de Control de Flujo

```mermaid
flowchart TD
    Start(["<b>EvtDriverCleanup_Or_Destructor</b>"])
    Start --> PreUnbind["<b>PreUnbind_Cleanup</b><br/>Itera la tabla de clases WDF<br/>y ejecuta CustomUnbind o Default Unbind"]
    PreUnbind --> TelemetryWrapper["<b>WdfVersionUnbind Wrapper</b><br/>(Código personalizado de Realtek)"]
    TelemetryWrapper --> RealUnbind["sub_1400041E0<br/>(Llamada real a __imp_WdfVersionUnbind)"]
    RealUnbind --> LogTelemetry["sub_14000547C<br/>Log de telemetría del estado del DeviceObject"]
    LogTelemetry --> Return["Retornar resultado de la unbind"]

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style PreUnbind fill:#fff9c4,stroke:#f9a825,stroke-width:2px,color:#000
    style TelemetryWrapper fill:#f3e5f5,stroke:#6a1b9a,stroke-width:2px,color:#000
```

---

## 3. Bloques de Código y Análisis Forense

### 3.1 La Orquestación de la Limpieza
```c
__int64 EvtDriverCleanup_Or_Destructor()
{
  // 1. Deshacer vinculaciones de clases específicas
  PreUnbind_Cleanup((PWDF_BIND_INFO)&WDF_BIND_INFO);
  
  // 2. Desvincular el framework WDF principal
  return WdfVersionUnbind(&DestinationString, &WDF_BIND_INFO, pWdfGlobals);
}
```

### 3.2 Iteración de la Tabla de Clases (`PreUnbind_Cleanup`)
```c
void *__fastcall PreUnbind_Cleanup(PWDF_BIND_INFO BindInfo)
{
  void *result;
  _QWORD *entry;
  // customUnbindFn está en entry[8]

  result = g_CurrentClassEntry;
  entry = &ClassBindTable_Entries;
  
  // Iterar mientras no lleguemos al final de las entradas procesadas
  if (g_CurrentClassEntry != &ClassBindTable_Header && &ClassBindTable_Entries <= g_CurrentClassEntry)
  {
    do
    {
      // entry[8] = Offset 0x40 (8 * 8 bytes). ¡Coincide con CustomUnbindFn!
      customUnbindFn = entry[8]; 
      
      if (customUnbindFn != nullptr) {
        // Si hay un unbind personalizado, se le pasa WdfVersionUnbindClass como callback
        result = customUnbindFn(WdfVersionUnbindClass, BindInfo, pWdfGlobals, entry);
      } else {
        // Si no, se usa el unbind por defecto de WDF
        result = WdfVersionUnbindClass(BindInfo, pWdfGlobals, entry);
      }
      
      // entry += 10 -> Avanza 10 QWORDS (80 bytes = 0x50). 
      // ¡Coincide perfectamente con sizeof(WDF_CLASS_BIND_ENTRY)!
      entry += 10;
    }
    while (entry <= (_QWORD *)g_CurrentClassEntry);
  }
  return result;
}
```
> **[HECHO MATEMÁTICO]** Este código es la **prueba definitiva** de que nuestra estructura `WDF_CLASS_BIND_ENTRY` es correcta. `entry[8]` accede al offset `0x40`, y `entry += 10` avanza exactamente `0x50` bytes, validando el tamaño total de la estructura que dedujimos anteriormente.

### 3.3 El Wrapper de Telemetría (El Hallazgo Sorpresa)
*Nota: Este es el código que proporcionaste. No es el código de Microsoft, es un wrapper interno del driver.*
```c
__int64 __fastcall WdfVersionUnbind_Wrapper(__int64 a1, __int64 a2, __int64 a3)
{
  int v3; 
  unsigned int v4; 

  // 1. Llamar a la función real de limpieza/unbind (probablemente sub_1400041E0)
  v4 = sub_1400041E0(a2, a3);
  
  // 2. Evaluar condiciones de logging basadas en el DeviceObject global
  LOBYTE(v3) = DeviceObject != (PDEVICE_OBJECT)&DeviceObject
            && (HIDWORD(DeviceObject->Timer) & 1) != 0
            && BYTE1(DeviceObject->Timer) >= 4u;
            
  // 3. Si se cumplen las condiciones, enviar log de telemetría
  if (v3 != 0 || off_14000D008 != &off_14000D008)
  {
    LOBYTE(v5) = off_14000D008 != &off_14000D008;
    // sub_14000547C es probablemente LogEventNoName o similar
    sub_14000547C(DeviceObject->AttachedDevice, v3, v5, v6, 4);
  }
  
  return v4; // Retornar el resultado de la unbind real
}
```
> **[HECHO CRÍTICO]** Realtek intercepta o envuelve la llamada de desvinculación para registrar el estado del `DeviceObject` (usando los campos `Timer` que ya identificamos como `TipoBus` y `Flags`). Esto indica que quieren saber en sus logs si el driver se desvinculó de manera "limpia" o en un estado anómalo.

---

## 4. Hallazgos Arquitectónicos

| # | Hallazgo | Tipo | Detalle |
|---|----------|------|---------|
| 1 | **Simetría Perfecta** | **Diseño** | `PreUnbind_Cleanup` es el inverso exacto de `WdfBindClassTable`. Deshace solo lo que se hizo, usando `g_CurrentClassEntry` como límite. |
| 2 | **Validación de Estructura** | **Forense** | `entry[8]` (offset 0x40) y `entry += 10` (0x50 bytes) confirman matemáticamente la estructura `WDF_CLASS_BIND_ENTRY`. |
| 3 | **Callbacks de Unbind Personalizados** | **Framework WDF** | WDF permite que el driver proporcione su propia lógica de limpieza por clase (`CustomUnbindFn`), a la cual se le pasa la función de unbind estándar como callback. |
| 4 | **Telemetría en el Teardown** | **Anomalía/Propietario** | El driver hace logging activo durante la destrucción de recursos, algo poco común en drivers genéricos, sugiriendo un fuerte enfoque en diagnóstico de fallos de carga. |

---

## 5. Funciones Vinculadas (Regla de Oro)

### Llamada por (Caller directo)
| Función | Dirección | Relación | Documentada en |
|---------|-----------|----------|----------------|
| [[DriverEntry]] | `0x14007BD80` | Llamada en la ruta de error (Cleanup) | [[DriverEntry]] |

### Llama a (Callees directos)
| Función                                      | Dirección        | Relación                                                 | Documentada en        |
| -------------------------------------------- | ---------------- | -------------------------------------------------------- | --------------------- |
| [[PreUnbind_Cleanup]]                        | `sub_14007C040`  | Itera y limpia la tabla de clases WDF                    | [[PreUnbind_Cleanup]] |
| [[WdfVersionUnbind]]                         | (Ver nota)       | Wrapper con telemetría que llama a la API real           | (Interna del driver)  |
| [[WdfVersionUnbindClass]]                    | IAT → WDFLDR.SYS | API externa para desvincular una clase específica        | (externa, framework)  |
| [[WdfObjectUnbind_Internal]] -> (WDFLDR.SYS) | `sub_1400041E0`  | Probablemente la llamada real a `__imp_WdfVersionUnbind` | [PENDIENTE]           |
| `sub_14000547C`                              | `sub_14000547C`  | Función de logging/telemetría del wrapper                | [PENDIENTE]           |

---

## 6. Preguntas

### ¿Por qué Realtek añade telemetría al proceso de Unbind?
**[HIPÓTESIS]** Los fallos durante la carga o descarga del driver (BSODs en `DriverEntry`) son difíciles de diagnosticar. Al registrar el estado de `DeviceObject` (nuestros conocidos `TipoBus` y `Flags`) justo antes de destruir la vinculación, los ingenieros de Realtek pueden saber si el fallo ocurrió en un estado de hardware o configuración específico.

### ¿Qué hace `sub_1400041E0`?
**[PENDIENTE]** Es casi seguro que esta es la función que contiene la llamada real a la IAT `__imp_WdfVersionUnbind`, o una función de limpieza interna del driver que envuelve a la API de Microsoft.