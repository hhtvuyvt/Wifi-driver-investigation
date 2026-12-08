---
tags: [driver, realtek, function, wdf, unbind, cleanup, anti-patching, kernel, windows]
aliases: [PreUnbind_Cleanup, sub_14007C040]
status: complete
confidence: high
---
# PreUnbind_Cleanup

**Inverso exacto** de [[WdfBindClassTable]] — ejecuta el unbind de
cada class entry WDF antes de la desvinculación del framework. Solo
deshace lo que se hizo (usa `g_CurrentClassEntry` como límite). Como
su contraparte, contiene **código muerto** confirmado a nivel de asm.

> **[HECHO]** Es el paso 1 de [[EvtDriverCleanup_Or_Destructor]]:
> ```
> EvtDriverCleanup_Or_Destructor
>   ├── PreUnbind_Cleanup(&WDF_BIND_INFO)     ← ESTA FUNCIÓN
>   └── WdfVersionUnbind(...)                  (tail-call)
> ```

---

## 1. Relación con otras funciones

| Función | Rol | Relación |
|---------|-----|----------|
| [[WdfBindClassTable]] | Bind de class entries | **Inverso exacto** de esta función |
| [[EvtDriverCleanup_Or_Destructor]] | Llama a esta función primero | Paso 1 del cleanup |
| [[PreUnbind_Cleanup]] | Unbind de class entries | **Esta nota** |
| `WdfVersionUnbindClass` | Unbind por entry (via FuncTable) | Llamada en el loop |
| [[Custom_Realtek_DriverUnload]] | Llama a [[EvtDriverCleanup_Or_Destructor]] | Vía indirecta |

---

## 2. Firma y Convención

```c
void *__fastcall PreUnbind_Cleanup(
    PWDF_BIND_INFO BindInfo);    // rcx
```

**Retorna:** resultado del último unbind (o `g_CurrentClassEntry` si
no se ejecuta el loop).

**Dirección original:** `0x14007C040`

---

## 3. Mapa de Control de Flujo

```mermaid
flowchart TD
    Start(["<b>PreUnbind_Cleanup</b><br/>(BindInfo)"])
    Start --> Init["entry = &ClassBindTable_Entries<br/>result = g_CurrentClassEntry"]

    Init --> Guard{"<b>Guard</b><br/>g_CurrentClassEntry != Header<br/>&& Entries <= g_CurrentClassEntry?"}

    Guard -->|"NO (nadie bound)"| ReturnResult["return result"]

    Guard -->|"SÍ"| LoopCheck{"entry &lt;=<br/>g_CurrentClassEntry?"}

    LoopCheck -->|"NO (fin)"| ReturnResult

    LoopCheck -->|"SÍ"| GetFn["customUnbindFn = entry[8]<br/>(offset +0x40)"]

    GetFn --> CheckFn{"customUnbindFn<br/>!= NULL?"}

    CheckFn -->|"SÍ"| CustomUnbind["<b>CustomUnbindFn</b><br/>(WdfVersionUnbindClass,<br/>BindInfo, pWdfGlobals, entry)"]

    CheckFn -->|"NO"| DefaultUnbind["<b>WdfVersionUnbindClass</b><br/>(BindInfo, pWdfGlobals, entry)"]

    CustomUnbind --> Next["entry += 0x50<br/>(stride)"]
    DefaultUnbind --> Next

    Next --> LoopCheck

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style ReturnResult fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
    style CustomUnbind fill:#fff9c4,stroke:#f9a825,color:#000
    style DefaultUnbind fill:#e8eaf6,stroke:#3949ab,color:#000
```

---

## 4. Bloques de Código

### 4.1 Guard de entrada

```c
result = g_CurrentClassEntry;
entry = &ClassBindTable_Entries;

if (g_CurrentClassEntry != &ClassBindTable_Header
    && &ClassBindTable_Entries <= g_CurrentClassEntry)
{
    // solo iterar si al menos 1 entry fue bound
}
```

> **[HECHO]** El guard verifica dos condiciones:
> 1. `g_CurrentClassEntry != Header` → al menos 1 entry se procesó
> 2. `Entries <= g_CurrentClassEntry` → el puntero es coherente
>
> Si ambas se cumplen, itera desde el primer entry hasta el último
> que fue bound exitosamente.

### 4.2 Loop de unbind

```c
do {
    customUnbindFn = entry[8];              // +0x40 = CustomUnbindFn

    if (customUnbindFn != NULL)
        result = customUnbindFn(
            WdfVersionUnbindClass,          // arg1: función original
            BindInfo,                        // arg2
            pWdfGlobals,                     // arg3
            entry);                          // arg4
    else
        result = WdfVersionUnbindClass(
            BindInfo,                        // arg1
            pWdfGlobals,                     // arg2
            entry);                          // arg3

    entry += 10;                             // +0x50 bytes (stride)
} while (entry <= g_CurrentClassEntry);
```

> **[HECHO]** El patrón es idéntico al de [[WdfBindClassTable]] pero
> con la función de unbind. El campo de función es **+0x40**
> (`CustomUnbindFn`), no **+0x38** (`CustomBindFn`).

### 4.3 Evidencia de asm — código muerto

```x64asm
; Mismo patrón que WdfBindClassTable
lea     rbx, ClassBindTable_Entries       ; inicio del loop
cmp     rbx, rsi                          ; ¿inicio <= g_CurrentClassEntry?
jnb     short end                         ; si no → salir

; ... body del loop ...
add     rbx, 50h                          ; siguiente entry
jmp     short loop_start                  ; repetir
```

> **[HECHO]** En esta compilación la tabla está vacía (0 entries).
> `g_CurrentClassEntry` apunta a `ClassBindTable_Header`, que es
> menor que `ClassBindTable_Entries`. El guard falla → no se itera.
>
> Mismo resultado que [[WdfBindClassTable]]: **código muerto**.

---

## 5. Pseudocódigo Consolidado

```c
void *PreUnbind_Cleanup(PWDF_BIND_INFO BindInfo)
{
    void *result = g_CurrentClassEntry;
    PWDF_CLASS_BIND_ENTRY entry =
        (PWDF_CLASS_BIND_ENTRY)&ClassBindTable_Entries;

    // Guard: solo si al menos 1 entry fue bound [HECHO]
    if (g_CurrentClassEntry == &ClassBindTable_Header ||
        (ULONG_PTR)&ClassBindTable_Entries >
            (ULONG_PTR)g_CurrentClassEntry)
    {
        return result;
    }

    // [CÓDIGO MUERTO — tabla vacía en esta compilación]
    do {
        CUSTOM_UNBIND_FN customUnbindFn =
            (CUSTOM_UNBIND_FN)entry->CustomUnbindFn;   // +0x40

        if (customUnbindFn != NULL) {
            // Custom unbind (wrapper recibe la función original) [HECHO]
            result = customUnbindFn(
                (PVOID)WdfVersionUnbindClass,
                BindInfo,
                pWdfGlobals,
                entry);
        }
        else {
            // Default unbind via framework [HECHO]
            result = WdfVersionUnbindClass(
                BindInfo,
                pWdfGlobals,
                entry);
        }

        // Siguiente entry (stride 0x50) [HECHO]
        entry = (PWDF_CLASS_BIND_ENTRY)
            ((PUCHAR)entry + WDF_CLASS_ENTRY_SIZE);

    } while (entry <= (PWDF_CLASS_BIND_ENTRY)g_CurrentClassEntry);

    return result;
}
```

---

## 6. Patrón Bind/Unbind Simétrico (completo)

| Aspecto | [[WdfBindClassTable]] (bind) | [[PreUnbind_Cleanup]] (unbind) |
|---------|-----|------|
| Dirección | `0x14007BFA0` | `0x14007C040` |
| Itera desde | `ClassBindTable_Entries` | `ClassBindTable_Entries` |
| Hasta | `ClassBindTable_Entries` (loop muerto) | `g_CurrentClassEntry` |
| Campo fn | `CustomBindFn` (+0x38 = `entry[7]`) | `CustomUnbindFn` (+0x40 = `entry[8]`) |
| Default | `WdfVersionBindClass(BindInfo, Globals, entry)` | `WdfVersionUnbindClass(BindInfo, Globals, entry)` |
| Custom | `CustomBindFn(original, BindInfo, Globals, entry)` | `CustomUnbindFn(original, BindInfo, Globals, entry)` |
| Validación | `Size == 0x50` | No valida size |
| Error return | `STATUS_INFO_LENGTH_MISMATCH` | No retorna error |
| Guard entrada | `start > end` → `STATUS_INVALID_IMAGE_FORMAT` | `entry == Header \|\| start > end` → return |
| Código muerto | Sí | Sí |

**Firma del callback custom:**

```c
// Ambos reciben la función original como primer argumento
typedef NTSTATUS (*PFN_CUSTOM_UNBIND)(
    PVOID               OriginalFn,     // WdfVersionUnbindClass
    PWDF_BIND_INFO      BindInfo,
    PWDF_DRIVER_GLOBALS WdfGlobals,
    PVOID               ClassEntry);
```

---

## 7. Estructura del Entry

```c
// WDF_CLASS_BIND_ENTRY (0x50 = 80 bytes)
typedef struct _WDF_CLASS_BIND_ENTRY {
    ULONG   Size;               // +0x00 = 0x50
    UCHAR   Reserved1[0x34];    // +0x04 .. +0x37
    PVOID   CustomBindFn;       // +0x38 (entry[7]) ← bind
    PVOID   CustomUnbindFn;     // +0x40 (entry[8]) ← unbind [ESTA FUNCIÓN]
    UCHAR   Reserved2[0x08];    // +0x48 .. +0x4F
} WDF_CLASS_BIND_ENTRY;

C_ASSERT(sizeof(WDF_CLASS_BIND_ENTRY) == 0x50);
C_ASSERT(FIELD_OFFSET(WDF_CLASS_BIND_ENTRY, CustomBindFn)   == 0x38);
C_ASSERT(FIELD_OFFSET(WDF_CLASS_BIND_ENTRY, CustomUnbindFn) == 0x40);
```

---

## 8. Globales Tocados

| Global | Tipo | Operación | Momento |
|--------|------|-----------|---------|
| `g_CurrentClassEntry` | `PVOID` | Read (límite del loop) | Inicio + loop check |
| `ClassBindTable_Header` | `UCHAR[]` | Read (guard) | Inicio |
| `ClassBindTable_Entries` | `UCHAR[]` | Read (inicio del loop) | Inicio |
| `pWdfGlobals` | `PWDF_DRIVER_GLOBALS` | Read (arg del unbind) | Loop body |
| `WdfVersionUnbindClass` | FuncTable | Read (función original) | Loop body |

---

## 9. Eventos ETW

Ninguno — esta función no tiene logging propio. El logging está en
las funciones que llaman a esta (ver [[EvtDriverCleanup_Or_Destructor]]).

---

## 10. Hallazgos

| # | Hallazgo | Tipo | Detalle |
|---|----------|------|---------|
| 1 | Inverso exacto de WdfBindClassTable | **Diseño** | Mismo patrón, funciones opuestas |
| 2 | Código muerto (tabla vacía) | **Anti-reversing** | Loop nunca se ejecuta en esta compilación |
| 3 | `CustomUnbindFn` en +0x40 | **Estructura** | Campo descubierto — no estaba en el struct original |
| 4 | Solo deshace lo que se hizo | **Correcto** | Usa `g_CurrentClassEntry` como límite |
| 5 | Custom fn recibe original como arg1 | **Diseño** | Wrapper puede decidir cuándo llamar al unbind real |
| 6 | No retorna error | **Diseño** | El caller ([[EvtDriverCleanup_Or_Destruct or]]) ignora el resultado |
| 7 | Guard de 2 condiciones | **Defensivo** | `entry != Header` y `start <= end` |

---

## 11. Preguntas

### ¿Qué pasa si `g_CurrentClassEntry` es NULL?

**[HIPÓTESIS]** El check `g_CurrentClassEntry != &ClassBindTable_Header`
lo detectaría (NULL ≠ Header), pero el segundo check `Entries <= NULL`
fallaría. No se iteraría. Comportamiento seguro.

### ¿Hay algún caso donde el loop SÍ se ejecute?

**[HIPÓTESIS]** Si la tabla tuviera entries y `WdfBindClassTable`
los hubiera bound exitosamente, `g_CurrentClassEntry` apuntaría al
último entry. En esa compilación hipotética, el loop de unbind
recorrería los mismos entries que el bind. **En esta compilación,
nunca.**

### ¿Por qué no valida `Size == 0x50` como el bind?

**[HECHO]** El bind valida como protección anti-corruption. El
unbind asume que los entries ya fueron validados por el bind. Si el
bind no los procesó, el guard de entrada previene la iteración.

---

## 12. Funciones Vinculadas

| Función                            | Dirección     | Relación                                | Documentada en                     |
| ---------------------------------- | ------------- | --------------------------------------- | ---------------------------------- |
| [[WdfBindClassTable]]              | `0x14007BFA0` | Inverso (bind)                          | [[WdfBindClassTable]]              |
| [[EvtDriverCleanup_Or_Destructor]] | `0x14007BD70` | Caller (paso 1)                         | [[EvtDriverCleanup_Or_Destructor]] |
| `WdfVersionUnbindClass`            | FuncTable     | Unbind por entry                        | (externa, framework)               |
| [[Custom_Realtek_DriverUnload]]    | `0x14007BF00` | Vía [[EvtDriverCleanup_Or_Destruct or]] | [[Custom_Realtek_DriverUnload]]    |
| [[j_EvtDriverCleanup]]             | `0x14007BEF0` | Vía [[EvtDriverCleanup_Or_Destruct or]] | [[j_EvtDriverCleanup]]             |

---

*Última actualización: análisis completo basado en desensamblado binario
(x64, IDA Free decompiler + asm verification). Todas las afirmaciones
marcadas [HECHO] están verificadas contra el código máquina.*