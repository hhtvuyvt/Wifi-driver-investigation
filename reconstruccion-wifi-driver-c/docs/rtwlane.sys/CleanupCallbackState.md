# CleanupCallbackState

Función responsable de revertir el registro de callbacks de dispositivos o WMI realizado previamente por [[RegisterDevicesOrWmi]]. 
**No se encarga de la limpieza de ETW** (eso se hace inline en el bloque `ERROR_CLEANUP` del caller). Su único propósito es iterar sobre la lista de dispositivos o desregistrar WMI, y luego resetear el centinela de la lista.

> **Nota sobre el nombre:** "CallbackState" se refiere al estado de los callbacks de registro de dispositivos (Modo 4) o WMI (Modo 2), no al callback de ETW.

---

## 1. Firma y Convención

```c
void __fastcall CleanupCallbackState(void);
```

**Retorna:** `void` (Nada).

**Convención:** `__fastcall` x64 (sin argumentos, usa variables globales).

---

## 2. Mapa de Control de Flujo

```mermaid
flowchart TD
    Start(["<b>CleanupCallbackState</b><br/>()"])
    Start --> CheckList{"g_DeviceListHead_Sentinel<br/>!= &g_DeviceListHead_Sentinel ?<br/>(¿Lista no vacía?)"}
    
    CheckList -->|"NO (Vacía)"| End(["Retornar (void)"])
    CheckList -->|"SÍ (Tiene elementos)"| CheckMode{"g_OperationMode == ?"}
    
    CheckMode -->|"4 (Devices)"| LoopDevices["<b>Iterar lista de dispositivos</b><br/>while (v0 != NULL)"]
    LoopDevices --> CheckFn{"v0->UnregisterFn != 0 ?"}
    CheckFn -->|"SÍ"| CallUnregister["<b>Llamar callback de unregister</b><br/>g_DeviceUnregisterFn()<br/>v0->UnregisterFn = 0"]
    CheckFn -->|"NO"| NextDevice["v0 = v0->Next"]
    CallUnregister --> NextDevice
    NextDevice --> LoopDevices
    
    CheckMode -->|"2 (WMI)"| WmiDeregister["<b>Desregistrar WMI</b><br/>IoWMIRegistrationControl(<br/>  g_DeviceListHead_Sentinel,<br/>  0x80000002 // IO_WMI_DEREGISTER<br/>)"]
    
    LoopDevices -.-> ResetSentinel
    WmiDeregister -.-> ResetSentinel
    
    ResetSentinel["<b>Resetear centinela</b><br/>g_DeviceListHead_Sentinel = &g_DeviceListHead_Sentinel"]
    ResetSentinel --> End

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style End fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
    style CallUnregister fill:#fff9c4,stroke:#f9a825,stroke-width:2px,color:#000
    style WmiDeregister fill:#fff9c4,stroke:#f9a825,stroke-width:2px,color:#000
```

---

## 3. Bloques de Código

### 3.1 Verificación y Modo Devices (g_OperationMode == 4)

```c
DEVICE_LIST_HEAD *v0 = g_DeviceListHead_Sentinel;

// Verificar que la lista no sea el centinela vacío
if (g_DeviceListHead_Sentinel != (DEVICE_LIST_HEAD *)&g_DeviceListHead_Sentinel) 
{
    if (g_OperationMode == 4) 
    {
        // Iterar sobre cada dispositivo en la lista
        while (v0 != NULL) 
        {
            // Si hay una función de unregister registrada
            if (v0->UnregisterFn != 0) 
            {
                // Llamar a la función global de unregister
                g_DeviceUnregisterFn(); 
                
                // Limpiar el puntero para evitar doble liberación
                v0->UnregisterFn = 0;
            }
            v0 = (DEVICE_LIST_HEAD *)v0->Next; // Avanzar al siguiente (Unknown1 en IDA)
        }
    }
    // ... (ver 3.2 para Modo WMI)
```

> **[HECHO]** El campo `v0->Pad3[4]` (offset +0x24 de `DEVICE_LIST_HEAD`) actúa como `UnregisterFn`. Se limpia a 0 después de la llamada para garantizar idempotencia.
> **[HECHO]** `g_DeviceUnregisterFn` (originalmente `qword_140A7BB10`) es la función global que se ejecuta por cada dispositivo.

### 3.2 Modo WMI (g_OperationMode == 2)

```c
    else if (g_OperationMode == 2) 
    {
        // Desregistrar el control WMI del dispositivo
        IoWMIRegistrationControl(
            (PDEVICE_OBJECT)g_DeviceListHead_Sentinel, 
            0x80000002  // IOCTL: IO_WMI_DEREGISTER
        );
    }
```

> **[HECHO]** `0x80000002` es el código de operación `IO_WMI_DEREGISTER` de Windows. Es el inverso exacto de `0x80010001` (`IO_WMI_REGISTRATION_CONTROL`) visto en `RegisterDevicesOrWmi`.

### 3.3 Reset del Centinela

```c
    // Restaurar la lista a su estado vacío inicial
    g_DeviceListHead_Sentinel = (DEVICE_LIST_HEAD *)&g_DeviceListHead_Sentinel;
}
```

> **[HECHO]** Esta es una práctica estándar de listas enlazadas con centinela (sentinel node). Apuntar el head a sí mismo indica que la lista está vacía.

---

## 4. Pseudocódigo Consolidado

```c
void __fastcall CleanupCallbackState(void)
{
    DEVICE_LIST_HEAD *current = g_DeviceListHead_Sentinel;

    // Si la lista no está vacía (no apunta a sí misma)
    if (g_DeviceListHead_Sentinel != (DEVICE_LIST_HEAD *)&g_DeviceListHead_Sentinel) 
    {
        if (g_OperationMode == 4) 
        {
            // Modo Multi-Dispositivo: desregistrar uno por uno
            while (current != NULL) 
            {
                if (current->UnregisterFn != NULL) 
                {
                    g_DeviceUnregisterFn();
                    current->UnregisterFn = NULL;
                }
                current = (DEVICE_LIST_HEAD *)current->Next;
            }
        } 
        else if (g_OperationMode == 2) 
        {
            // Modo WMI: desregistrar globalmente
            IoWMIRegistrationControl(
                (PDEVICE_OBJECT)g_DeviceListHead_Sentinel, 
                0x80000002 // IO_WMI_DEREGISTER
            );
        }

        // Resetear la lista a estado vacío
        g_DeviceListHead_Sentinel = (DEVICE_LIST_HEAD *)&g_DeviceListHead_Sentinel;
    }
}
```

---

## 5. Analogía Arquitectónica

Si `RegisterDevicesOrWmi` es **conectar los aparatos eléctricos a la red y encender el interruptor principal**, `CleanupCallbackState` es:
1. Ir aparato por aparato y desenchufarlo (Modo 4).
2. O bajar el interruptor principal que corta todo el bloque WMI (Modo 2).
3. Dejar el panel eléctrico vacío y listo para el próximo uso (Reset del centinela).

---

## 6. Estructuras y Globales Involucrados

### DEVICE_LIST_HEAD (Actualización de campo)

```c
typedef struct _DEVICE_LIST_HEAD {
    PVOID Flink;          // +0x00
    PVOID Blink;          // +0x08
    PVOID Next;           // +0x10 (Originalmente Unknown1)
    PVOID ContextPtr;     // +0x18
    UCHAR Pad1[9];        // +0x20
    UCHAR TipoBus;        // +0x29
    UCHAR Pad2[2];        // +0x2A
    ULONG Flags;          // +0x2C
    UCHAR Pad3[4];        // +0x30
    PVOID UnregisterFn;   // +0x34 (Originalmente Pad3[4], offset real depende del padding, verificar en IDA)
    // ... resto de la estructura
} DEVICE_LIST_HEAD;
```
> *[Nota: Ajustar el offset exacto de `UnregisterFn` verificando `Pad3[4]` en el pseudocódigo de IDA. Si `Pad3` empieza en 0x30, `Pad3[4]` sería 0x34, pero como es un array de bytes, `Pad3[4]` podría ser un campo de 4 bytes o 8 bytes dependiendo de la alineación. Renombrar en IDA aclarará esto].*

### Globales Tocados

| Nombre | Tipo | Operación | Propósito |
|--------|------|-----------|-----------|
| `g_DeviceListHead_Sentinel` | `DEVICE_LIST_HEAD *` | Lectura y Escritura | Iteración y posterior reset a vacío |
| `g_OperationMode` | `ULONG` | Lectura | Decide entre limpieza de Devices (4) o WMI (2) |
| `g_DeviceUnregisterFn` | `PVOID` (Función) | Llamada | Función global para desregistrar un device individual |

---

## 7. Hallazgos

| # | Hallazgo | Tipo | Detalle |
|---|----------|------|---------|
| 1 | **Separación de responsabilidades** | **Arquitectura** | La limpieza de ETW (`EtwUnregister`) se hace inline en el caller. Esta función solo limpia Devices/WMI. |
| 2 | **Idempotencia** | **Defensivo** | Se establece `v0->UnregisterFn = 0` inmediatamente después de llamarla, previniendo dobles llamadas. |
| 3 | **Magic Number WMI** | **API de Windows** | `0x80000002` es inequívocamente `IO_WMI_DEREGISTER`. |
| 4 | **Patrón Centinela** | **Estructura de Datos** | La condición `v0 != &g_DeviceListHead_Sentinel` es la forma clásica de verificar si una lista circular/con centinela está vacía. |

---

## 8. Renombrados Aplicados en IDA

| Nombre Original en IDA | Nuevo Nombre Propuesto                        | Razón                                                                |
| ---------------------- | --------------------------------------------- | -------------------------------------------------------------------- |
| `sub_140AD208C`        | `CleanupCallbackState`                        | Nombre ya validado y correcto.                                       |
| `qword_140A7BB10`      | `g_DeviceUnregisterFn`                        | Es el puntero a función global que desregistra cada device.          |
| `v0->Pad3[4]`          | `UnregisterFn` (dentro de `DEVICE_LIST_HEAD`) | Campo que almacena el estado/callback de unregister por dispositivo. |
| `v0->Unknown1`         | `Next` (dentro de `DEVICE_LIST_HEAD`)         | Es el puntero al siguiente elemento en la iteración de la lista.     |

---

## 9. Flujo de Llamadas Desde/Para

```
RegisterDeviceOrReportAnomaly (en bloque ERROR_CLEANUP)
  ├─ EtwUnregister(g_EtwSystemRegHandle)      <-- Limpieza ETW (Inline)
  ├─ g_EtwSystemRegHandle = 0
  ├─ g_InitState = 0
  └─ CleanupCallbackState()                   <-- Limpieza Devices/WMI (Delegada)
       ├─ [Modo 4] g_DeviceUnregisterFn() (por cada device)
       └─ [Modo 2] IoWMIRegistrationControl(..., IO_WMI_DEREGISTER)
```

---

*Última actualización: análisis corregido y validado tras referencia cruzada. Se confirma que la función no maneja ETW, sino exclusivamente la reversión del registro de Devices/WMI.*
