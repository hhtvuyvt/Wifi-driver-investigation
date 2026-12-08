---
tags:
  - driver
  - realtek
  - wifi
  - kmdf
  - reverse-engineering
  - validation
aliases:
  - WdfValidateBindInfo,
  - Gate1
fecha: 2026-10-12
---
### Qué hace WdfVersionBind realmente

**No solo valida — itera y vincula clases WDF.** El nombre `WdfValidateBindInfo` era provisional y ahora está desactualizado. Sugiero **`WdfBindClassTable`**: recorre una tabla de entries de 0x50 bytes, valida cada uno, y ejecuta el binding de clase correspondiente (directo o vía custom binder).

### Los tres mecanismos de defensa/ofuscación

| # | Mecanismo | Dónde | Propósito |
|---|-----------|-------|-----------|
| 1 | Sanity check `start > end` | Antes del loop | Detecta binario parcheado/reordenado |
| 2 | Magic `0x50` por entry | Cada iteración | Detecta entries corruptos o insertados |
| 3 | Custom binders (offset `+0x38`) | Cada iteración | Interposición en la inicialización WDF |

### El patrón de interposición es el hallazgo clave

Cada entry puede tener un **wrapper** que recibe la dirección de `WdfVersionBindClass` como argumento. Esto permite al driver:

- Interceptar la inicialización de cualquier clase WDF
- Modificar parámetros antes de pasar al framework
- Completamente reemplazar el comportamiento de binding
- Ocultar lógica dentro de funciones aparentemente legítimas

---

## Reconstrucción en C

```c
// ── Definiciones ──────────────────────────────────────────────

#define CLASS_ENTRY_SIZE  0x50

typedef struct _WDF_CLASS_BIND_ENTRY {
    ULONG   Size;               // +0x00 = 0x50 (validado)
    BYTE    Reserved1[0x34];   // +0x04 .. +0x37
    PVOID   CustomBindFn;       // +0x38 = custom binder o NULL
    BYTE    Reserved2[0x10];   // +0x40 .. +0x4F
} WDF_CLASS_BIND_ENTRY;         // total = 0x50

typedef NTSTATUS (*CUSTOM_CLASS_BIND_FN)(
    PVOID  OriginalBindClass,   // rcx = &WdfVersionBindClass
    PVOID  BindInfo,            // rdx = &WDF_BIND_INFO
    PVOID  WdfGlobals,          // r8  = pWdfGlobals
    PVOID  ClassEntry           // r9  = entry actual (0x50 bytes)
);

// ── Función reconstruida ──────────────────────────────────────

NTSTATUS WdfBindClassTable(PWDF_BIND_INFO BindInfo)
{
    // Rango de la tabla (direcciones estáticas en .data)
    PBYTE start = (PBYTE)&ClassBindTable_Start;   // 0x140A7BAC0
    PBYTE end   = (PBYTE)ClassBindTable_End;       // 0x140A7BAD0

    // Sanity check anti-tamper [HECHO]
    // Si start > end, el binario fue alterado
    if (start > end)
        return STATUS_INVALID_IMAGE_FORMAT;         // 0xC000007B

    PBYTE entry = start;

    // Loop de binding por entries [HECHO]
    while (entry < end) {

        // Validar magic/sizetag del entry [HECHO]
        if (*(DWORD*)entry != CLASS_ENTRY_SIZE) {
            return ???;           // [PENDIENTE] 5 bytes en Error_InvalidSize
        }

        // Tracker del entry actual [HECHO]
        g_CurrentClassEntry = entry;

        // Obtener custom binder [HECHO]
        PVOID customFn = *(PVOID*)(entry + 0x38);

        NTSTATUS status;

        if (customFn == NULL) {
            // Ruta A: binder por defecto del framework [HECHO]
            status = WdfVersionBindClass(
                BindInfo,
                pWdfGlobals,
                entry);
        } else {
            // Ruta B: custom binder (wrapper/interposición) [HECHO]
            // Recibe la función original como primer argumento
            status = ((CUSTOM_CLASS_BIND_FN)customFn)(
                &WdfVersionBindClass,
                BindInfo,
                pWdfGlobals,
                entry);
        }

        // Abortar si el binding falló [HECHO]
        if (status < 0)
            return status;

        // Siguiente entry [HECHO]
        entry += CLASS_ENTRY_SIZE;
    }

    return STATUS_SUCCESS;
}
```

---

## Documentación Obsidian
---
# WdfBindClassTable

> [!info] Renombrado desde `WdfValidateBindInfo`
> El nombre original era provisional. La función no solo valida:
> itera una tabla de entries y ejecuta el binding de clases WDF
> (directo o via custom binders). Nombre propuesto: `WdfBindClassTable`.

Itera la tabla de entries de clase WDF, valida el tamaño de cada entry,
y ejecuta el binding correspondiente. Si un entry tiene un custom binder
(offset +0x38), lo invoca como wrapper de `WdfVersionBindClass`.

**Rol:** Gate 1 de [[DriverEntry]] — primer paso post-bind de KMDF.

---

## Firma

```c
NTSTATUS WdfBindClassTable(PWDF_BIND_INFO BindInfo);
```

| Param | Reg | Descripción |
|-------|-----|-------------|
| `BindInfo` | `rcx` → `rdi` | Estructura WDF_BIND_INFO (KmdfLibrary v1.13, 438 funcs) |

| Return | Condición |
|--------|-----------|
| `STATUS_SUCCESS` (0) | Todas las clases vinculadas correctamente |
| NTSTATUS del binding | Si `WdfVersionBindClass` o custom binder falla |
| `[PENDIENTE]` | Si un entry tiene tamaño inválido (magic != 0x50) |
| `0xC000007B` | `STATUS_INVALID_IMAGE_FORMAT` (sanity check falla) |

---

## Marco de Pila

```
        ┌─────────────────────────┐
RSP0    │ dirección de retorno    │
+08h    │ home slot 0: rbx        │
+10h    │ home slot 1: rsi        │
        ├─────────────────────────┤
-08h    │ rdi (push)              │
        ├─────────────────────────┤
        │ shadow space (0x20)     │
RSP     └─────────────────────────┘

Frame total: 0x28 bytes
Alineación: 16B verificada ✓
```

**Registros persistentes:**

| Reg | Rol |
|-----|-----|
| `rdi` | `&WDF_BIND_INFO` (argumento) |
| `rbx` | iterador / puntero al entry actual |
| `rsi` | límite superior del loop |
| `eax` | acumulador / NTSTATUS de retorno |

> No usa `rbp` como registro constante (a diferencia de [[DriverEntry]]).

---

## Mapa de Control de Flujo

```
        WdfBindClassTable(BindInfo)
                    │
                    ▼
         ┌──────────────────┐
         │ Sanity check:    │
         │ start > end ?    │──── SÍ ──► return 0xC000007B
         └────────┬─────────┘            (STATUS_INVALID_IMAGE_FORMAT)
                  │ NO
                  ▼
    ┌────► ┌──────────────────┐
    │      │ entry < end ?    │──── NO ──► return SUCCESS (eax=0)
    │      └────────┬─────────┘
    │               │ SÍ
    │               ▼
    │      ┌──────────────────┐
    │      │ [entry] == 0x50? │──── NO ──► return ??? [PENDIENTE]
    │      └────────┬─────────┘
    │               │ SÍ
    │               ▼
    │      g_CurrentClassEntry = entry
    │               │
    │               ▼
    │      ┌──────────────────┐
    │      │ entry+0x38 != 0? │
    │      └──┬───────────┬───┘
    │      SÍ │           │ NO
    │         ▼           ▼
    │   ┌──────────┐ ┌──────────────┐
    │   │ Custom   │ │ WdfVersion   │
    │   │ Binder   │ │ BindClass    │
    │   │ (wrapper)│ │ (directo)    │
    │   └────┬─────┘ └──────┬───────┘
    │        │              │
    │        └──────┬───────┘
    │               ▼
    │      ┌──────────────────┐
    │      │ status < 0 ?     │──── SÍ ──► return status
    │      └────────┬─────────┘
    │               │ NO
    │               ▼
    │      entry += 0x50
    │               │
    └───────────────┘
```

---

## Estructura del Entry (`0x50` bytes)

```c
struct WDF_CLASS_BIND_ENTRY {       // auto-descriptivo
    ULONG   Size;                   // +0x00 = 0x50 (magic, validado)
    BYTE    Reserved1[0x34];       // +0x04 .. +0x37
    PVOID   CustomBindFn;           // +0x38 = custom binder o NULL
    BYTE    Reserved2[0x10];       // +0x40 .. +0x4F
};
```

> [!important] Auto-descripción
> El primer DWORD de cada entry declara su propio tamaño (0x50),
> que coincide con el stride del loop. Esto permite al validador
> detectar entries corruptos, insertados o reordenados.

---

## Los Dos Caminos de Binding

### Ruta A — Binder por defecto (`+0x38 == NULL`)

```x64asm
mov     rdx, cs:pWdfGlobals
mov     r8, rbx
mov     rcx, rdi
call    WdfVersionBindClass
```

```c
WdfVersionBindClass(BindInfo, pWdfGlobals, ClassEntry);
```

Llamada estándar al framework WDF para vincular una clase.

### Ruta B — Custom Binder (`+0x38 != NULL`)

```x64asm
mov     r8, cs:pWdfGlobals
lea     rcx, WdfVersionBindClass    ; ← función original como arg
mov     r9, rbx
mov     rdx, rdi
call    rax                          ; llamar custom binder
```

```c
typedef NTSTATUS (*CUSTOM_CLASS_BIND_FN)(
    PVOID  OriginalBindClass,    // rcx = &WdfVersionBindClass
    PVOID  BindInfo,             // rdx = &WDF_BIND_INFO
    PVOID  WdfGlobals,           // r8  = pWdfGlobals
    PVOID  ClassEntry            // r9  = entry actual
);
```

> [!warning] Patrón de interposición
> El custom binder recibe la dirección de la función original como
> **primer argumento**. Esto le permite llamarla, modificar parámetros,
> o reemplazar completamente el comportamiento de binding.

**Estrategias posibles del custom binder:**

| Estrategia | Comportamiento |
|-----------|----------------|
| Proxy | Llama al original con args modificados |
| Pre/Post hook | Ejecuta lógica antes/después del original |
| Reemplazo total | Ignora el original, ejecuta lógica propia |
| Filtro | Decide en runtime si llamar o no al original |

---

## Mecanismos de Defensa

| # | Mecanismo | Evidencia | Propósito |
|---|-----------|-----------|-----------|
| 1 | Sanity check `start > end` | `cmp rcx, rsi` / `jbe` | Detecta binario parcheado/reordenado |
| 2 | Magic `0x50` por entry | `cmp dword [rbx], 50h` | Detecta entries corruptos o inyectados |
| 3 | Custom binders | `call rax` si `+0x38 != 0` | Interposición opaca en init de clases WDF |

---

## Globales Tocados

| Dirección | Nombre | Escritura | Uso |
|-----------|--------|-----------|-----|
| `0x140A7BAC0` | `ClassBindTable_Start` | (solo lectura) | Inicio de la tabla |
| `0x140A7BAD0` | `ClassBindTable_End` | (solo lectura) | Fin de la tabla |
| `0x140A7BAD8` | `g_CurrentClassEntry` | Cada iteración | Entry en procesamiento |

> `g_CurrentClassEntry` se escribe **antes** de decidir el camino de binding.
> Probablemente lo usan los custom binders o [[PreUnbind_Cleanup]] para saber
> hasta qué entry se llegó.

---

## Código de Error

| NTSTATUS | Valor | Cuándo |
|----------|-------|--------|
| `STATUS_SUCCESS` | `0x00000000` | Todas las clases vinculadas |
| `[PENDIENTE]` | `???` | Entry con magic != 0x50 |
| `STATUS_INVALID_IMAGE_FORMAT` | `0xC000007B` | Sanity check falla (binario alterado) |

> [!question] Hueco de 5 bytes
> Entre `Error_InvalidSize` (0x14007C023) y `Epilogue` (0x14007C028)
> hay 5 bytes sin documentar. Probablemente un `mov eax, <NTSTATUS>`.
> Sin este valor, el error path retornaría SUCCESS — lo cual sería un bug.

---

## Reconstrucción en C

```c
#define CLASS_ENTRY_SIZE  0x50

typedef struct _WDF_CLASS_BIND_ENTRY {
    ULONG   Size;               // +0x00 = 0x50
    BYTE    Reserved1[0x34];
    PVOID   CustomBindFn;       // +0x38
    BYTE    Reserved2[0x10];
} WDF_CLASS_BIND_ENTRY;

typedef NTSTATUS (*CUSTOM_CLASS_BIND_FN)(
    PVOID, PVOID, PVOID, PVOID
);

NTSTATUS WdfBindClassTable(PWDF_BIND_INFO BindInfo)
{
    PBYTE start = (PBYTE)&ClassBindTable_Start;
    PBYTE end   = (PBYTE)ClassBindTable_End;

    // Anti-tamper: sanity check
    if (start > end)
        return STATUS_INVALID_IMAGE_FORMAT;

    PBYTE entry = start;

    while (entry < end) {
        // Validar magic del entry
        if (*(DWORD*)entry != CLASS_ENTRY_SIZE)
            return ???;  // [PENDIENTE]

        // Tracker del entry actual
        g_CurrentClassEntry = entry;

        // Ejecutar binding
        PVOID customFn = *(PVOID*)(entry + 0x38);
        NTSTATUS status;

        if (customFn == NULL) {
            status = WdfVersionBindClass(
                BindInfo, pWdfGlobals, entry);
        } else {
            status = ((CUSTOM_CLASS_BIND_FN)customFn)(
                &WdfVersionBindClass,
                BindInfo, pWdfGlobals, entry);
        }

        if (status < 0)
            return status;

        entry += CLASS_ENTRY_SIZE;
    }

    return STATUS_SUCCESS;
}
```

---

## Funciones Vinculadas

| Función | Rol | Documentada en |
|---------|-----|----------------|
| [[DriverEntry]] | Llamador (Gate 1) | [[DriverEntry]] |
| `WdfVersionBindClass` | Binding estándar WDF (externa) | (framework) |
| Custom binders | Wrappers/interposición | [desconocidos] |
| [[PreUnbind_Cleanup]] | Probable uso de `g_CurrentClassEntry` | [[PreUnbind_Cleanup]] |

---

## Preguntas Abiertas

1. **¿Qué NTSTATUS retorna `Error_InvalidSize`?** (5 bytes pendientes)
2. **¿Cuántos entries tiene la tabla?** `(end - start) / 0x50`
3. **¿Qué entries tienen custom binder (`+0x38 != 0`)?**
   Cada uno es un punto de interposición potencial.
4. **¿Qué hacen los custom binders?** Analizar cada uno individualmente.

---

*Última actualización: análisis completo basado en desensamblado binario
(x64, IDA Free + decompiler). Afirmaciones [HECHO] verificadas contra
código máquina. [PENDIENTE] marca huecos que requieren verificación.*

---

## Renombrados sugeridos

| Actual                | Renombrar a            |
| --------------------- | ---------------------- |
| `WdfValidateBindInfo` | `WdfBindClassTable`    |
| `unk_140A7BAC0`       | `ClassBindTable_Start` |
| `qword_140A7BAD0`     | `ClassBindTable_End`   |
| `off_140A7BAD8`       | `g_CurrentClassEntry`  |
| `loc_14007BFCE`       | `Loop_Init`            |
| `loc_14007BFD5`       | `Loop_Head`            |
| `loc_14007C007`       | `Default_Bind`         |
| `loc_14007C019`       | `Loop_Next`            |
| `loc_14007C023`       | `Error_InvalidSize`    |
| `loc_14007C028`       | `Epilogue`             |

---

## Para cerrar esta función

Solo falta **una cosa**: los 5 bytes en `Error_InvalidSize` (0x14007C023 → 0x14007C028). Pégame esa instrucción y el `[PENDIENTE]` se convierte en `[HECHO]`.