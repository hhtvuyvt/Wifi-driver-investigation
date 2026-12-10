---
tags:
aliases:
  - FxStubInitTypes, Phase2_PostBindInit, sub_14007BF30, Gate 2
status: complete
date: 2026-03-09
---
# FxStubInitTypes

**Gate 2** de [[DriverEntry]] — un **guard anti-patching puro**. No
hace ninguna inicialización real. Comprueba el orden de los límites
`Phase2_Table_Start` y `Phase2_Table_End`, y retorna éxito o
`STATUS_INVALID_IMAGE_FORMAT`.

> **[HECHO]** El nombre del símbolo en el binario es `FxStubInitTypes`;
> `Phase2_PostBindInit` era un nombre provisional de esta nota.
> La función **no inicializa nada**. Es un sanity check similar al de
> [[WdfBindClassTable]] y [[PreUnbind_Cleanup]].

---

## 1. Relación con otras funciones

| Función | Rol | Relación |
|---------|-----|----------|
| [[DriverEntry]] | Llama como Gate 2 | Después de [[WdfBindClassTable]] |
| [[WdfBindClassTable]] | Gate 1 — mismo patrón | Anti-patching idéntico |
| [[PreUnbind_Cleanup]] | Cleanup — mismo patrón | Anti-patching idéntico |
| [[RegisterDeviceOrReportAnomaly]] | Gate 3 — el que sí hace init real | Siguiente gate |

---

## 2. Firma y Convención

```c
NTSTATUS FxStubInitTypes(void);
```

**Sin argumentos.** Lee directamente de memoria estática.

**Dirección original:** `0x14007BF30`

---

## 3. Código completo

```c
NTSTATUS FxStubInitTypes(void)
{
    ULONG_PTR startAddress = (ULONG_PTR)&g_Phase2TableBoundaries.Start[0];
    ULONG_PTR endAddress = (ULONG_PTR)&g_Phase2TableBoundaries.End;

    if (startAddress > endAddress)
        return STATUS_INVALID_IMAGE_FORMAT;

    return STATUS_SUCCESS;
}
```

En la reconstrucción, `g_Phase2TableBoundaries` representa los dos límites
como un único bloque, con `End` a `+0x10` respecto de `Start`.

**Asm:**

```x64asm
lea     rax, [Phase2_Table_Start]
lea     rdi, [Phase2_Table_End]
cmp     rax, rdi
jbe     valid_range
mov     eax, 0C000007Bh          ; STATUS_INVALID_IMAGE_FORMAT
jmp     epilogue

valid_range:
lea     rax, [Phase2_Table_End]
cmp     rax, rdi                 ; End == End
jnc     success                  ; siempre salta
; Código inalcanzable: valida Size, invoca el callback y avanza 0x28 bytes.
success:
xor     eax, eax                 ; STATUS_SUCCESS
epilogue:
ret
```

El bloque inalcanzable también contiene una ruta que devolvería
`STATUS_INFO_LENGTH_MISMATCH` (`0xC0000004`), pero no forma parte del
comportamiento efectivo de esta build.

---

## 4. Mapa de Control de Flujo

```mermaid
flowchart TD
    Start(["<b>FxStubInitTypes</b><br/>(void)"])
    Start --> Check{"&Phase2_Table_Start<br/><= &Phase2_Table_End?"}
    Check -->|"SÍ (normal)"| OK["return <b>0</b><br/>STATUS_SUCCESS"]
    Check -->|"NO (corrupto)"| Err["return <b>0xC000007B</b><br/>STATUS_INVALID_IMAGE_FORMAT"]

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style OK fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
    style Err fill:#ffcdd2,stroke:#c62828,stroke-width:2px,color:#000
```

---

## 5. El valor `3221225595`

```
3221225595 decimal = 0xC000007B hex = STATUS_INVALID_IMAGE_FORMAT
```

| Código | Hex | NTSTATUS | Significado |
|--------|-----|----------|-------------|
| `3221225595` | `0xC000007B` | `STATUS_INVALID_IMAGE_FORMAT` | "El formato de la imagen es inválido" |

> **[HECHO]** Si las direcciones de la tabla quedan invertidas
> (por modificación del binario), el driver **se niega a cargar** con
> este error. El I/O Manager de Windows lo reporta como fallo de
> carga del driver.

---

## 6. Los tres guards anti-patching

| Función | Gate | Check | Error | ¿Hace algo más? |
|---------|------|-------|-------|-----------------|
| [[WdfBindClassTable]] | Gate 1 | `Header > Entries` | `0xC000007B` | Loop muerto |
| **`FxStubInitTypes`** | **Gate 2** | **`Start > End`** | **`0xC000007B`** | **No — solo check; loop muerto** |
| [[PreUnbind_Cleanup]] | Cleanup | `entry == Header \|\| start > end` | No retorna error | Loop muerto |

**[HECHO]** Gate 2 compara los límites y, si el rango es válido,
compara `End` consigo mismo. El segundo salto siempre evita el loop.

---

## 7. Globales Tocados

| Global | Tipo | Operación | Contenido |
|--------|------|-----------|-----------|
| `Phase2_Table_Start` | `UCHAR[]` | Read (dirección) | Inicio de la tabla |
| `Phase2_Table_End` | `UCHAR[]` | Read (dirección) | Fin de la tabla |

> **[HECHO]** El ensamblador conserva código para iterar entradas de
> `0x28` bytes, pero la comparación `End` contra `End` evita siempre
> ese bloque en esta build.

---

## 8. Por qué Gate 3 nunca falla

En [[DriverEntry]] los tres gates están en cortocircuito:

```c
if ((status = WdfBindClassTable(&g_WdfBindInfo)) < 0 ||    // Gate 1
    (status = FxStubInitTypes()) < 0 ||                     // Gate 2
    (status = RegisterDeviceOrReportAnomaly(...)) < 0)      // Gate 3
{
    EvtDriverCleanup_Or_Destructor();
    return status;
}
```

| Gate | ¿Puede fallar? | Si falla |
|------|---------------|----------|
| Gate 1 | Solo si binario parcheado | Cleanup + return |
| Gate 2 | Solo si binario parcheado | Cleanup + return |
| **Gate 3** | **Nunca** (retorna 1 siempre) | — |

**[HECHO]** Gates 1 y 2 solo fallan con binario parcheado. Gate 3
nunca falla. El código de cleanup (`EvtDriverCleanup_Or_Destruct or`)
solo se ejecuta con **binario manipulado**.

---

## 9. Hallazgos

| # | Hallazgo | Tipo | Detalle |
|---|----------|------|---------|
| 1 | No hace inicialización | **Nombre engañoso** | Solo sanity check anti-patching |
| 2 | `0xC000007B` = `STATUS_INVALID_IMAGE_FORMAT` | **Anti-patching** | Niega carga si memoria corrupta |
| 3 | Guard de límites | **Defensivo** | Comprueba `Start <= End`; el loop es inalcanzable |
| 4 | Sin argumentos | **Ofuscación** | Lee de memoria estática directamente |
| 5 | Loop de inicialización muerto | **Código inalcanzable** | `End` se compara consigo mismo y se salta el loop |
| 6 | Solo falla con binario parcheado | **Defensivo** | En uso normal siempre retorna 0 |

---

## 10. Preguntas

### ¿Qué contiene `Phase2_Table_Start` / `Phase2_Table_End`?

**[HIPÓTESIS]** Direcciones de memoria estática (posiblemente
adyacentes o casi). En esta compilación, no hay entries entre ellas.
En una compilación con entries, habría datos de inicialización de
fase 2.

### ¿Por qué "Phase2"?

**[HIPÓTESIS]** Fase 2 de la inicialización del framework WDF.
Después del bind (fase 1) y antes del registro del dispositivo
(fase 3 = [[RegisterDeviceOrReportAnomaly]]). El nombre sugiere que
originalmente había código de init aquí.

---

## 11. Renombrados en IDA

| Nombre                | Dirección     | Estado          |
| --------------------- | ------------- | --------------- |
| `FxStubInitTypes` | `0x14007BF30` | ✅ Nombre del símbolo |
| `Phase2_Table_Start`  | `0x140A7BAE0` | ✅ Ya renombrado |
| `Phase2_Table_End`    | `0x140A7BAF0` | ✅ Ya renombrado |

---

## 12. Funciones Vinculadas

| Función                            | Dirección     | Relación               | Documentada en                      |
| ---------------------------------- | ------------- | ---------------------- | ----------------------------------- |
| [[DriverEntry]]                    | `0x14007BD80` | Llama como Gate 2      | [[DriverEntry]]                     |
| [[WdfBindClassTable]]              | `0x14007BFA0` | Gate 1 — mismo patrón  | [[WdfBindClassTable]]               |
| [[PreUnbind_Cleanup]]              | `0x14007C040` | Cleanup — mismo patrón | [[PreUnbind_Cleanup]]               |
| [[RegisterDeviceOrReportAnomaly]]  | `0x140040950` | Gate 3 — init real     | [[RegisterDeviceOrReportAnomaly]]   |
| [[EvtDriverCleanup_Or_Destructor]] | `0x14007BD70` | Cleanup si gate falla  | [[EvtDriverCleanup_Or_Destruct or]] |

---

*Última actualización: análisis completo basado en desensamblado binario
(x64, IDA Free decompiler + asm verification). Todas las afirmaciones
marcadas [HECHO] están verificadas contra el código máquina.*