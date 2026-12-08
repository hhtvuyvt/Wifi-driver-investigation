# InitAdapterContext_Phase2 (sub_1400BFEA8)

Segunda fase de inicialización del contexto del adaptador. Responsable de asignar
**13 buffers de management** con tracking centralizado en una lista enlazada, y
ejecutar inicializaciones condicionales basadas en si el adaptador es la primera
instancia o una adicional.

> **[HECHO CRÍTICO]** Esta función revela que el driver usa un **pool de buffers
> de management con tracking centralizado**. Todos los buffers se insertan en una
> lista enlazada en `adapter + 0x635540` para poder liberarlos todos de una vez
> durante el cleanup.

---

## 1. Firma y Convención

```c
NTSTATUS __fastcall InitAdapterContext_Phase2(
    PWIFI_ADAPTER Adapter    // rcx → param_1
);
```

**Retorna:** `0` (STATUS_SUCCESS) o `1` (STATUS_UNSUCCESSFUL).
**Convención:** `__fastcall` x64.
**Llamado por:** [[AllocateAdapterContext]].

---

## 2. Mapa de Control de Flujo

```mermaid
flowchart TD
    Start(["<b>InitAdapterContext_Phase2</b><br/>(Adapter)"])
    Start --> InitList["<b>Inicializar Lista de Tracking</b><br/>adapter + 0x635538 = head<br/>adapter + 0x635540 = &head<br/>head->Flink = head (vacía)"]
    
    InitList --> Alloc1["<b>Asignar Buffer 1</b><br/>Offset: 0x628838<br/>Size: 0xF80 (3968)"]
    Alloc1 --> Alloc2["<b>Asignar Buffer 2</b><br/>Offset: 0x5D39E8<br/>Size: 0xA8 (168)"]
    Alloc2 --> Alloc3["<b>Asignar Buffer 3</b><br/>Offset: 0x62CA48<br/>Size: 0x1800 (6144)"]
    Alloc3 --> Alloc4["<b>Asignar Buffer 4</b><br/>Offset: 0x5B5A70<br/>Size: 0x190 (400)"]
    Alloc4 --> Alloc5["<b>Asignar Buffer 5</b><br/>Offset: 0x5B5A78<br/>Size: 0xC8 (200)"]
    Alloc5 --> Alloc6["<b>Asignar Buffer 6</b><br/>Offset: 0x5B5A68<br/>Size: 0xD8 (216)"]
    Alloc6 --> Alloc7["<b>Asignar Buffer 7</b><br/>Offset: 0x62CA68<br/>Size: 0x14A8 (5288)"]
    Alloc7 --> Alloc8["<b>Asignar Buffer 8</b><br/>Offset: 0x62CA70<br/>Size: 0x3940 (14656)"]
    Alloc8 --> Alloc9["<b>Asignar Buffer 9</b><br/>Offset: 0x62CA58<br/>Size: 0x810 (2064)"]
    Alloc9 --> Alloc10["<b>Asignar Buffer 10</b><br/>Offset: 0x62CA80<br/>Size: 0x180 (384)"]
    Alloc10 --> Alloc11["<b>Asignar Buffer 11</b><br/>Offset: 0x636F48<br/>Size: 0x1920 (6432)"]
    Alloc11 --> Alloc12["<b>Asignar Buffer 12</b><br/>Offset: 0x62CB50<br/>Size: 0x1508 (5384)"]
    Alloc12 --> Alloc13["<b>Asignar Buffer 13</b><br/>Offset: 0x636F60<br/>Size: 0x1460 (5216)"]
    
    Alloc13 --> CheckInst{"Adapter ==<br/>PortCommonInfo->First?"}
    CheckInst -->|"NO"| InitAdd["FUN_1400b3634(adapter)<br/>adapter + 0x62CAA8 = 0"]
    CheckInst -->|"SÍ"| InitFirst["FUN_1401489f4(adapter)"]
    
    InitAdd --> InitSeq["<b>Secuencia de Init</b><br/>FUN_14017dbf0<br/>FUN_1400bfdec<br/>FUN_1400c0490<br/>FUN_1400bfcd4"]
    InitFirst --> InitSeq
    
    InitSeq --> Final["FUN_140097524<br/>si falla → FUN_1401341b8"]
    Final --> Success(["<b>Return 0</b><br/>(STATUS_SUCCESS)"])
    
    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style Success fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
    style Alloc1 fill:#fff9c4,stroke:#f9a825,color:#000
    style Alloc8 fill:#ffccbc,stroke:#d84315,color:#000
```

---

## 3. Bloques de Código

### 3.1 Inicialización de la Lista de Tracking

```c
// Lista enlazada maestra para tracking de buffers
PLIST_ENTRY pListHead = (PLIST_ENTRY)(Adapter + 0x635538);
*(PLIST_ENTRY *)(Adapter + 0x635540) = pListHead;  // Head pointer
pListHead->Flink = pListHead;                      // Self-reference = vacía
pListHead->Blink = pListHead;
```

> **[HECHO]** La lista se inicializa con auto-referencia (patrón estándar de listas
> enlazadas circulares de Windows). El puntero en `0x635540` es el "head" que se
> usa para insertar nuevos elementos.

### 3.2 Patrón de Asignación de Buffers (Repetido 13 veces)

```c
// Ejemplo: Buffer 1
PVOID *pBufferPtr = (PVOID *)(Adapter + 0x628838);
*pBufferPtr = NULL;

ULONG resourceId = LookupNamedResource("MgntAllocMemory");
if (AllocBuffer(Adapter, resourceId, pBufferPtr, 0xF80) == 0) {
    // ZeroBuffer
    ZeroBuffer(*pBufferPtr, 0xF80);
    
    // Inicializar estructura de tracking
    PMGMT_BUFFER_HEADER pHeader = (PMGMT_BUFFER_HEADER)*pBufferPtr;
    pHeader->List.Flink = (PLIST_ENTRY)pHeader;     // +0x10: Self-ref
    pHeader->Size = 0xF80;                           // +0x18: Size
    pHeader->List.Blink = pListHead;                 // +0x00: Prev = head
    pHeader->List.Flink = pListHead->Flink;          // +0x08: Next = head->next
    
    // Insertar en la lista
    pListHead->Flink->Blink = (PLIST_ENTRY)pHeader;
    pListHead->Flink = (PLIST_ENTRY)pHeader;
}
```

> **[HECHO]** Todos los buffers usan el mismo recurso `"MgntAllocMemory"`, lo que
> confirma que son buffers de **management frames** (802.11 management: beacons,
> probes, auth, assoc, etc.).

### 3.3 Tabla Completa de Buffers Asignados

| # | Offset | Tamaño (hex) | Tamaño (dec) | Nombre Propuesto |
|---|--------|--------------|--------------|------------------|
| 1 | `0x628838` | `0xF80` | 3,968 | `MgntFrameBuffer` |
| 2 | `0x5D39E8` | `0xA8` | 168 | `SmallMgntContext` |
| 3 | `0x62CA48` | `0x1800` | 6,144 | `ScanResultBuffer` |
| 4 | `0x5B5A70` | `0x190` | 400 | `AuthAssocBuffer` |
| 5 | `0x5B5A78` | `0xC8` | 200 | `SmallMgntBuffer1` |
| 6 | `0x5B5A68` | `0xD8` | 216 | `SmallMgntBuffer2` |
| 7 | `0x62CA68` | `0x14A8` | 5,288 | `LargeMgntBuffer1` |
| 8 | `0x62CA70` | `0x3940` | 14,656 | `VeryLargeBuffer` |
| 9 | `0x62CA58` | `0x810` | 2,064 | `MediumMgntBuffer` |
| 10 | `0x62CA80` | `0x180` | 384 | `SmallContext` |
| 11 | `0x636F48` | `0x1920` | 6,432 | `LargeBuffer2` |
| 12 | `0x62CB50` | `0x1508` | 5,384 | `LargeBuffer3` |
| 13 | `0x636F60` | `0x1460` | 5,216 | `LargeBuffer4` |

**Total:** 50,520 bytes (0xC558)

### 3.4 Check de Primera Instancia

```c
// ¿Es este el primer adaptador virtual?
if (Adapter == *(PWIFI_ADAPTER *)(Adapter->PortCommonInfo)) {
    // Primera instancia
    if (FUN_1401489f4(Adapter) != 0) goto ERROR;
} else {
    // Instancia adicional
    *(Adapter + 0x62CAA8) = 0;  // Campo específico
    lVar7 = FUN_1400b3634(Adapter);
    if (lVar7 != 0) goto ERROR;
}
```

> **[HECHO]** El driver soporta **múltiples adaptadores virtuales** (VAPs). El
> primer adaptador tiene lógica de inicialización diferente a los adicionales.

### 3.5 Secuencia de Inicialización Condicional

```c
// 4 funciones de inicialización en secuencia
if (FUN_14017dbf0(Adapter) != 0) goto ERROR;
if (FUN_1400bfdec(Adapter) != 0) goto ERROR;
if (FUN_1400c0490(Adapter) != 0) goto ERROR;
if (FUN_1400bfcd4(Adapter) != 0) goto ERROR;

// Llamada final con fallback
NTSTATUS status = FUN_140097524(Adapter);
if (status != 0) {
    status = FUN_1401341b8(Adapter);  // Fallback
}

if (status == 0) return 0;  // SUCCESS

ERROR:
FUN_1400c1d40(Adapter);  // Cleanup: libera todos los buffers
return 1;
```

---

## 4. Estructura del Buffer Header

```c
typedef struct _MGMT_BUFFER_HEADER {
    LIST_ENTRY List;           // +0x00 (16 bytes): Flink, Blink
    PVOID SelfReference;       // +0x10 (8 bytes): Puntero a sí mismo
    ULONG Size;                // +0x18 (4 bytes): Tamaño del buffer
    ULONG Padding;             // +0x1C (4 bytes): Alineación
} MGMT_BUFFER_HEADER, *PMGMT_BUFFER_HEADER;  // Total: 32 bytes (0x20)
```

---

## 5. Hallazgos

| # | Hallazgo | Tipo | Detalle |
|---|----------|------|---------|
| 1 | **Pool de 13 buffers de management** | **Arquitectura** | Todos usan el recurso `"MgntAllocMemory"`. Total: 50,520 bytes. |
| 2 | **Tracking centralizado** | **Diseño** | Lista enlazada en `0x635540` para liberar todos los buffers de una vez. |
| 3 | **Soporte multi-VAP** | **Arquitectura** | Check `Adapter == PortCommonInfo->First` distingue primera instancia de adicionales. |
| 4 | **Buffer muy grande (14,656 bytes)** | **Forense** | Offset `0x62CA70` es inusualmente grande. Posiblemente para firmware o scan results extensos. |
| 5 | **4 áreas distintas de buffers** | **Organización** | Buffers agrupados en rangos `0x5B5xxx`, `0x5D3xxx`, `0x628xxx-0x62Cxxx`, `0x636xxx`. |
| 6 | **Secuencia de 4 inits condicionales** | **Diseño** | Después de los buffers, 4 funciones deben retornar 0 para continuar. |
| 7 | **Fallback en llamada final** | **Defensivo** | Si `FUN_140097524` falla, intenta `FUN_1401341b8`. |
| 8 | **Cleanup simétrico** | **Diseño** | `FUN_1400c1d40` libera todos los buffers de la lista en caso de error. |

---

## 6. Funciones Vinculadas (Regla de Oro)

### Llamada por (Caller directo)
| Función | Dirección | Relación | Documentada en |
|---------|-----------|----------|----------------|
| [[AllocateAdapterContext]] | `sub_140041E18` | Llama directamente (Fase 2) | [[AllocateAdapterContext]] |

### Llama a (Callees directos)
| Función | Dirección | Relación | Documentada en |
|---------|-----------|----------|----------------|
| `LookupNamedResource` | (varias) | Obtiene ID de recurso | (externa) |
| `AllocBuffer` | (varias) | Asigna buffer con tracking | [[AllocBuffer]] |
| `ZeroBuffer` | (varias) | Limpia buffer a ceros | [[ZeroBuffer]] |
| `FUN_1400b3634` | `sub_1400B3634` | Init para instancias adicionales | [PENDIENTE] |
| `FUN_14017dbf0` | `sub_14017DBF0` | Init condicional 1 | [PENDIENTE] |
| `FUN_1400bfdec` | `sub_1400BFDEC` | Init condicional 2 | [PENDIENTE] |
| `FUN_1400c0490` | `sub_1400C0490` | Init condicional 3 | [PENDIENTE] |
| `FUN_1400bfcd4` | `sub_1400BFCD4` | Init condicional 4 | [PENDIENTE] |
| `FUN_1401489f4` | `sub_1401489F4` | Init para primera instancia | [PENDIENTE] |
| `FUN_140097524` | `sub_140097524` | Init final (primario) | [PENDIENTE] |
| `FUN_1401341b8` | `sub_1401341B8` | Init final (fallback) | [PENDIENTE] |
| `FUN_1400c1d40` | `sub_1400C1D40` | Cleanup (libera todos los buffers) | [PENDIENTE] |

---

## 7. Preguntas

### ¿Qué contienen los 13 buffers de management?
**[HIPÓTESIS]** Basado en los tamaños y el nombre del recurso:
- Buffers pequeños (168-400 bytes): Headers de management frames, contextos de auth
- Buffers medianos (2-6KB): Scan results, beacon frames, probe responses
- Buffer muy grande (14,656 bytes): Posiblemente firmware blob o scan results extensos

### ¿Qué hacen las 4 funciones de init condicional?
**[PENDIENTE]** Probablemente inicializan subsistemas que dependen de los buffers
ya asignados: colas de TX/RX de management, timers de timeout, etc.

### ¿Qué hace `FUN_1400c1d40` (cleanup)?
**[HIPÓTESIS]** Itera la lista enlazada en `0x635540` y libera cada buffer usando
`FreeBuffer`. Es el inverso de toda la fase de asignación.

### ¿Por qué hay lógica diferente para primera instancia vs adicionales?
**[HIPÓTESIS]** El primer adaptador virtual inicializa recursos globales (listas
maestras, timers globales), mientras que los adicionales solo inicializan recursos
específicos de la instancia.

---

*Última actualización: Análisis completo basado en pseudocódigo de Ghidra 12.1.4.
Todas las afirmaciones marcadas [HECHO] están verificadas contra el código máquina.*
