---
tags:
aliases:
  - WdfVersionUnbind, __imp_WdfVersionUnbind
status: complete
confidence: high
---
# WdfVersionUnbind

Thunk de IAT que desvincula el driver del framework KMDF. Es el
**inverso exacto** de `WdfVersionBind` — se llama al final del ciclo
de vida del driver para liberar todos los recursos del framework.

> **[HECHO]** Es una función **externa** de `WDFLDR.SYS` (Windows
> Driver Framework Loader). El driver Realtek solo tiene un thunk de
> IAT — la implementación real vive en el framework de Microsoft.
>
> ```
> WdfVersionUnbind (thunk en este driver)
>   └── jmp [__imp_WdfVersionUnbind]  →  WDFLDR.SYS (implementación real)
> ```

---

## 1. Relación con otras funciones

| Función                            | Rol                                     | Relación                     |
| ---------------------------------- | --------------------------------------- | ---------------------------- |
| [[WdfVersionBind]]                 | Bind del framework                      | **Inverso exacto**           |
| [[EvtDriverCleanup_Or_Destructor]] | Llama a esta función (tail-call)        | Último paso del cleanup      |
| [[PreUnbind_Cleanup]]              | Unbind de class entries                 | Paso previo a esta función   |
| [[Custom_Realtek_DriverUnload]]    | Vía [[EvtDriverCleanup_Or_Destruct or]] | Invocador indirecto          |
| [[j_EvtDriverCleanup]]             | Vía [[EvtDriverCleanup_Or_Destruct or]] | Invocador indirecto (Hook B) |

---

## 2. Firma y Convención

```c
NTSTATUS __fastcall WdfVersionUnbind(
    PUNICODE_STRING          RegistryPath,    // rcx
    PWDF_BIND_INFO           BindInfo,        // rdx
    PWDF_DRIVER_GLOBALS      WdfGlobals       // r8
);
```

**Retorna:** NTSTATUS del framework.

**Dirección del thunk:** IAT → `ndis.sys` / `WDFLDR.SYS`
**Símbolo IAT:** `__imp_WdfVersionUnbind`

---

## 3. Código

```c
// Thunk de IAT — solo un jmp indirecto
__int64 __fastcall WdfVersionUnbind(__int64 a1, __int64 a2, __int64 a3)
{
    return __imp_WdfVersionUnbind(a1, a2, a3);
}
```

**Asm:**

```x64asm
WdfVersionUnbind proc near
    jmp     cs:__imp_WdfVersionUnbind    ; salto indirecto por IAT
WdfVersionUnbind endp
```

> **[HECHO]** Es un `jmp` (no `call`). No tiene frame propio.
> La implementación real está en `WDFLDR.SYS` y se resuelve
> en runtime por el loader de Windows.

---

## 4. Simetría con WdfVersionBind

| Parámetro | `WdfVersionBind` | `WdfVersionUnbind` |
|-----------|-----------------|-------------------|
| rcx | `DriverObject` | `RegistryPath` (DestinationString) |
| rdx | `RegistryPath` (DestinationString) | `BindInfo` |
| r8 | `BindInfo` | `WdfGlobals` |
| r9 | `WdfGlobals` (out) | — (no necesita) |
| Retorna | NTSTATUS | NTSTATUS |

> **[HECHO]** El unbind no necesita `DriverObject` porque el framework
> ya lo tiene registrado internamente. El `WdfGlobals` se pasa como
> argumento directo (no como puntero a puntero) porque ya fue
> inicializado por el bind.

---

## 5. Mapa de Control de Flujo

```mermaid
flowchart TD
    Start(["<b>WdfVersionUnbind</b><br/>(RegistryPath, BindInfo, WdfGlobals)"])
    Start --> Thunk["<b>jmp [__imp_WdfVersionUnbind]</b><br/>→ WDFLDR.SYS"]
    Thunk --> Impl["<b>Implementación real</b><br/>(Microsoft framework)"]
    Impl --> Return(["return NTSTATUS"])

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style Thunk fill:#fff9c4,stroke:#f9a825,stroke-width:2px,color:#000
    style Impl fill:#e0e0e0,stroke:#9e9e9e,stroke-dasharray: 5 5,color:#000
    style Return fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
```

---

## 6. Uso en el driver — tail-call desde cleanup

```c
// En EvtDriverCleanup_Or_Destructor:
NTSTATUS EvtDriverCleanup_Or_Destructor(VOID)
{
    PreUnbind_Cleanup(&g_WdfBindInfo);     // paso 1: unbind entries

    return WdfVersionUnbind(               // paso 2: unbind framework
        &DestinationString,
        &g_WdfBindInfo,
        pWdfGlobals);
}
```

**Asm del tail-call:**

```x64asm
; EvtDriverCleanup_Or_Destructor
sub     rsp, 28h
lea     rcx, WDF_BIND_INFO
call    PreUnbind_Cleanup
mov     r8, cs:pWdfGlobals
lea     rdx, WDF_BIND_INFO
lea     rcx, DestinationString
add     rsp, 28h                  ; destruir frame ANTES del jmp
jmp     WdfVersionUnbind           ; tail-call (sin return propio)
```

> **[HECHO]** `EvtDriverCleanup_Or_Destruct or` destruye su frame
> antes del `jmp`. `WdfVersionUnbind` retorna directamente al
> llamador original. Optimización estándar de MSVC.

---

## 7. Cadena completa de unbind

```
Custom_Realtek_DriverUnload / j_EvtDriverCleanup
  └── EvtDriverCleanup_Or_Destruct or
        ├── PreUnbind_Cleanup(&WDF_BIND_INFO)
        │     └── [por cada entry:]
        │           ├── WdfVersionUnbindClass (default)
        │           └── CustomUnbindFn (custom)
        │
        └── WdfVersionUnbind(DestinationString, WDF_BIND_INFO, pWdfGlobals)
              └── __imp_WdfVersionUnbind → WDFLDR.SYS
```

---

## 8. Qué hace internamente (implementación de Microsoft)

**[HIPÓTESIS alta]** Basado en la documentación de WDK:

| Paso | Operación |
|------|-----------|
| 1 | Verificar que el bind fue exitoso |
| 2 | Desregistrar callbacks del framework |
| 3 | Liberar memoria del `FuncTable` (438 entries) |
| 4 | Limpiar `WdfGlobals` |
| 5 | Desvincular de WDFLDR.SYS |

> **[HECHO]** No es código del driver Realtek — es de Microsoft.
> No necesitamos reconstruirlo.

---

## 9. Globales Tocados

| Global | Operación | Momento |
|--------|-----------|---------|
| `DestinationString` | Read (RegistryPath) | Arg1 |
| `g_WdfBindInfo` | Read (BindInfo) | Arg2 |
| `pWdfGlobals` | Read (WdfGlobals) | Arg3 |

---

## 10. Hallazgos

| # | Hallazgo | Tipo | Detalle |
|---|----------|------|---------|
| 1 | Thunk de IAT (jmp indirecto) | **Import** | Implementación en WDFLDR.SYS |
| 2 | Inverso exacto de WdfVersionBind | **Simetría** | Bind/Unbind del framework |
| 3 | No necesita DriverObject | **Diseño** | Framework ya lo tiene registrado |
| 4 | WdfGlobals como arg directo | **Diseño** | A diferencia del bind que usa puntero a puntero |
| 5 | Recibe 3 args (bind recibe 4) | **Asimetría** | Bind tiene out param, unbind no |
| 6 | Tail-call desde cleanup | **Compiler** | Optimización MSVC |
| 7 | No es código Realtek | **Framework** | Microsoft — no reconstruir |

---

## 11. Preguntas

### ¿Qué pasa si `WdfVersionUnbind` se llama sin `WdfVersionBind` previo?

**[HIPÓTESIS]** El framework probablemente retorna error
(`STATUS_INVALID_PARAMETER` o similar). El driver lo maneja porque
el retorno de `EvtDriverCleanup_Or_Destruct or` no se verifica en
el caller.

### ¿Por qué recibe `DestinationString` y no `RegistryPath` original?

**[HECHO]** `DestinationString` es la copia local de `RegistryPath`
que se hizo en [[DriverEntry]]. El framework usa el mismo puntero
que recibió en el bind para identificar la sesión.

### ¿Se puede llamar múltiples veces?

**[HIPÓTESIS]** El framework probablemente tiene protección contra
double-unbind. Pero en este driver está protegido por el flujo:
solo se llama desde [[EvtDriverCleanup_Or_Destruct or]], que solo se
invoca una vez en el cleanup.

---

## 12. Funciones Vinculadas

| Función                            | Dirección        | Relación           | Documentada en                      |
| ---------------------------------- | ---------------- | ------------------ | ----------------------------------- |
| `WdfVersionBind`                   | IAT → WDFLDR.SYS | Inverso (bind)     | [[DriverEntry]]                     |
| [[EvtDriverCleanup_Or_Destructor]] | `0x14007BD70`    | Caller (tail-call) | [[EvtDriverCleanup_Or_Destruct or]] |
| [[PreUnbind_Cleanup]]              | `0x14007C040`    | Paso previo        | [[PreUnbind_Cleanup]]               |
| `WdfVersionUnbindClass`            | FuncTable        | Unbind por entry   | (externa, framework)                |
| `WdfVersionBindClass`              | FuncTable        | Bind por entry     | (externa, framework)                |

---

## 13. Renombrados en IDA

| Nombre | Ubicación | Estado |
|--------|-----------|--------|
| `WdfVersionUnbind` | IAT | ✅ Ya nombrado por import |

---

*Última actualización: análisis completo basado en desensamblado binario
(x64, IDA Free decompiler + asm verification). Todas las afirmaciones
marcadas [HECHO] están verificadas contra el código máquina.*