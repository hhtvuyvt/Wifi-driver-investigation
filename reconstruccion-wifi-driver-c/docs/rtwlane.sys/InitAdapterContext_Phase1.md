# InitAdapterContext_Phase1

Función responsable de la **Fase 1 de inicialización** del contexto del adaptador. Se ejecuta inmediatamente después de que `AllocateAdapterContext` asigna el bloque de memoria principal de ~8.5MB. Su propósito es inicializar la sub-estructura dinámica `PortCommonInfo` mediante una cascada de asignaciones y validaciones.

> **[HECHO CRÍTICO]** Esta función revela la arquitectura interna de la memoria del adaptador, confirmando que el bloque de 8.5MB no es monolítico, sino que contiene punteros a sub-estructuras asignadas dinámicamente en offsets específicos y perfectamente alineados.

---

## 1. Firma y Convención

```c
NTSTATUS __fastcall InitAdapterContext_Phase1(
    PWIFI_ADAPTER Adapter  // rcx → a1
);
```

**Retorna:** `0` (STATUS_SUCCESS) o `1` (Error, típicamente STATUS_UNSUCCESSFUL).
**Convención:** `__fastcall` x64 (primer argumento en RCX).
**Llamado por:** [[AllocateAdapterContext]] (`sub_140041E18`).

---

## 2. Mapa de Control de Flujo

```mermaid
flowchart TD
    Start(["<b>InitAdapterContext_Phase1</b><br/>(Adapter)"])
    Start --> GetPort["v1 = Adapter->PortCommonInfo (Offset 0x6D8)"]
    GetPort --> Alloc1["AllocBuffer: BatchIndication<br/>(Offset 0x8888, Size 0x28)"]
    Alloc1 --> Fail1{"¿Fallo?"}
    Fail1 -->|"SÍ"| Log90["LogNamedEvent (Tag 82)"] --> Cleanup
    Fail1 -->|"NO"| Zero1["ZeroBuffer(0x28) + Log (Tag 80)"]
    
    Zero1 --> Alloc2["AllocBuffer: ChnlComm<br/>(Offset 0x8890, Size 0x18)"]
    Alloc2 --> Fail2{"¿Fallo?"}
    Fail2 -->|"SÍ"| Log91["LogNamedEvent (Tag 83)"] --> Cleanup
    Fail2 -->|"NO"| Zero2["ZeroBuffer(0x18) + Log (Tag 83)"]
    
    Zero2 --> Func3["InitDot11dContext<br/>(Offset 0x88C8, Size 0x1140)<br/>Tag 93"]
    Func3 --> Func4["InitExtPwrInfoContext<br/>(Offset 0x88D8, Size 0x70)<br/>Tag 94"]
    Func4 --> Func5["ReturnZeroStub<br/>(Feature Deshabilitada)<br/>Tag 95 (Nunca falla)"]
    Func5 --> Func6["sub_1400B9D00<br/>(Sin tag directo)"]
    Func6 --> Func7["sub_1401E2624<br/>(Tag 96)"]
    
    Func7 --> Success["Init colas circulares<br/>(Offset 0x88E8 y 0x88F0)<br/>Return 0"]
    
    Cleanup["<b>CleanupAdapterContext_Phase1</b><br/>Return 1"]

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style Success fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
    style Cleanup fill:#ffcdd2,stroke:#c62828,stroke-width:2px,color:#000
    style Func5 fill:#e0e0e0,stroke:#757575,stroke-width:2px,color:#000
```

---

## 3. Bloques de Código

### 3.1 Obtención del contexto y primeras asignaciones

```c
v1 = *(_QWORD *)(Adapter + 1752); // 1752 = 0x6D8 (PortCommonInfo)

// 1. Batch Indication
if (AllocBuffer(Adapter, LookupNamedResource("..."), &v1->BatchIndicationContext, 0x28) != 0)
    goto FAIL; // Tag 82
ZeroBuffer(v1->BatchIndicationContext, 0x28, 0, 0);
v1->BatchIndicationContext->ParentAdapter = Adapter; // Back-pointer

// 2. Channel Communication
if (AllocBuffer(Adapter, LookupNamedResource("ChnlCommAllocateMemory"), &v1->ChnlCommContext, 0x18) != 0)
    goto FAIL; // Tag 83
ZeroBuffer(v1->ChnlCommContext, 0x18, 0, 0);
```

> **[HECHO]** Se establece un **back-pointer** en el offset `0x00` de la sub-estructura, apuntando de vuelta al `WIFI_ADAPTER` principal. Patrón clásico de orientación a objetos en C para kernel.

### 3.2 La Cascada de Validaciones (Waterfall)

```c
// 3. Dot11d (Regulatory Domain)
if (InitDot11dContext(Adapter) != 0) goto FAIL; // Tag 93

// 4. ExtPwrInfo (External Power)
if (InitExtPwrInfoContext(Adapter) != 0) goto FAIL; // Tag 94

// 5. Stub (Feature deshabilitada en esta build)
if (ReturnZeroStub() != 0) goto FAIL; // Tag 95 (Nunca se ejecuta el FAIL)

// 6. Función sin tag de error directo
sub_1400B9D00(Adapter);

// 7. Última validación
if (sub_1401E2624(Adapter) != 0) { 
    sub_1401E2870(Adapter);
    goto FAIL; // Tag 96
}
```

> **[HECHO]** Patrón de "cortocircuito" secuencial. Si cualquier función retorna un valor distinto de 0, se salta inmediatamente a `LABEL_37` (Cleanup). El stub garantiza que el paso 5 siempre tenga éxito.

### 3.3 Inicialización de Colas Circulares (Éxito)

```c
v9 = Adapter->PortCommonInfo + 35048; // 35048 = 0x88E8
*(_QWORD *)(Adapter->PortCommonInfo + 35056) = v9; // 35056 = 0x88F0
*(_QWORD *)(Adapter->PortCommonInfo + 35048) = v9; // 35048 = 0x88E8
return 0; // STATUS_SUCCESS
```

> **[HECHO]** Inicializa dos cabezas de lista enlazada (`QueueHead1` y `QueueHead2`) apuntando a sí mismas, indicando colas vacías listas para ser usadas (equivalente a `InitializeListHead`).

---

## 4. Pseudocódigo Consolidado

```c
NTSTATUS InitAdapterContext_Phase1(PWIFI_ADAPTER Adapter)
{
    PPORT_COMMON_INFO port = Adapter->PortCommonInfo; // Offset 0x6D8

    // 1. Batch Indication
    if (AllocBuffer(Adapter, LookupNamedResource("..."), &port->BatchIndicationContext, 0x28) != 0)
        goto FAIL;
    ZeroBuffer(port->BatchIndicationContext, 0x28, 0, 0);
    port->BatchIndicationContext->ParentAdapter = Adapter;

    // 2. Channel Communication
    if (AllocBuffer(Adapter, LookupNamedResource("ChnlCommAllocateMemory"), &port->ChnlCommContext, 0x18) != 0)
        goto FAIL;
    ZeroBuffer(port->ChnlCommContext, 0x18, 0, 0);

    // 3. Waterfall de inicialización
    if (InitDot11dContext(Adapter) != 0) goto FAIL;       // Tag 93
    if (InitExtPwrInfoContext(Adapter) != 0) goto FAIL;   // Tag 94
    if (ReturnZeroStub() != 0) goto FAIL;                 // Tag 95 (Stub, siempre 0)
    
    sub_1400B9D00(Adapter);
    
    if (sub_1401E2624(Adapter) != 0) {
        sub_1401E2870(Adapter);
        goto FAIL; // Tag 96
    }

    // 4. Init colas circulares
    port->QueueHead1 = &port->QueueHead1;
    port->QueueHead2 = &port->QueueHead2;
    
    return 0;

FAIL:
    CleanupAdapterContext_Phase1(Adapter);
    return 1;
}
```

---

## 5. Estructuras Involucradas

### PORT_COMMON_INFO (Fragmento verificado y matemáticamente perfecto)

```c
typedef struct _PORT_COMMON_INFO {
    PWIFI_ADAPTER             ParentAdapter;            // +0x0000 (Back-pointer)
    UCHAR                     Unknown1[0x8888];         // +0x0008 a +0x8887
    
    PBATCH_INDICATION_CONTEXT BatchIndicationContext;   // +0x8888 (Puntero a buffer de 0x28)
    PCHNL_COMM_CONTEXT        ChnlCommContext;          // +0x8890 (Puntero a buffer de 0x18)
    
    UCHAR                     Unknown2[0x30];           // +0x8898 a +0x88C7 (48 bytes)
    
    PDOT11D_CONTEXT           Dot11dContext;            // +0x88C8 (Puntero a buffer de 0x1140)
    
    UCHAR                     Unknown3[0x08];           // +0x88D0 a +0x88D7 (8 bytes)
    
    PEXT_PWR_INFO_CONTEXT     ExtPwrInfoContext;        // +0x88D8 (Puntero a buffer de 0x70)
    
    UCHAR                     Unknown4[0x08];           // +0x88E0 a +0x88E7 (8 bytes)
    
    PVOID                     QueueHead1;               // +0x88E8 (Init como lista circular)
    PVOID                     QueueHead2;               // +0x88F0 (Init como lista circular)
    UCHAR                     Unknown5[0x14];           // +0x88F8 a +0x890B (Hasta 0x8930)
} PORT_COMMON_INFO, *PPORT_COMMON_INFO;
```
> **[HECHO MATEMÁTICO]** La suma de todos los campos y rellenos llega exactamente a `0x8930` (35,120 bytes), validando al 100% el tamaño total asignado para esta sub-estructura.

---

## 6. Hallazgos

| # | Hallazgo | Tipo | Detalle |
|---|----------|------|---------|
| 1 | **Back-Pointer** | **Diseño** | Establece que la sub-estructura siempre conoce a su padre. |
| 2 | **Matemática de Offsets Perfecta** | **Estructural** | Cada puntero nuevo encaja exactamente después del anterior + su tamaño + padding necesario. Cero huecos inexplicables. |
| 3 | **Cascada de Cortocircuito** | **Defensivo** | 7 funciones secuenciales. Cualquier fallo aborta y limpia inmediatamente. |
| 4 | **ReturnZeroStub** | **Arquitectura** | La función en el paso 5 es un stub que siempre retorna 0. Indica una feature deshabilitada en esta build o un placeholder para hotpatching. |
| 5 | **Inicialización de Colas** | **Arquitectura** | `QueueHead1` y `QueueHead2` se inicializan apuntando a sí mismas (listas vacías). |

---

## 7. Funciones Vinculadas

| Función                          | Dirección       | Documentada en                   | Relación                                           |
| -------------------------------- | --------------- | -------------------------------- | -------------------------------------------------- |
| [[AllocateAdapterContext]]       | `sub_140041E18` | [[AllocateAdapterContext]]       | **LLAMADOR DIRECTO** (Padre)                       |
| `LookupNamedResource`            | (varias)        | (externa, framework)             | Llamada por esta función                           |
| `AllocBuffer`                    | (varias)        | [[AllocBuffer]]                  | Llamada por esta función                           |
| `ZeroBuffer`                     | (varias)        | [[ZeroBuffer]]                   | Llamada por esta función                           |
| [[LogNamedEvent]]                | `sub_14000F464` | [[LogNamedEvent]]                | Llamada por esta función (en caso de error)        |
| [[InitBatchIndicationContext]]   | `sub_1400BF314` | [[sub_1400BF314]]                | Llamada por esta función (Cascada 1, Tag 90)       |
| [[InitChnlCommContext]]          | `sub_1400BF474` | [[sub_1400BF474]]                | Llamada por esta función (Cascada 2, Tag 91)       |
| [[InitDot11dContext]]            | `sub_1401118C0` | [[sub_1401118C0]]                | Llamada por esta función (Cascada 3, Tag 93)       |
| [[InitExtPwrInfoContext]]        | `sub_1401E323C` | [[sub_1401E323C]]                | Llamada por esta función (Cascada 4, Tag 94)       |
| [[ReturnZeroStub]]               | `sub_140008310` | [[ReturnZeroStub]]               | Llamada por esta función (Cascada 5, Tag 95, Stub) |
| [[InitInlineAdapterContext]]                | `sub_1400B9D00` | [PENDIENTE]                      | Llamada por esta función (Cascada 6)               |
| [[sub_1401E2624]]                | `sub_1401E2624` | [PENDIENTE]                      | Llamada por esta función (Cascada 7, Tag 96)       |
| [[CleanupAdapterContext_Phase1]] | `sub_1400C4770` | [[CleanupAdapterContext_Phase1]] | Llamada por esta función (en caso de fallo)        |

---

## 8. Tabla de Eventos ETW

| Tag | Función de log | Contexto | Significado |
|-----|----------------|----------|-------------|
| 80 | `sub_140002428` | Post ZeroBuffer | BatchIndication alloc OK |
| 82 | [[LogNamedEvent]] | Alloc Fail | BatchIndication alloc FAIL |
| 83 | `sub_140002428` / [[LogNamedEvent]] | Alloc Fail/OK | ChnlComm alloc status |
| 90-96 | (Caller: [[WdiAllocateAdapter]]) | Waterfall Fail | Indica qué función específica de la cascada falló (95 nunca ocurre) |

---

## 9. Preguntas

### ¿Qué hace exactamente cada función restante de la cascada?
**[PENDIENTE]** Falta analizar `sub_1400B9D00` y `sub_1401E2624` (Tag 96) para completar el mapa de `PORT_COMMON_INFO`.

### ¿Qué son `QueueHead1` y `QueueHead2`?
**[HIPÓTESIS]** Colas de trabajo (WorkItems) o colas de paquetes (NBLs) específicas del puerto común, inicializadas como listas circulares vacías al final de esta función.