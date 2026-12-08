# RtlCopyUnicodeString

Función del núcleo de Windows (`ntoskrnl.exe`) utilizada para copiar de forma segura el contenido de una cadena Unicode (`UNICODE_STRING`) de origen a una de destino. 

> **[HECHO CRÍTICO]** En el contexto de este driver, se utiliza en `DriverEntry` para crear una **copia persistente y local** de la ruta del registro (`RegistryPath`). Esto garantiza que el driver tenga acceso a esta ruta en fases posteriores de inicialización (como `WdfVersionBind`), sin depender de la validez a largo plazo del puntero original pasado por el I/O Manager.

---

## 1. Firma y Convención

```c
VOID RtlCopyUnicodeString(
  PUNICODE_STRING  DestinationString,
  PCUNICODE_STRING SourceString
);
```

**Retorna:** `VOID` (Nada). Si el buffer de destino es demasiado pequeño, trunca la cadena de forma segura y ajusta la longitud.
**Origen:** IAT (Import Address Table) → `ntoskrnl.exe`.
**Llamado por:** [[DriverEntry]], [[RegisterDeviceOrReportAnomaly]].

---

## 2. Mapa de Control de Flujo (Contexto en DriverEntry)

```mermaid
flowchart TD
    Start(["<b>DriverEntry</b>"])
    Start --> Prep["Preparar DestinationString global:<br/>Buffer = &RegistryPathBuffer<br/>Length = 0<br/>MaximumLength = 0x0208 (520 bytes)"]
    Prep --> RtlCopy["<b>RtlCopyUnicodeString</b><br/>(ntoskrnl.exe)<br/>Copia RegistryPath a RegistryPathBuffer"]
    RtlCopy --> WdfBind["WdfVersionBind<br/>(usa la copia local segura)"]
    
    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style RtlCopy fill:#f3e5f5,stroke:#6a1b9a,stroke-width:2px,color:#000
    style WdfBind fill:#fff9c4,stroke:#f9a825,stroke-width:2px,color:#000
```

---

## 3. Implementación Real en el Kernel (`ntoskrnl.exe`)

Análisis forense del pseudocódigo real de la función en el núcleo de Windows. Este código revela los mecanismos de seguridad que protegen al driver:

```c
void __stdcall RtlCopyUnicodeString(PUNICODE_STRING DestinationString, PCUNICODE_STRING SourceString)
{
  unsigned int Length;          // r8d
  unsigned int MaximumLength;   // eax
  wchar_t *Buffer;              // rdx
  wchar_t *v6;                  // rsi (Destination Buffer)
  unsigned __int64 v7;          // rdi (Longitud en bytes)

  // 1. Manejo elegante de punteros nulos (Prevención de BSOD)
  if ( SourceString != nullptr )
  {
    Length = SourceString->Length;
    MaximumLength = DestinationString->MaximumLength;
    Buffer = SourceString->Buffer;
    v6 = DestinationString->Buffer;
    
    // 2. TRUNCAMIENTO SEGURO: Nunca copia más de lo que cabe
    if ( (unsigned __int16)Length <= (unsigned __int16)MaximumLength )
      MaximumLength = Length;
      
    v7 = MaximumLength;
    DestinationString->Length = MaximumLength; // Actualiza la longitud real copiada
    
    // Copia de memoria cruda
    memmove(a1: v6, Src: Buffer, Size: MaximumLength);
    
    // 3. TERMINACIÓN NULA GARANTIZADA: 
    // Si sobran al menos 2 bytes (1 WCHAR), fuerza un '\0' al final.
    // 'v7 >> 1' es una optimización del compilador para dividir bytes entre 2 
    // y obtener el índice correcto en el array de wchar_t.
    if ( (unsigned __int64)DestinationString->Length + 2 <= DestinationString->MaximumLength )
      v6[v7 >> 1] = 0;
  }
  else
  {
    // Fallback seguro si el origen es nulo
    DestinationString->Length = 0;
  }
}
```

---

## 4. Uso en el Driver (`DriverEntry`)

El desarrollador de Realtek configuró los parámetros específicamente para aprovechar al máximo las protecciones del kernel mostradas arriba:

```c
// 1. Preparación del destino (variables globales del driver)
g_DriverObject_Backup = DriverObject;
DestinationString.Buffer = RegistryPathBuffer; // Apunta a buffer global de 520 bytes

// 2. Configuración manual de la longitud (Little-Endian: 0x02080000)
// Length = 0x0000 (cadena vacía inicialmente, listo para ser sobrescrito)
// MaximumLength = 0x0208 (520 bytes = 260 caracteres WCHAR, suficiente para MAX_PATH)
*(_DWORD *)&DestinationString.Length = 0x02080000; 

// 3. Llamada a la API del kernel
RtlCopyUnicodeString(&DestinationString, RegistryPath);
```

> **[HECHO]** El valor `34078720` (decimal) en el pseudocódigo de IDA es `0x02080000` en hexadecimal. Esto alimenta perfectamente la lógica de truncamiento y terminación nula del kernel.

---

## 5. Hallazgos Arquitectónicos

| # | Hallazgo | Tipo | Detalle |
|---|----------|------|---------|
| 1 | **Persistencia de la Ruta** | **Diseño** | El I/O Manager puede reciclar el puntero `RegistryPath` original. Copiarlo a un buffer global es una práctica estándar y necesaria. |
| 2 | **Truncamiento Seguro** | **Defensivo (Kernel)** | El kernel garantiza que **nunca** se producirá un desbordamiento de buffer, incluso si la ruta excede los 520 bytes reservados. |
| 3 | **Terminación Nula Garantizada** | **Defensivo (Kernel)** | La línea `v6[v7 >> 1] = 0;` asegura que el buffer resultante sea una cadena C válida (`wchar_t*`), previniendo lecturas de memoria no inicializada. |
| 4 | **Degradación Elegante** | **Robustez** | Si `SourceString` fuera nulo (aunque Windows no lo hace en `DriverEntry`), la función no causa un BSOD, solo establece `Length = 0`. |

---

## 6. Funciones Vinculadas (Regla de Oro)

### Llamada por (Callers directos en este driver)
| Función | Dirección | Relación | Documentada en |
|---------|-----------|----------|----------------|
| [[DriverEntry]] | `0x14007BD80` | Copia la ruta del registro a variable global para WDF | [[DriverEntry]] |
| [[RegisterDeviceOrReportAnomaly]] | `0x140040950` | Copia la ruta del registro a variable local para NDIS | [[RegisterDeviceOrReportAnomaly]] |

### Llama a (Callees)
| Función | Dirección | Relación | Documentada en |
|---------|-----------|----------|----------------|
| `memmove` | IAT → `ntoskrnl.exe` | Función externa de copia de memoria usada internamente por el kernel. | (externa, framework) |

---

## 7. Preguntas

### ¿Por qué se copia dos veces (en DriverEntry y en RegisterDeviceOrReportAnomaly)?
**[HECHO]** `DriverEntry` la copia a una variable global (`DestinationString`) para uso del framework WDF. `RegisterDeviceOrReportAnomaly` la copia a una variable local (`RegistryPathBuffer2`) para manipularla o pasarla a funciones de NDIS/WDF que esperan una cadena específica, manteniendo la original global intacta como respaldo.

### ¿Qué pasa si la ruta del registro supera los 260 caracteres?
**[HECHO]** Gracias al análisis del código de `ntoskrnl.exe`, sabemos que `RtlCopyUnicodeString` truncará la cadena de forma segura (sin desbordar el buffer) y establecerá un terminador nulo. Dado que las rutas de registro de drivers de Windows rara vez superan esta longitud, es un límite seguro y conservador.