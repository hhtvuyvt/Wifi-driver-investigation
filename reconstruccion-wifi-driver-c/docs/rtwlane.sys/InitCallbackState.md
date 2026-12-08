# InitCallbackState

Función responsable de registrar el proveedor ETW (Event Tracing for Windows) del driver con el sistema operativo. Configura los metadatos (traits) del proveedor y almacena el handle de registro en el contexto global. **Es el prerrequisito absoluto** para que todo el subsistema de logging (`LogSimple`, `LogRich`, `EtwWriteWrapper`) funcione.

> **Nota sobre el nombre:** Originalmente identificada como parte de la inicialización del estado de callback. Su nombre real en el binario es genérico (`sub_140AD2000`), pero su comportamiento es inequívocamente el de un inicializador de proveedor ETW.

---

## 1. Firma y Convención

```c
ULONG NTAPI InitCallbackState(
    PRTL_ETW_REGISTRATION_STATE Context,     // rcx
    PWSTR ProviderName,                      // rdx (probablemente NULL)
    PWSTR GroupName                          // r8  (probablemente NULL)
);
```

**Retorna:** `0` (STATUS_SUCCESS) si el registro es exitoso, o un código de error `NTSTATUS` si falla.

**Convención:** `NTAPI` (`__fastcall` en x64). Los primeros 3 argumentos pasan en `RCX`, `RDX`, `R8`.

---

## 2. Mapa de Control de Flujo

```mermaid
flowchart TD
    Start(["<b>InitCallbackState</b><br/>(Context, ProviderName, GroupName)"])
    Start --> CalcPtr["<b>Calcular puntero base</b><br/>traits = Context->TraitsDataPtr - sizeof(GUID)"]
    CalcPtr --> ExtractGUID["<b>Extraer GUID</b><br/>providerGuid = traits->ProviderGuid"]
    ExtractGUID --> SaveNames["<b>Guardar nombres en contexto</b><br/>Context->ProviderName = ProviderName<br/>Context->GroupName = GroupName"]
    SaveNames --> EtwReg["<b>EtwRegister</b><br/>Guid, EtwEnableCallback, Context, &Context->RegHandle"]
    
    EtwReg --> CheckStatus{"status == 0<br/>(STATUS_SUCCESS)?"}
    CheckStatus -->|"SÍ"| SetInfo["<b>EtwSetInformation</b><br/>Handle, EventProviderSetTraits (1),<br/>Context->TraitsDataPtr, traits->TraitsSize"]
    CheckStatus -->|"NO"| ReturnErr["Retornar código de error"]
    
    SetInfo --> ReturnOK["Retornar STATUS_SUCCESS (0)"]
    ReturnErr --> End(["Fin"])
    ReturnOK --> End

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style EtwReg fill:#fff9c4,stroke:#f9a825,stroke-width:2px,color:#000
    style SetInfo fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
    style ReturnErr fill:#ffcdd2,stroke:#c62828,stroke-width:2px,color:#000
```

---

## 3. Bloques de Código

### 3.1 Cálculo del puntero y extracción del GUID (El "Smoking Gun")

```c
// Context->TraitsDataPtr apunta al campo TraitsSize (offset 0x10)
// Restamos 16 bytes (sizeof(GUID)) para llegar al inicio real de la estructura
PRTL_ETW_PROVIDER_TRAITS traits = 
    (PRTL_ETW_PROVIDER_TRAITS)((PUCHAR)Context->TraitsDataPtr - sizeof(GUID));

providerGuid = traits->ProviderGuid;
```

> **[HECHO]** El pseudocódigo original mostraba `*(GUID *)(CallbackContext[1] - 16)`. 
> Esto confirma que `CallbackContext[1]` (ahora `TraitsDataPtr`) no apunta al inicio 
> de la estructura, sino al offset `0x10`. Restar 16 bytes nos da la dirección base 
> exacta donde reside el GUID.

### 3.2 Registro del proveedor ETW

```c
status = EtwRegister(
    &providerGuid,
    (PETWENABLECALLBACK)EtwEnableCallback,  // Callback de habilitación
    Context,                                // Contexto pasado al callback
    &Context->RegHandle                     // Output: handle de registro
);
```

> **[HECHO]** Se usa `PETWENABLECALLBACK` (tipo del WDK para modo kernel), **no** 
> `PENABLECALLBACK` (tipo del SDK para modo usuario). Usar el tipo de usuario causa 
> errores de compilación en el WDK y potenciales BSODs por convención de llamada 
> incorrecta en arquitecturas x86.

### 3.3 Configuración de metadatos (Traits)

```c
if (NT_SUCCESS(status)) {
    status = EtwSetInformation(
        Context->RegHandle,
        EventProviderSetTraits,             // EVENT_INFO_CLASS = 1
        Context->TraitsDataPtr,             // ¡OJO: Apunta a TraitsSize, NO al GUID!
        traits->TraitsSize                  // Tamaño leído de la estructura
    );
}
```

> **[HECHO]** Corrección crítica: `EtwSetInformation` recibe `Context->TraitsDataPtr` 
> directamente. El sistema ETW espera que el buffer de traits comience en `TraitsSize`, 
> **sin** incluir el GUID que precede en la memoria.

---

## 4. Pseudocódigo Consolidado

```c
ULONG NTAPI InitCallbackState(
    PRTL_ETW_REGISTRATION_STATE Context,
    PWSTR ProviderName,
    PWSTR GroupName)
{
    GUID providerGuid;
    NTSTATUS status;

    // 1. Reconstruir puntero a la estructura completa de traits
    PRTL_ETW_PROVIDER_TRAITS traits = 
        (PRTL_ETW_PROVIDER_TRAITS)((PUCHAR)Context->TraitsDataPtr - sizeof(GUID));

    // 2. Extraer el GUID para el registro
    providerGuid = traits->ProviderGuid;

    // 3. Persistir los nombres en el contexto para uso futuro
    Context->ProviderName = ProviderName;
    Context->GroupName = GroupName;

    // 4. Registrar el proveedor ETW en el kernel
    status = EtwRegister(
        &providerGuid,
        (PETWENABLECALLBACK)EtwEnableCallback,
        Context,
        &Context->RegHandle
    );

    // 5. Si el registro fue exitoso, configurar los metadatos (traits)
    if (NT_SUCCESS(status)) {
        status = EtwSetInformation(
            Context->RegHandle,
            EventProviderSetTraits,
            Context->TraitsDataPtr,
            traits->TraitsSize
        );
    }

    return (ULONG)status;
}
```

---

## 5. Analogía Arquitectónica

Es como **dar de alta una estación de radio** en el sistema:

| Paso | InitCallbackState | Analogía de Radio |
|------|-------------------|-------------------|
| 1 | Extraer GUID | Elegir la frecuencia de transmisión |
| 2 | Guardar params | Configurar potencia y metadatos de la torre |
| 3 | `EtwRegister` | Dar de alta la estación oficialmente en la FCC (Windows) |
| 4 | `EtwSetInformation` | Configurar el formato de emisión (codec, bitrate) |

**Flujo de Dependencia del Logging:**
```
InitCallbackState (Registra la estación) 
    ↓
g_LogDispatchFn / EtwWriteWrapper (Usan la frecuencia para transmitir)
    ↓
Windows ETW (Recibe, filtra y procesa los eventos)
```
*Sin esta función, todo el subsistema de logging es un transmisor apagado.*

---

## 6. Estructuras Involucradas

### RTL_ETW_PROVIDER_TRAITS

Layout en memoria deducido donde se almacena el GUID y los metadatos:

```c
typedef struct _RTL_ETW_PROVIDER_TRAITS {
    GUID    ProviderGuid;       // Offset 0x00 (16 bytes) - NO se pasa a EtwSetInformation
    USHORT  TraitsSize;         // Offset 0x10 - Aquí apunta Context->TraitsDataPtr
    UCHAR   TraitsData[1];      // Offset 0x12 - Flexible array member para datos reales
} RTL_ETW_PROVIDER_TRAITS, *PRTL_ETW_PROVIDER_TRAITS;
```

### RTL_ETW_REGISTRATION_STATE

Contexto que almacena el estado de registro ETW (reemplaza al antiguo `g_InitState`):

```c
typedef struct _RTL_ETW_REGISTRATION_STATE {
    ULONGLONG               InitState;          // [0] Estado de inicialización (0-4 normal, >4 anomalía)
    PVOID                   TraitsDataPtr;      // [1] Apunta a TraitsSize (offset 0x10 de la struct anterior)
    ULONGLONG               Unknown2;           // [2]
    ULONGLONG               Unknown3;           // [3]
    REGHANDLE               RegHandle;          // [4] Output de EtwRegister
    PWSTR                   ProviderName;       // [5] Nombre del proveedor (probablemente NULL)
    PWSTR                   GroupName;          // [6] Nombre del grupo (probablemente NULL)
} RTL_ETW_REGISTRATION_STATE, *PRTL_ETW_REGISTRATION_STATE;
```

---

## 7. Globales Tocados

| Dirección / Nombre | Tipo | Operación | Momento |
|--------------------|------|-----------|---------|
| `g_EtwRegState` | `RTL_ETW_REGISTRATION_STATE` | Inicializado a 0, luego poblado | Llamado desde `RegisterDeviceOrReportAnomaly` |
| `g_EtwRegState.InitState` | `ULONGLONG` | Leído para checks de anomalía (`> 4`) | Post-inicialización |
| `g_EtwRegState.RegHandle` | `REGHANDLE` | Escrito por `EtwRegister` | Durante el registro |

---

## 8. Hallazgos

| # | Hallazgo | Tipo | Detalle |
|---|----------|------|---------|
| 1 | **El Offset -16 (Smoking Gun)** | **Deducción Estructural** | `CallbackContext[1] - 16` prueba que el puntero apunta a `TraitsSize`, no al inicio. El GUID está 16 bytes antes. |
| 2 | **Tipos Kernel vs Usuario** | **Arquitectura** | Se debe usar `PETWENABLECALLBACK` (WDK), no `PENABLECALLBACK` (SDK). Mezclarlos causa errores de compilación o BSODs en x86. |
| 3 | **g_InitState es una estructura** | **Refactorización** | Lo que antes creíamos que era un simple `ULONG g_InitState` es en realidad el primer campo (`InitState`) de la estructura masiva `RTL_ETW_REGISTRATION_STATE`. |
| 4 | **EtwSetInformation omite el GUID** | **Comportamiento API** | Aunque leemos el GUID para `EtwRegister`, el buffer que se pasa a `EtwSetInformation` comienza exactamente en `TraitsSize`. |

---

## 9. Preguntas

### ¿Qué contiene exactamente `TraitsData`?
**[PENDIENTE]** Sabemos que `TraitsSize` indica el tamaño, pero no hemos volcado los bytes reales que siguen a `TraitsSize` en el binario. Probablemente contenga el nombre legible del proveedor o configuraciones de seguridad ETW. **[ACCIÓN]** Inspeccionar la memoria en IDA en la dirección apuntada por `Context->TraitsDataPtr`.

### ¿Qué hace realmente `EtwEnableCallback` (`sub_140041BF0`)?
**[HIPÓTESIS]** Es el callback que Windows llama cuando un consumidor de ETW (como PerfView) se conecta o desconecta. Probablemente actualiza una bandera global para habilitar/deshabilitar la generación de logs y ahorrar CPU cuando nadie está escuchando. **[ACCIÓN]** Analizar el pseudocódigo de `sub_140041BF0`.

### ¿Cuáles son los valores reales de `ProviderName` y `GroupName`?
**[HIPÓTESIS]** En la llamada desde `RegisterDeviceOrReportAnomaly`, se pasan `NULL, NULL`. Esto es común en drivers que registran proveedores "manifiesto-less" o que confían únicamente en el GUID y los traits embebidos.

---

## 10. Flujo de Llamadas Desde/Para

```
RegisterDeviceOrReportAnomaly (Fase 2 de inicialización)
  └─ InitCallbackState(&g_EtwRegState, NULL, NULL)
       ├─ EtwRegister [ntoskrnl.exe]
       │    └─ (Registra el callback EtwEnableCallback)
       └─ EtwSetInformation [ntoskrnl.exe] (si EtwRegister == 0)
```

---

## 11. Historial de Cambios en la Reconstrucción

- **2026-10-20:** Deducción inicial de estructuras a partir del pseudocódigo de IDA.
- **2026-10-20:** Corrección crítica del tipo de callback a `PETWENABLECALLBACK` para compatibilidad con el WDK.
- **2026-10-20:** Refactorización global: reemplazo de `ULONG g_InitState` por `RTL_ETW_REGISTRATION_STATE g_EtwRegState`.
- **2026-10-20:** Integración exitosa en el build system (`init_callback_state.c` compilando y enlazando sin errores).

---

*Última actualización: análisis completo basado en desensamblado binario (x64, IDA Free decompiler). Todas las afirmaciones marcadas [HECHO] están verificadas contra el código máquina y la compilación exitosa del driver reconstruido.*
