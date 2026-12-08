---
tags:
aliases:
  - Phase2_PostBindInit, sub_14007BF30, Gate 2
status: complete
date: 2026-03-09
---
# Phase2_PostBindInit

**Gate 2** de [[DriverEntry]] — un **guard anti-patching puro**. No
hace ninguna inicialización real. Solo verifica que la tabla Phase2
esté coherente en memoria y retorna éxito o `STATUS_INVALID_IMAGE_FORMAT`.

> **[HECHO]** A pesar del nombre ("Post Bind Init"), la función
> **no inicializa nada**. Es un sanity check idéntico al de
> [[WdfBindClassTable]] y [[PreUnbind_Cleanup]].
>
> El nombre correcto sería `ValidatePhase2Table`.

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
__int64 Phase2_PostBindInit(void);
```

**Sin argumentos.** Lee directamente de memoria estática.

**Dirección original:** `0x14007BF30`

---

## 3. Código completo

```c
__int64 Phase2_PostBindInit()
{
    if (&Phase2_Table_Start <= &Phase2_Table_End)
        return 0;                // STATUS_SUCCESS
    else
        return 3221225595LL;    // 0xC000007B = STATUS_INVALID_IMAGE_FORMAT
}
```

**Asm:**

```x64asm
lea     rcx, Phase2_Table_Start
lea     rdx, Phase2_Table_End
cmp     rcx, rdx
jbe     short ok
mov     eax, 0C000007Bh          ; STATUS_INVALID_IMAGE_FORMAT
retn
ok:
xor     eax, eax                 ; STATUS_SUCCESS
retn
```

---

## 4. Mapa de Control de Flujo

```mermaid
flowchart TD
    Start(["<b>Phase2_PostBindInit</b><br/>(void)"])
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
> (por parcheo o corrupción), el driver **se niega a cargar** con
> este error. El I/O Manager de Windows lo reporta como fallo de
> carga del driver.

---

## 6. Los tres guards anti-patching

| Función | Gate | Check | Error | ¿Hace algo más? |
|---------|------|-------|-------|-----------------|
| [[WdfBindClassTable]] | Gate 1 | `Header > Entries` | `0xC000007B` | Loop muerto |
| **[[Phase2_PostBindInit]]** | **Gate 2** | **`Start > End`** | **`0xC000007B`** | **No — solo check** |
| [[PreUnbind_Cleanup]] | Cleanup | `entry == Header \|\| start > end` | No retorna error | Loop muerto |

**[HECHO]** Los tres usan el mismo patrón: comparar punteros de
inicio y fin de una tabla. Si están invertidos, la memoria fue
corrompida o el binario fue parcheado.

---

## 7. Globales Tocados

| Global | Tipo | Operación | Contenido |
|--------|------|-----------|-----------|
| `Phase2_Table_Start` | `UCHAR[]` | Read (dirección) | Inicio de la tabla |
| `Phase2_Table_End` | `UCHAR[]` | Read (dirección) | Fin de la tabla |

> **[HIPÓTESIS]** La tabla Phase2 podría haber contenido entries
> de inicialización en una versión anterior del driver. En esta
> compilación está vacía (o las direcciones son adyacentes).

---

## 8. Por qué Gate 3 nunca falla

En [[DriverEntry]] los tres gates están en cortocircuito:

```c
if ((status = WdfBindClassTable(&g_WdfBindInfo)) < 0 ||    // Gate 1
    (status = Phase2_PostBindInit()) < 0 ||                 // Gate 2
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
| 3 | Mismo patrón en 3 funciones | **Defensivo** | `start > end` check repetido |
| 4 | Sin argumentos | **Ofuscación** | Lee de memoria estática directamente |
| 5 | Función más simple del driver | **Minimalista** | 2 instrucciones + return |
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
| `Phase2_PostBindInit` | `0x14007BF30` | ✅ Ya renombrado |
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