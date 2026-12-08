---
tags:
aliases:
  - WdfBindClassTable, sub_14007BFA0, Gate 1
status: complete
confidence: high
---
# WdfBindClassTable

**Gate 1** de [[DriverEntry]] — vincula la tabla de clases WDF
(KMDF) con el framework. Contiene un sanity check anti-patching y
un loop de bind que **nunca se ejecuta** (código muerto confirmado
a nivel de asm).

> **[HECHO CRÍTICO]** El loop de la función es **código muerto**.
> El iterador `i` empieza en `ClassBindTable_Entries` y la condición
> del loop es `i < ClassBindTable_Entries` — siempre falso.
> Confirmado en asm: `rbx == rsi` → `jnb` siempre salta al final.
>
> La función solo hace **validación anti-patching** y retorna
> `STATUS_SUCCESS`.

---

## 1. Relación con otras funciones

| Función                            | Rol                                 | Relación                            |
| ---------------------------------- | ----------------------------------- | ----------------------------------- |
| [[DriverEntry]]                    | Llama a esta función como Gate 1    | `WdfBindClassTable(&WDF_BIND_INFO)` |
| [[Phase2_PostBindInit]]            | Gate 2 — mismo patrón anti-patching | Siguiente gate                      |
| [[PreUnbind_Cleanup]]              | Inverso exacto (unbind)             | Simétrico con esta función          |
| [[EvtDriverCleanup_Or_Destructor]] | Llama a PreUnbind_Cleanup           | Inverso del flujo completo          |

---

## 2. Firma y Convención

```c
NTSTATUS __fastcall WdfBindClassTable(
    PWDF_BIND_INFO a1);    // rcx → BindInfo
```

**Retorna:**

| Código | Hex | NTSTATUS | Condición |
|--------|-----|----------|-----------|
| `0` | `0x00000000` | `STATUS_SUCCESS` | Siempre (loop no ejecuta) |
| `-1073741701` | `0xC000007B` | `STATUS_INVALID_IMAGE_FORMAT` | Sanity check falla |
| `-1073741820` | `0xC0000004` | `STATUS_INFO_LENGTH_MISMATCH` | *(solo en código muerto)* |

**Dirección original:** `0x14007BFA0`

---

## 3. Mapa de Control de Flujo

```mermaid
flowchart TD
    Start(["<b>WdfBindClassTable</b><br/>(BindInfo)"])
    Start --> Init["result = 0<br/>i = &ClassBindTable_Entries"]

    Init --> Sanity{"<b>Sanity check</b><br/>&ClassBindTable_Header<br/>&gt; &ClassBindTable_Entries?"}

    Sanity -->|"SÍ (corrupto)"| ErrFormat["return<br/><b>STATUS_INVALID_IMAGE_FORMAT</b><br/>(0xC000007B)"]
    Sanity -->|"NO (normal)"| LoopCheck

    LoopCheck{"<b>Loop check (código muerto)</b><br/>i &lt; &ClassBindTable_Entries?"}
    LoopCheck -->|"SIEMPRE falso<br/>(i == end)"| ReturnOK["return <b>STATUS_SUCCESS</b><br/>(0)"]

    LoopCheck -->|"Nunca ocurre"| Validate["<b>[CÓDIGO MUERTO]</b><br/>Size == 0x50?"]
    Validate -->|"NO"| ErrSize["return STATUS_INFO_LENGTH_MISMATCH"]
    Validate -->|"SÍ"| Mark["g_CurrentClassEntry = i"]

    Mark --> CheckFn{"CustomBindFn<br/>[i+0x38]<br/>!= NULL?"}

    CheckFn -->|"SÍ"| CustomBind["<b>[CÓDIGO MUERTO]</b><br/>CustomBindFn(<br/>WdfVersionBindClass,<br/>BindInfo, pWdfGlobals, entry)"]
    CheckFn -->|"NO"| DefaultBind["<b>[CÓDIGO MUERTO]</b><br/>WdfVersionBindClass(<br/>BindInfo, pWdfGlobals, entry)"]

    CustomBind --> CheckResult{"result &lt; 0?"}
    DefaultBind --> CheckResult

    CheckResult -->|"SÍ"| ReturnErr["return result"]
    CheckResult -->|"NO"| Next["i += 0x50"]
    Next --> LoopCheck

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style ReturnOK fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
    style ErrFormat fill:#ffcdd2,stroke:#c62828,stroke-width:2px,color:#000
    style ErrSize fill:#ffcdd2,stroke:#c62828,color:#000
    style Validate fill:#e0e0e0,stroke:#9e9e9e,stroke-dasharray: 5 5,color:#000
    style CustomBind fill:#e0e0e0,stroke:#9e9e9e,stroke-dasharray: 5 5,color:#000
    style DefaultBind fill:#e0e0e0,stroke:#9e9e9e,stroke-dasharray: 5 5,color:#000
```

---

## 4. Bloques de Código

### 4.1 Sanity Check anti-patching

```c
result = 0;
if (&ClassBindTable_Header > &ClassBindTable_Entries)
    return 0xC000007B;   // STATUS_INVALID_IMAGE_FORMAT
```

**Asm:**

```x64asm
lea     rsi, ClassBindTable_Entries       ; rsi = 0x140A7BAD0
lea     rcx, ClassBindTable_Header        ; rcx = 0x140A7BAC0
xor     eax, eax                          ; result = STATUS_SUCCESS
cmp     rcx, rsi                          ; Header vs Entries
jbe     short loc_14007BFCE               ; Header <= Entries → OK
```

> **[HECHO]** En condiciones normales:
> `ClassBindTable_Header = 0x140A7BAC0` < `ClassBindTable_Entries = 0x140A7BAD0`
> → `jbe` salta → loop check.
>
> Si alguien parchea el binario y las direcciones quedan invertidas,
> la función se niega a cargar con `STATUS_INVALID_IMAGE_FORMAT`.

### 4.2 Loop check — código muerto confirmado

```c
for (i = &ClassBindTable_Entries;
     i < &ClassBindTable_Entries;    // ← SIEMPRE falso
     i += 10)
{
    // ... (nunca se ejecuta)
}
return 0;
```

**Asm:**

```x64asm
loc_14007BFCE:
lea     rbx, ClassBindTable_Entries       ; rbx = 0x140A7BAD0

loc_14007BFD5:
cmp     rbx, rsi                          ; rbx vs rsi (AMBOS = 0x140A7BAD0)
jnb     short loc_14007C028               ; rbx >= rsi → SIEMPRE salta al final
```

> **[HECHO CRÍTICO]** `rbx == rsi` desde el inicio. `jnb` (jump if
> not below) **siempre salta** al epílogo. El cuerpo del loop
> **nunca se ejecuta**. Confirmado a nivel de asm — no es bug de IDA.

### 4.3 Cuerpo del loop (código muerto — documentado por completitud)

```c
// Validar tamaño del entry
if (*(_DWORD *)i != 80)                  // 0x50
    return 0xC0000004;                   // STATUS_INFO_LENGTH_MISMATCH

// Marcar entry actual (para PreUnbind_Cleanup)
v4 = i[7];                               // CustomBindFn (+0x38)
g_CurrentClassEntry = i;

// Bind
if (v4 != NULL)
    result = v4(WdfVersionBindClass, BindInfo, pWdfGlobals, i);
else
    result = WdfVersionBindClass(BindInfo, pWdfGlobals, i);

// Cortocircuito en error
if (result < 0)
    return result;

// Siguiente entry
i += 10;                                 // +0x50 bytes
```

**Asm del bind (dos caminos):**

```x64asm
; Default (CustomBindFn == NULL)
loc_14007C007:
mov     rdx, cs:pWdfGlobals               ; arg2 = pWdfGlobals
mov     r8, rbx                            ; arg3 = entry
mov     rcx, rdi                           ; arg1 = BindInfo
call    WdfVersionBindClass                ; bind via framework

; Custom (CustomBindFn != NULL)
mov     r8, cs:pWdfGlobals                ; arg3 = pWdfGlobals
lea     rcx, WdfVersionBindClass          ; arg1 = función original
mov     r9, rbx                            ; arg4 = entry
mov     rdx, rdi                           ; arg2 = BindInfo
call    rax                                ; llamar CustomBindFn

; Check result + increment
loc_14007C019:
test    eax, eax
js      short loc_14007C028               ; error → salir
add     rbx, 50h                           ; siguiente entry (+0x50)
jmp     short loc_14007BFD5               ; volver al inicio del loop
```

---

## 5. Pseudocódigo Consolidado

```c
NTSTATUS WdfBindClassTable(PWDF_BIND_INFO BindInfo)
{
    // ── Sanity check anti-patching ────────────────────────
    if ((ULONG_PTR)&ClassBindTable_Header >
        (ULONG_PTR)&ClassBindTable_Entries)
    {
        return STATUS_INVALID_IMAGE_FORMAT;   // 0xC000007B
    }

    // ── [CÓDIGO MUERTO] Loop de bind ─────────────────────
    // [HECHO] El loop nunca se ejecuta: i == end desde el inicio.
    // Confirmado en asm (rbx == rsi, jnb siempre salta).
    //
    // for (PWDF_CLASS_BIND_ENTRY entry = &ClassBindTable_Entries;
    //      entry < &ClassBindTable_Entries;   // ← siempre falso
    //      entry = (PUCHAR)entry + 0x50)
    // {
    //     if (entry->Size != 0x50)
    //         return STATUS_INFO_LENGTH_MISMATCH;
    //
    //     g_CurrentClassEntry = entry;
    //
    //     NTSTATUS result;
    //     if (entry->CustomBindFn != NULL)
    //         result = entry->CustomBindFn(
    //             WdfVersionBindClass, BindInfo,
    //             pWdfGlobals, entry);
    //     else
    //         result = WdfVersionBindClass(
    //             BindInfo, pWdfGlobals, entry);
    //
    //     if (result < 0)
    //         return result;
    // }

    return STATUS_SUCCESS;
}
```

---

## 6. Patrón de Bind/Unbind Simétrico

| Aspecto | `WdfBindClassTable` (bind) | `PreUnbind_Cleanup` (unbind) |
|---------|---------------------------|------------------------------|
| Dirección | `0x14007BFA0` | `0x14007C040` |
| Itera | Tabla de entries (0x50 bytes) | Misma tabla |
| Campo de fn | `CustomBindFn` (+0x38) | `CustomUnbindFn` (+0x40) |
| Default | `WdfVersionBindClass()` | `WdfVersionUnbindClass()` |
| Custom | `CustomBindFn(original, ...)` | `CustomUnbindFn(original, ...)` |
| Guard | `Size == 0x50` | Solo itera hasta `g_CurrentClassEntry` |
| Error | `STATUS_INFO_LENGTH_MISMATCH` | No valida size |
| Código muerto | **Sí** | **Sí** (mismo patrón) |

**Patrón de la función custom:**

```c
// Ambos reciben la función original como primer argumento
CustomBindFn(  WdfVersionBindClass,   BindInfo, pWdfGlobals, entry);
CustomUnbindFn(WdfVersionUnbindClass, BindInfo, pWdfGlobals, entry);
```

---

## 7. Estructura del Entry

```c
// WDF_CLASS_BIND_ENTRY (0x50 = 80 bytes)
typedef struct _WDF_CLASS_BIND_ENTRY {
    ULONG   Size;               // +0x00 = 0x50 (validado)
    UCHAR   Reserved1[0x34];    // +0x04 .. +0x37
    PVOID   CustomBindFn;       // +0x38 (i[7] en asm)
    PVOID   CustomUnbindFn;     // +0x40 (entry[8] en asm)
    UCHAR   Reserved2[0x08];    // +0x48 .. +0x4F
} WDF_CLASS_BIND_ENTRY;
```

---

## 8. Globales Tocados

| Global | Operación | Momento |
|--------|-----------|---------|
| `ClassBindTable_Header` | Read (sanity check) | Inicio |
| `ClassBindTable_Entries` | Read (loop start/end) | Loop check |
| `g_CurrentClassEntry` | Write (entry actual) | Solo en código muerto |
| `pWdfGlobals` | Read (arg del bind) | Solo en código muerto |

---

## 9. Hallazgos

| # | Hallazgo | Tipo | Detalle |
|---|----------|------|---------|
| 1 | **Loop nunca se ejecuta** | **Anti-reversing** | `i == end` desde inicio, confirmado en asm |
| 2 | Sanity check `start > end` | **Anti-patching** | `STATUS_INVALID_IMAGE_FORMAT` si memoria corrupta |
| 3 | Magic `0x50` por entry | **Anti-corruption** | Validación de tamaño (en código muerto) |
| 4 | Bind/unbind simétrico | **Diseño** | Mismo patrón que `PreUnbind_Cleanup` |
| 5 | CustomFn recibe original como arg1 | **Diseño** | Wrapper puede decidir cuándo llamar al original |
| 6 | `xor eax, eax` inicial | **Compiler** | Resultado default = STATUS_SUCCESS |
| 7 | Cortocircuito `js` en error | **Compiler** | Pattern `if ((v5 = f()) < 0)` |
| 8 | Anti-patching idéntico en 3 funcs | **Defensivo** | `WdfBindClassTable`, `PreUnbind_Cleanup`, `Phase2_PostBindInit` |

---

## 10. Los tres guards anti-patching del driver

| Función                 | Check         | Error            | Ubicación en DriverEntry |
| ----------------------- | ------------- | ---------------- | ------------------------ |
| **`WdfBindClassTable`** | `start > end` | `0xC000007B`     | Gate 1                   |
| `Phase2_PostBindInit`   | `start > end` | `0xC000007B`     | Gate 2                   |
| `PreUnbind_Cleanup`     | `start > end` | No retorna error | Cleanup                  |

---

## 11. Preguntas

### ¿Por qué existe código muerto?

**[HIPÓTESIS alta]** Anti-reversing deliberada. El código es válido
y completo — simula un loop de bind de 438 entries. Un analista
podría pensar que el driver vincula clases WDF cuando en realidad
no hace nada. Confunde tanto al humano como al decompiler.

### ¿Se ejecutó alguna vez este loop?

**[HIPÓTESIS]** Posiblemente en una versión anterior del driver
había entries reales en la tabla. En esta compilación la tabla
está vacía (0 entries) y el compilador/linker generó el loop
muerto. O fue eliminado deliberadamente.

### ¿Cómo se relaciona con las 438 funciones WDF?

**[HECHO]** Las 438 funciones están en el `FuncTable` del
`WDF_BIND_INFO`, no en esta tabla. Esta tabla es para **class
binders** (sub-componentes WDF), que en esta compilación está vacía.

---

## 12. Funciones Vinculadas

| Función                            | Dirección          | Relación                       | Documentada en                     |
| ---------------------------------- | ------------------ | ------------------------------ | ---------------------------------- |
| [[DriverEntry]]                    | `0x14007BD80`      | Llama como Gate 1              | [[DriverEntry]]                    |
| [[PreUnbind_Cleanup]]              | `0x14007C040`      | Inverso (unbind)               | [[PreUnbind_Cleanup]]              |
| [[Phase2_PostBindInit]]            | `0x14007BF30`      | Siguiente gate                 | [[Phase2_PostBindInit]]            |
| `WdfVersionBindClass`              | FuncTable indirect | Bind por entry (código muerto) | (externa, framework)               |
| [[EvtDriverCleanup_Or_Destructor]] | `0x14007BD70`      | Usa PreUnbind_Cleanup          | [[EvtDriverCleanup_Or_Destructor]] |

---

## 13. Renombrados en IDA

| Nombre                   | Dirección     | Estado          |
| ------------------------ | ------------- | --------------- |
| `WdfBindClassTable`      | `0x14007BFA0` | ✅ Ya renombrado |
| `ClassBindTable_Header`  | `0x140A7BAC0` | ✅ Ya renombrado |
| `ClassBindTable_Entries` | `0x140A7BAD0` | ✅ Ya renombrado |
| `g_CurrentClassEntry`    | `0x140A7BAD8` | ✅ Ya renombrado |

---

*Última actualización: análisis completo basado en desensamblado binario
(x64, IDA Free decompiler + asm verification). Todas las afirmaciones
marcadas [HECHO] están verificadas contra el código máquina.*