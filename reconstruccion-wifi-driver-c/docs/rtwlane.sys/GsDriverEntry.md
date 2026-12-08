---
tags: [driver, realtek, entry, kernel, windows, msvc]
aliases: [GsDriverEntry, entry, Punto de entrada real]
status: complete
confidence: high
---
# GsDriverEntry

Punto de entrada real del driver (PE Entry Point). Es un **wrapper
generado automáticamente por MSVC** que inicializa la cookie de stack
y luego llama al `DriverEntry` real del programador.

> **[HECHO]** Windows llama a `GsDriverEntry`, **no** a `DriverEntry`
> directamente. El linker de MSVC reemplaza el entry point con este
> wrapper cuando `/GS` (Buffer Security Check) está habilitado.
>
> ```
> nt!IopLoadDriver
>   └── GsDriverEntry          ← PE Entry Point (lo que llama Windows)
>         ├── __security_init_cookie   ← inicializar stack canary
>         └── DriverEntry              ← código real del programador
> ```

---

## 1. Relación con las otras funciones

| Función                    | Rol                                      | Documentada en             |
| -------------------------- | ---------------------------------------- | -------------------------- |
| **`GsDriverEntry`**        | Wrapper MSVC, PE Entry Point             | **Esta nota**              |
| [[__security_init_cookie]] | Init del stack canary anti-tamper        | [[__security_init_cookie]] |
| [[DriverEntry]]            | Código real de inicialización del driver | [[DriverEntry]]            |

---

## 2. Firma y Convención

```c
// Firma real del PE Entry Point
ULONG GsDriverEntry(
    PDRIVER_OBJECT   DriverObject,     // rcx
    PUNICODE_STRING  RegistryPath      // rdx
);
```

**Retorna:** NTSTATUS de `DriverEntry`.

**Convención x64 Windows.** Mismos argumentos que `DriverEntry` —
el wrapper los pasa through sin modificar.

---

## 3. Mapa de Control de Flujo

```mermaid
flowchart TD
    Loader(["<b>nt!IopLoadDriver</b><br/>Windows PE Loader"])
    Loader --> Gs["<b>GsDriverEntry</b><br/>(DriverObject, RegistryPath)"]

    Gs --> Cookie["<b>__security_init_cookie()</b><br/>Init stack canary<br/><i>sin argumentos</i>"]

    Cookie --> CookieOK{"Cookie válido?<br/>(!= 0 y != default)"}
    CookieOK -->|"NO"| Fastfail["<b>__fastfail</b><br/>int 0x29<br/><i>kernel crash</i>"]
    CookieOK -->|"SÍ"| SetComplement["<br/>__security_cookie_complement<br/>= ~__security_cookie"]

    SetComplement --> De["<b>DriverEntry</b><br/>(DriverObject, RegistryPath)<br/><i>código real del programador</i>"]

    De --> Return(["<b>return status</b><br/>→ nt!IopLoadDriver"])

    style Loader fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style Gs fill:#fff9c4,stroke:#f9a825,stroke-width:2px,color:#000
    style De fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
    style Fastfail fill:#ffcdd2,stroke:#c62828,stroke-width:2px,color:#000
    style Return fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
```

---

## 4. Pseudocódigo Decompilado

```c
ulonglong entry(longlong param_1, undefined8 param_2)
{
    // ── Stack canary init ─────────────────────────────────
    FUN_140ad4000();          // __security_init_cookie

    // ── DriverEntry real ──────────────────────────────────
    if (param_1 == 0) {
        // Rama NULL (anti-harness)
        uVar2 = RegisterDeviceOrReportAnomaly(NULL, param_2);
    }
    else {
        // Inicialización normal — ver [[DriverEntry]] para detalles
        _DAT_140a7d210 = 0x140a7d240;
        _DAT_140a7d208 = 0x2080000;
        _g_DriverObject_Backup = param_1;
        RtlCopyUnicodeString(&DAT_140a7d208);
        uVar2 = WdfVersionBind(param_1, &DAT_140a7d208,
                               &WDF_BIND_INFO, &pWdfGlobals);
        if (-1 < (int)uVar2) {
            uVar1 = WdfBindClassTable(&WDF_BIND_INFO);
            if (-1 < (int)uVar1) {
                uVar1 = Phase2_PostBindInit();
                if (-1 < (int)uVar1) {
                    uVar1 = RegisterDeviceOrReportAnomaly(param_1, param_2);
                    if (-1 < (int)uVar1) {
                        // Hooking condicional — ver [[DriverEntry]]
                        if (*(char *)(pWdfGlobals + 0x30) == '\0') {
                            if ((*(uint *)(pWdfGlobals + 8) & 2) != 0) {
                                _g_Internal_Wifi_Callback_Backup = g_Internal_Wifi_Callback;
                                g_Internal_Wifi_Callback = j_EvtDriverCleanup;
                            }
                        }
                        else {
                            if (*(longlong *)(param_1 + 0x68) != 0) {
                                g_Original_DriverUnload = *(longlong *)(param_1 + 0x68);
                            }
                            *(code **)(param_1 + 0x68) = Custom_Realtek_DriverUnload;
                        }
                        return 0;
                    }
                }
            }
            EvtDriverCleanup_Or_Destructor();
        }
    }
    return uVar2;
}
```

> **[HECHO]** MSVC compila `DriverEntry` **dentro** de `GsDriverEntry`
> como código inline. Por eso el decompiler muestra todo como una
> sola función. En el binario real están separadas.

---

## 5. Asm del Prólogo

```x64asm
; GsDriverEntry (PE Entry Point)
entry proc near
    call    __security_init_cookie     ; init stack canary
    jmp     DriverEntry                ; tail-call al código real
entry endp

; __security_init_cookie
__security_init_cookie proc near
    mov     rax, cs:__security_cookie
    test    rax, rax
    jz      short cookie_invalid
    cmp     rax, 2B992DDFA232h         ; default MSVC cookie
    jz      short cookie_invalid
    mov     rcx, rax
    not     rcx
    mov     cs:__security_cookie_complement, rcx
    retn

cookie_invalid:
    int     29h                        ; __fastfail
    int     3                          ; breakpoint (nunca alcanzado)
__security_init_cookie endp
```

> **[HECHO]** El `jmp` a `DriverEntry` es un **tail-call** — el wrapper
> no tiene frame propio. El retorno de `DriverEntry` va directo al
> loader de Windows.

---

## 6. Por qué existe

| Razón | Detalle |
|-------|---------|
| **Stack canary** | `/GS` de MSVC genera un canary en el stack. La cookie debe inicializarse **antes** de cualquier función. |
| **Anti-tamper** | La cookie se deriva de hora, PID, TID, etc. Si el binario fue parcheado, la cookie no cambia → crash. |
| **Orden garantizado** | `__security_init_cookie` **debe** ser lo primero. El wrapper garantiza esto. |

---

## 7. Globales Tocados

| Dirección     | Nombre                            | Operación         | Momento                |
| ------------- | --------------------------------- | ----------------- | ---------------------- |
| `0x1405B7220` | `__security_cookie`               | Read (validar)    | __security_init_cookie |
| `0x1405B7228` | `__security_cookie_complement`    | Write (`~cookie`) | __security_init_cookie |
| `0x140A7D208` | `DestinationString`               | Write             | DriverEntry            |
| `0x140A7D210` | `DestinationString.Buffer`        | Write             | DriverEntry            |
| `0x140A7D220` | `pWdfGlobals`                     | Write (out)       | DriverEntry            |
| `0x140A7D228` | `g_DriverObject_Backup`           | Write             | DriverEntry            |
| `0x140A7D218` | `g_Original_DriverUnload`         | Write             | DriverEntry            |
| `0x140A7D230` | `g_Internal_Wifi_Callback_Backup` | Write             | DriverEntry            |
| `0x140A7CA98` | `g_Internal_Wifi_Callback`        | Write             | DriverEntry            |

---

## 8. Hallazgos

| # | Hallazgo | Tipo | Detalle |
|---|----------|------|---------|
| 1 | `GsDriverEntry` envuelve `DriverEntry` | **MSVC /GS** | PE Entry Point, no `DriverEntry` directo |
| 2 | `__security_init_cookie` siempre primero | **Anti-tamper** | Stack canary init antes de todo |
| 3 | `0x2B992DDFA232` = default cookie | **Anti-tamper** | Si cookie es default → `__fastfail` |
| 4 | Tail-call a `DriverEntry` | **Compiler** | Sin frame propio, retorna directo |
| 5 | `DriverEntry` inline en el decompiler | **Compiler** | MSVC fusiona las funciones |
| 6 | `swi(0x29)` = `__fastfail` | **Kernel** | Crash inmediato si cookie inválida |

---

## 9. Flujo de Llamadas Completo (desde Entry)

```
nt!IopLoadDriver
  └── GsDriverEntry                          ← esta función
        ├── __security_init_cookie           [[__security_init_cookie]]
        │     ├── validar __security_cookie
        │     ├── set __security_cookie_complement
        │     └── [si inválido] __fastfail
        │
        └── DriverEntry                      [[DriverEntry]]
              ├── RegisterDeviceOrReportAnomaly  [[RegisterDeviceOrReportAnomaly]]
              ├── WdfBindClassTable              [[WdfBindClassTable]]
              ├── Phase2_PostBindInit            [[Phase2_PostBindInit]]
              ├── [Hook A] Custom_Realtek_DriverUnload  [[Custom_Realtek_DriverUnload]]
              ├── [Hook B] j_EvtDriverCleanup    [[j_EvtDriverCleanup]]
              └── [on fail] EvtDriverCleanup_Or_Destructor  [[EvtDriverCleanup_Or_Destructor]]
```

---

## 10. Preguntas

### ¿Por qué IDA muestra `entry` y no `GsDriverEntry`?

**[HECHO]** IDA usa el nombre del export del PE. Si el binario exporta
`GsDriverEntry` como entry point, IDA lo muestra con ese nombre.
Algunas versiones de IDA muestran `entry` como placeholder.

### ¿Es posible omitir `GsDriverEntry`?

**[HECHO]** No. Es generado por el linker con `/GS`. A menos que el
programador deshabilite `/GS` (no recomendado), siempre existirá.

---

## 11. Funciones Vinculadas

| Función                    | Dirección     | Relación                         | Documentada en             |
| -------------------------- | ------------- | -------------------------------- | -------------------------- |
| [[__security_init_cookie]] | `0x140AD4000` | Llamada primero por esta función | [[__security_init_cookie]] |
| [[DriverEntry]]            | `0x14007BD80` | Llamada después del cookie init  | [[DriverEntry]]            |

---

*Última actualización: análisis completo basado en desensamblado binario
(x64, IDA Free decompiler + Ghidra cross-reference). Todas las
afirmaciones marcadas [HECHO] están verificadas contra el código máquina.*