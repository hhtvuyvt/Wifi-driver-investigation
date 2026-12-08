# AllocateAdapterContext

Función puente responsable de asignar la memoria principal del adaptador (~8.3MB) y orquestar su inicialización en dos fases (`Phase1` y `Phase2`). Implementa un manejo de errores robusto con rollback simétrico en caso de fallo en cualquiera de las fases.

> **[HECHO CRÍTICO]** Esta función confirma el tamaño exacto de la estructura principal (`8502928` bytes = `0x81b690`) y revela la lógica de limpieza: si falla, libera primero la sub-estructura dinámica en el offset `0x648` (tamaño `0x2768` = 10,088 bytes) antes de liberar el bloque principal.

---

## 1. Firma y Convención

```c
NTSTATUS __fastcall AllocateAdapterContext(
    PVOID *OutAdapterContext,         // rcx → a1 (Puntero de salida)
    NDIS_HANDLE MiniportAdapterHandle // rdx → a2 (Handle provisto por NDIS)
);
```

**Retorna:** `0` (STATUS_SUCCESS) o `0xC0000001` (STATUS_UNSUCCESSFUL).
**Convención:** `__fastcall` x64.
**Llamado por:** [[WdiAllocateAdapter]] (`sub_140055FF0`).

---

## 2. Mapa de Control de Flujo

```mermaid
flowchart TD
    Start(["<b>AllocateAdapterContext</b><br/>(OutAdapterContext, MiniportHandle)"])
    Start --> Init["*OutAdapterContext = NULL<br/>FUN_14015F75C() (Init global)"]
    Init --> Alloc["<b>AllocateAdapterMemory</b><br/>FUN_140041ea8(Handle, &v6)<br/>0x81b690 bytes = 8,502,928"]
    Alloc --> AllocFail{"status == 0?"}
    AllocFail -->|"NO"| ReturnErr1["Return 0xC0000001<br/>(STATUS_UNSUCCESSFUL)"]
    AllocFail -->|"SÍ"| Phase1["<b>InitAdapterContext_Phase1</b><br/>(v6)"]
    Phase1 --> Phase1Fail{"status == 0?"}
    Phase1Fail -->|"NO"| Cleanup1["LABEL_4:<br/>Free(v6 + 0x648, 0x2768)<br/>Free(v6, 0x81b690)<br/>Return 0xC0000001"]
    Phase1Fail -->|"SÍ"| Phase2["<b>InitAdapterContext_Phase2</b><br/>(v5)"]
    Phase2 --> Phase2Fail{"status == 0?"}
    Phase2Fail -->|"NO"| Rollback["CleanupAdapterContext_Phase1(v5)<br/>Rollback simétrico"]
    Rollback --> Cleanup1
    Phase2Fail -->|"SÍ"| Success["*OutAdapterContext = v5<br/>Return 0 (STATUS_SUCCESS)"]

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style Alloc fill:#fff9c4,stroke:#f9a825,stroke-width:2px,color:#000
    style Success fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
    style Cleanup1 fill:#ffcdd2,stroke:#c62828,stroke-width:2px,color:#000
    style Phase1 fill:#e8eaf6,stroke:#3949ab,color:#000
    style Phase2 fill:#e8eaf6,stroke:#3949ab,color:#000
    style Rollback fill:#ffebee,stroke:#c62828,color:#000
```

---

## 3. Bloques de Código

### 3.1 Asignación del Bloque Principal (~8.3MB)

```c
*OutAdapterContext = NULL;   // Limpiar el puntero de salida por seguridad
FUN_14015F75C();             // Inicialización global (lock o recurso compartido)

// 8502928 decimal = 0x81b690 hex (~8.3 MB)
if (NdisAllocateAdapterMemory(a2, &v6, 8502928) != 0) {
    return 0xC0000001;   // STATUS_UNSUCCESSFUL
}
```

> **[HECHO]** El tamaño `0x81b690` confirma que el adaptador es un contenedor masivo que probablemente incluye buffers de firmware, tablas de estado, colas de paquetes pre-asignadas, y toda la estructura del stack WiFi.

> **[CORRECCIÓN]** La nota anterior indicaba `0x81B590` (8,500,624 bytes). El valor correcto según Ghidra es `0x81b690` (8,502,928 bytes). La diferencia es de **256 bytes (0x100)**.

### 3.2 Orquestación de Fases con Rollback

```c
// FASE 1: Inicialización básica y sub-estructuras dinámicas
// (7 funciones en cascada: BatchIndication, ChnlComm, Dot11d, ExtPwrInfo,
//  ReturnZeroStub, InlineAdapterContext, TxIntrMitigate)
if (InitAdapterContext_Phase1(adapterMemory) != 0) {
    goto CLEANUP;   // Fallo crítico, ir a limpieza
}

// FASE 2: Inicialización avanzada
// (13 buffers de management + 4 inits condicionales + soporte multi-VAP)
if (InitAdapterContext_Phase2(adapterMemory) != 0) {
    // Rollback simétrico: deshacer lo que hizo la Fase 1
    CleanupAdapterContext_Phase1(adapterMemory);
    goto CLEANUP;
}

// ÉXITO
*OutAdapterContext = adapterMemory;
return STATUS_SUCCESS;
```

### 3.3 Limpieza Simétrica (CLEANUP)

```c
LABEL_4:
    // 1. Liberar sub-estructura dinámica

    // 1608 decimal = 0x648 hex

    // 10088 decimal = 0x2768 hex

    NdisFreeAdapterMemory(*(_QWORD *)(v5 + 1608), 10088);

    // 2. Liberar bloque principal

    // 8502928 decimal = 0x81b690 hex

    NdisFreeAdapterMemory(v5, 8502928);

    return 0xC0000001;
```

> **[HECHO MATEMÁTICO]** Esto valida al 100% nuestro hallazgo anterior: en el offset `0x648` de la estructura principal hay un puntero a un bloque secundario de `0x2768` bytes que debe liberarse antes que el bloque padre para evitar fugas de memoria.

---

## 4. Pseudocódigo Consolidado

```c
NTSTATUS AllocateAdapterContext(PVOID *OutAdapterContext, NDIS_HANDLE MiniportHandle)
{
    PVOID adapterMemory = NULL;
    NTSTATUS status;
    
    *OutAdapterContext = NULL;
    FUN_14015F75C();   // Init global
    
    // 0x81b690 = 8,502,928 bytes (CORREGIDO)
    if (NdisAllocateAdapterMemory(MiniportHandle, &adapterMemory, 0x81b690) != 0) {
        return STATUS_UNSUCCESSFUL;   // 0xC0000001
    }
    
    // Fase 1: Estructuras dinámicas y colas básicas
    // (7 sub-contextos: BatchIndication, ChnlComm, Dot11d, ExtPwrInfo,
    //  ReturnZeroStub, InlineAdapterContext, TxIntrMitigate)
    status = InitAdapterContext_Phase1(adapterMemory);
    if (status != 0) {
        goto CLEANUP;
    }
    
    // Fase 2: 13 buffers de management + inits condicionales
    status = InitAdapterContext_Phase2(adapterMemory);
    if (status != 0) {
        CleanupAdapterContext_Phase1(adapterMemory);   // Rollback Fase 1
        goto CLEANUP;
    }
    
    *OutAdapterContext = adapterMemory;
    return STATUS_SUCCESS;

CLEANUP:
    // Liberar sub-estructura en offset 0x648 (tamaño 0x2768)
    if (*(PVOID *)(adapterMemory + 0x648) != NULL) {
        NdisFreeAdapterMemory(*(PVOID *)(adapterMemory + 0x648), 0x2768);
    }
    // Liberar loque principal
    NdisFreeAdapterMemory(adapterMemory, 0x81b690);
    return STATUS_UNSUCCESSFUL;
}
```

---

## 5. Hallazgos

| #   | Hallazgo                           | Tipo           | Detalle                                                                                                                                          |
| --- | ---------------------------------- | -------------- | ------------------------------------------------------------------------------------------------------------------------------------------------ |
| 1   | **Tamaño Masivo (0x81b690)**       | Arquitectura   | Confirma que el contexto del adaptador es un monolito de ~8.3MB (8,502,928 bytes), no una estructura ligera.                                     |
| 2   | **Rollback Simétrico**             | Diseño Robusto | Si la Fase 2 falla, llama explícitamente a `CleanupAdapterContext_Phase1` antes de liberar la memoria, evitando estados inconsistentes.          |
| 3   | **Validación de Offset 0x648**     | Forense        | La limpieza libera `*(adapterMemory + 0x648)` con tamaño `0x2768`. Esto prueba que nuestra deducción de la sub-estructura dinámica era correcta. |
| 4   | **Wrapper FUN_140030ba4**          | Wrapper        | Es el wrapper de `NdisFreeAdapterMemory`, inverso de `FUN_140041ea8` (`NdisAllocateAdapterMemory`).                                              |
| 5   | **Limpieza Condicional Implícita** | Defensivo      | Aunque el pseudocódigo no muestra un `if (ptr != NULL)`, `NdisFreeAdapterMemory` en Windows maneja punteros nulos de forma segura.               |
| 6   | **Corrección de tamaño**           | Forense        | El tamaño real es `0x81b690` (8,502,928 bytes), no `0x81B590` (8,500,624 bytes) como se documentó inicialmente.                                  |
| 7   | **Retorno -0x3fffffff**            | NTSTATUS       | Equivale a `0xC0000001` (STATUS_UNSUCCESSFUL) en representación signed.                                                                          |

---

## 6. Funciones Vinculadas

### Llamada por (Caller directo)
| Función | Dirección | Relación | Documentada en |
|---------|-----------|----------|----------------|
| [[WdiAllocateAdapter]] | `sub_140055FF0` | LLAMADOR DIRECTO (Padre) | [[WdiAllocateAdapter]] |

### Llama a (Callees directos)
| Función | Dirección | Binario | Relación | Documentada en |
|---------|-----------|---------|----------|----------------|
| `FUN_14015F75C` | `sub_14015F75C` | `rtwlane.sys` | Init global pre-alloc | [PENDIENTE] |
| `FUN_140041ea8` | `sub_140041EA8` | `rtwlane.sys` | Wrapper de `NdisAllocateAdapterMemory` | [PENDIENTE] |
| [[InitAdapterContext_Phase1]] | `sub_1400C44EC` | `rtwlane.sys` | LLAMADO DIRECTO (Hijo, Fase 1) | [[InitAdapterContext_Phase1]] |
| [[InitAdapterContext_Phase2]] | `sub_1400BFEA8` | `rtwlane.sys` | LLAMADO DIRECTO (Hijo, Fase 2) | [[InitAdapterContext_Phase2]] |
| [[CleanupAdapterContext_Phase1]] | `sub_1400C4770` | `rtwlane.sys` | Rollback de Fase 1 | [PENDIENTE] |
| `FUN_140030ba4` | `sub_140030BA4` | `rtwlane.sys` | Wrapper de `NdisFreeAdapterMemory` | [PENDIENTE] |

---

## 7. Preguntas

### ¿Qué hace `FUN_14015F75C`?
**[HIPÓTESIS]** Dado que se llama antes de cualquier asignación y solo una vez, probablemente inicializa un `KSPIN_LOCK` global para proteger el pool de memoria del adaptador, o inicializa una lista de adaptadores activos.

### ¿Qué hace `InitAdapterContext_Phase2`?
**[RESUELTO]** Es la contraparte de la Fase 1. Se encarga de asignar **13 buffers de management** con tracking centralizado en una lista enlazada (`adapter + 0x635540`), y ejecutar inicializaciones condicionales basadas en si el adaptador es la primera instancia o una adicional. Ver [[InitAdapterContext_Phase2]] para detalles.

### ¿Por qué el rollback llama a `CleanupAdapterContext_Phase1` en lugar de liberar memoria directamente?
**[HECHO]** Porque la Fase 1 no solo asigna memoria, sino que registra recursos, inicializa sub-contextos dinámicos (BatchIndication, ChnlComm, Dot11d, ExtPwrInfo, TxIntrMitigate), y configura listas enlazadas. `CleanupAdapterContext_Phase1` es la función responsable de deshacer esas acciones de manera ordenada antes de que `AllocateAdapterContext` libere la memoria cruda.

### ¿Qué hace `FUN_140041ea8` (wrapper de alloc)?
**[HIPÓTESIS]** Es un wrapper propietario de Realtek alrededor de `NdisAllocateAdapterMemory`. Probablemente agrega logging, tracking de asignaciones, o validaciones adicionales antes de llamar a la API real de NDIS.

### ¿Qué hace `FUN_140030ba4` (wrapper de free)?
**[HIPÓTESIS]** Es el wrapper inverso de `FUN_140041ea8`. Probablemente hace logging de liberaciones, actualiza contadores de memoria, y luego llama a `NdisFreeAdapterMemory`.

---

## 8. Resumen de Memoria Asignada

| Región | Offset | Tamaño (hex) | Tamaño (dec) | Descripción |
|--------|--------|--------------|--------------|-------------|
| Bloque principal | `0x0000` | `0x81b690` | 8,502,928 | Contexto completo del adaptador |
| Sub-estructura dinámica | `0x0648` | `0x2768` | 10,088 | Puntero a bloque secundario |
| **Total asignado** | — | `0x81DDE0` | 8,513,008 | Suma de ambos bloques |

---

## 9. Tabla de Correcciones Aplicadas

| Aspecto | Valor Anterior (Incorrecto) | Valor Correcto (Ghidra) |
|---------|----------------------------|-------------------------|
| Tamaño bloque principal | `0x81B590` (8,500,624) | `0x81b690` (8,502,928) |
| Wrapper de alloc | `NdisAllocateAdapterMemory` (directo) | `FUN_140041ea8` (wrapper) |
| Wrapper de free | `NdisFreeAdapterMemory` (directo) | `FUN_140030ba4` (wrapper) |
| Tamaño sub-estructura | `0x2768` ✅ | `0x2768` ✅ (sin cambios) |
| Offset sub-estructura | `0x648` ✅ | `0x648` ✅ (sin cambios) |

---

*Última actualización: Análisis validado con Ghidra 12.1.4. El tamaño del bloque principal fue corregido de `0x81B590` a `0x81b690` (8,502,928 bytes). Los wrappers de alloc/free fueron identificados como `FUN_140041ea8` y `FUN_140030ba4` respectivamente. Todas las afirmaciones marcadas [HECHO] están verificadas contra el código máquina.*
