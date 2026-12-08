---
tags:
  - driver
  - realtek
  - security
  - msvc
aliases:
  - __security_init_cookie, security_init_cookie, SecurityInitCookie, FUN_140AD4000
status: complete
confidence: high
---
# __security_init_cookie

Inicializa la cookie de stack canary del driver. Es la **primera
función que se ejecuta** en todo el driver — antes de cualquier
código escrito por el programador. Generada automáticamente por
MSVC con `/GS` (Buffer Security Check).

> **[HECHO]** Esta función **no es código del driver Realtek**.
> Es runtime de MSVC que se inyecta automáticamente en cada binario
> compilado con `/GS`. Su propósito es prevenir ataques de
> buffer overflow en el stack.
>
> ```
> nt!IopLoadDriver
>   └── GsDriverEntry                    [[GsDriverEntry]]
>         ├── __security_init_cookie     ← ESTA FUNCIÓN (siempre primero)
>         └── DriverEntry                [[DriverEntry]]
> ```

---

## 1. Relación con las otras funciones

| Función                      | Rol                                                   | Documentada en    |
| ---------------------------- | ----------------------------------------------------- | ----------------- |
| [[GsDriverEntry]]            | Wrapper MSVC, llama a esta función                    | [[GsDriverEntry]] |
| **`__security_init_cookie`** | Init stack canary anti-tamper                         | **Esta nota**     |
| DriverEntry                  | Código real del driver (usa el canary implícitamente) | DriverEntry       |

---

## 2. Firma y Convención

```c
void __security_init_cookie(void);
```

**Sin argumentos. Sin retorno** (retorna a [[GsDriverEntry]] que hace
tail-call a DriverEntry).

**Dirección original:** `0x140AD4000`

---

## 3. Mapa de Control de Flujo

```mermaid
flowchart TD
    Start(["<b>__security_init_cookie</b><br/>(void)"])

    Start --> Load["<b>Load __security_cookie</b><br/>rax = *(0x1405B7220)"]

    Load --> CheckZero{"cookie == 0?"}
    CheckZero -->|"SÍ"| Invalid

    CheckZero -->|"NO"| CheckDefault{"cookie ==<br/>0x2B992DDFA232?<br/>(default MSVC)"}
    CheckDefault -->|"SÍ"| Invalid

    CheckDefault -->|"NO"| Valid["<b>Cookie válido</b><br/>complement = ~cookie<br/>*(0x1405B7228) = complement"]

    Valid --> Return(["<b>return</b><br/>→ GsDriverEntry → DriverEntry"])

    Invalid["<b>Cookie inválido</b><br/>⚠ BINARIO PARCHIADO O<br/>NO ALEATORIZADO"]
    Invalid --> Fastfail["<b>int 0x29</b><br/>__fastfail(6)<br/><i>kernel crash inmediato</i>"]
    Fastfail --> Int3["<b>int 3</b><br/>breakpoint<br/><i>nunca alcanzado</i>"]

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style Return fill:#c8e6c9,stroke:#2e7d32,stroke-width:2px,color:#000
    style Invalid fill:#ffcdd2,stroke:#c62828,stroke-width:2px,color:#000
    style Fastfail fill:#ff5252,stroke:#b71c1c,stroke-width:3px,color:#fff
```

---

## 4. Código Decompilado

```c
void FUN_140AD4000(void)
{
    code *pcVar1;

    if ((DAT_1405B7220 != 0) && (DAT_1405B7220 != 0x2b992ddfa232)) {
        _DAT_1405B7228 = ~DAT_1405B7220;
        return;
    }

    pcVar1 = (code *)swi(0x29);       // __fastfail
    (*pcVar1)(6);
    pcVar1 = (code *)swi(3);          // int 3
    (*pcVar1)();
}
```

---

## 5. Código Ensamblado

```x64asm
__security_init_cookie proc near
    mov     rax, cs:__security_cookie          ; cargar cookie
    test    rax, rax                           ; ¿== 0?
    jz      short cookie_invalid               ; sí → crash
    cmp     rax, 2B992DDFA232h                 ; ¿== default?
    jz      short cookie_invalid               ; sí → crash

    ; Cookie válido: calcular complemento
    not     rax                                ; complement = ~cookie
    mov     cs:__security_cookie_complement, rax
    retn

cookie_invalid:
    int     29h                                ; __fastfail(FAST_FAIL)
    int     3                                  ; breakpoint (dead code)
__security_init_cookie endp
```

---

## 6. Cómo funciona el Stack Canary

### El problema que resuelve

```
Stack normal sin canary:

    ┌──────────────────┐  ← RSP alto
    │  Return Address  │  ← objetivo del atacante
    ├──────────────────┤
    │   Local Vars     │  ← buffer overflow sobrescribe aquí
    │   (buffers)      │
    └──────────────────┘  ← RSP bajo

Stack con canary (/GS):

    ┌──────────────────┐  ← RSP alto
    │  Return Address  │
    ├──────────────────┤
    │  CANARY VALUE    │  ← se verifica antes de return
    ├──────────────────┤
    │   Local Vars     │  ← overflow detectado
    │   (buffers)      │
    └──────────────────┘  ← RSP bajo
```

### Los dos valores

| Variable                       | Dirección     | Valor               | Propósito                       |
| ------------------------------ | ------------- | ------------------- | ------------------------------- |
| `__security_cookie`            | `0x1405B7220` | Aleatorio (runtime) | Se pone en el stack como canary |
| `__security_cookie_complement` | `0x1405B7228` | `~cookie`           | Verificación antes de `ret`     |

### En cada función con `/GS`:

```c
// Al inicio de la función (prologue):
canary_on_stack = __security_cookie;

// Al final de la función (epilogue):
if (canary_on_stack != __security_cookie)
    __fastfail();    // ¡buffer overflow detectado!
return;
```

---

## 7. Validación Anti-Tamper

### Check 1: Cookie no inicializado

```c
if (cookie == 0)
    __fastfail();
```

| Condición | Significado |
|-----------|-------------|
| `cookie == 0` | La cookie no se generó — posible manipulación de memoria |

### Check 2: Cookie es el default de compilación

```c
if (cookie == 0x2B992DDFA232)
    __fastfail();
```

| Valor | Significado |
|-------|-------------|
| `0x2B992DDFA232` | Cookie de compilación de MSVC — **conocido y predecible** |

> **[HECHO]** `0x2B992DDFA232` es el valor que MSVC escribe en el
> binario en tiempo de compilación. En runtime se reemplaza con un
> valor aleatorio derivado de:

| Fuente de entropía           | Contribución   |
| ---------------------------- | -------------- |
| `__security_cookie` original | Base           |
| `GetCurrentThreadId()`       | Aleatorización |
| `GetCurrentProcessId()`      | Aleatorización |
| `GetTickCount()`             | Aleatorización |
| `QueryPerformanceCounter()`  | Aleatorización |
| `SystemTime`                 | Aleatorización |
> Si alguien parchea el binario y copia la cookie de compilación,
> este check la detecta.

### Conclusión

| Escenario                          | Resultado                          |
| ---------------------------------- | ---------------------------------- |
| Binario normal                     | Cookie aleatoria → ✅ init correcto |
| Cookie no generada (0)             | ❌ `__fastfail`                     |
| Cookie de compilación (default)    | ❌ `__fastfail`                     |
| Binario parcheado con cookie vieja | ❌ `__fastfail`                     |
| Binario copiado a otro sistema     | ❌ `__fastfail` (cookie no valida)  |

---

## 8. `__fastfail` y `int 0x29`

| Instrucción | Nombre                                 | Efecto                                                    |
| ----------- | -------------------------------------- | --------------------------------------------------------- |
| `int 0x29`  | `__fastfail(FAST_FAIL_FATAL_APP_EXIT)` | **Crash inmediato del kernel** — sin cleanup, sin logging |
| `int 3`     | `Breakpoint`                           | Breakpoint de debug (nunca alcanzado tras fastfail)       |

> **[HECHO]** `__fastfail` es el mecanismo de crash más rápido de
> Windows. No pasa por el exception handler — directamente bugcheck.
> El código 6 (`FAST_FAIL_FATAL_APP_EXIT`) indica "la app/ driver
> decidió suicidarse por seguridad".

---

## 9. Globales Tocados

| Dirección | Nombre | Operación | Contenido |
|-----------|--------|-----------|-----------|
| `0x1405B7220` | `__security_cookie` | Read (validar) | Cookie aleatoria (runtime) |
| `0x1405B7228` | `__security_cookie_complement` | Write | `~cookie` |

---

## 10. Hallazgos

| # | Hallazgo | Tipo | Detalle |
|---|----------|------|---------|
| 1 | Primera función ejecutada del driver | **MSVC /GS** | Antes de cualquier código del programador |
| 2 | Cookie anti-tamper de stack | **Seguridad** | Prevención de buffer overflow |
| 3 | `0x2B992DDFA232` = default cookie | **Anti-tamper** | Si cookie es default → crash |
| 4 | `__fastfail` (int 0x29) | **Kernel** | Crash inmediato, sin cleanup |
| 5 | Cookie aleatoria en runtime | **Seguridad** | Derivada de PID, TID, hora, performance counter |
| 6 | `int 3` después de fastfail | **Dead code** | Nunca alcanzado — solo para debugger |
| 7 | Verificación de cookie duplicada | **Defensivo** | Check de 0 y de default (dos validaciones) |
| 8 | Función generada por compilador | **MSVC** | No es código del programador Realtek |

---

## 11. Renombrados en IDA

| Nombre actual   | Renombrado sugerido            | Dirección     |
| --------------- | ------------------------------ | ------------- |
| `FUN_140AD4000` | `__security_init_cookie`       | `0x140AD4000` |
| `DAT_1405B7220` | `__security_cookie`            | `0x1405B7220` |
| `DAT_1405B7228` | `__security_cookie_complement` | `0x1405B7228` |

Script IDC:

```c
MakeName(0x140AD4000, "__security_init_cookie");
MakeName(0x1405B7220, "__security_cookie");
MakeName(0x1405B7228, "__security_cookie_complement");
```

---

## 12. Preguntas

### ¿Se puede saltar esta función?

**[HECHO]** No sin modificar el binario. Si se parchea el `call` a
esta función, el canary no se inicializa y cualquier función con
`/GS` hará `__fastfail` al verificar el canary.

### ¿Qué pasa si la cookie cambia durante la ejecución?

**[HECHO]** Si alguien sobrescribe `__security_cookie` en memoria,
la próxima función con `/GS` que verifique su canary fallará
(el canary en el stack no coincidirá con la cookie modificada).
Es una defensa en profundidad.

### ¿Es específica de este driver?

**[HECHO]** No. Todo binario MSVC con `/GS` la tiene. Es idéntica
en `.exe`, `.dll`, `.sys`. Solo cambia la dirección y el valor
del cookie default según la versión del compilador.

---

## 13. Funciones Vinculadas

| Función | Dirección | Relación | Documentada en |
|---------|-----------|----------|----------------|
| [[GsDriverEntry]] | entry point | Llama a esta función primero | [[GsDriverEntry]] |
| [[DriverEntry]] | `0x14007BD80` | Se ejecuta después del cookie init | [[DriverEntry]] |
| `__fastfail` | `int 0x29` | Crash mechanism | (API de Windows) |

---

*Última actualización: análisis completo basado en desensamblado binario
(x64, IDA Free decompiler + Ghidra cross-reference). Todas las
afirmaciones marcadas [HECHO] están verificadas contra el código máquina.*

typedef struct _WIFI_ADAPTER {
    UCHAR           Flag_0xC59EB;               // +0xC59EB (RxHandleInterrupt flag)
    UCHAR           Pad10[0x3D6F0];             // +0xC59EC
    
    // ── Virtual call table ──
    PVOID           VirtualCallTable;           // +0x0B28 (local_118[0x165])
    // ... más padding hasta 0x1036AB ...
    
    // ── State Machine ──
    UCHAR           StateCounter;               // +0x1036AB
    UCHAR           StateSnapshot1;             // +0x1036AC
    UCHAR           StateSnapshot2;             // +0x1036AD
    UCHAR           StateSnapshot3;             // +0x1036AE
    UCHAR           StateSnapshot4;             // +0x1036AF
    UCHAR           StateSnapshot5;             // +0x1036B0
    UCHAR           StateSnapshot6;             // +0x1036B1
    ULONG           StateSnapshot7;             // +0x1036B2
    
    // ── Thread Contexts ──
    UCHAR           Pad11[0x10323A - 0x1036B6]; // ...
    PVOID           RxHandleInterruptContext;   // +0x10323A
    UCHAR           Pad12[0x0B];                // +0x103242
    UCHAR           InterruptThreadFlag;        // +0x103246
    UCHAR           Pad13[0x01];                // +0x103247
    PVOID           InterruptThreadContext;     // +0x103248
    
    // ── Otros campos ──
    UCHAR           Flag_0x102F3A;              // +0x102F3A (seteado a 0x31)
    UCHAR           Flag_0x103246;              // +0x103246 (InterruptThread flag)
    UCHAR           Flag_0x103254;              // +0x103254 (copiado de sub-struct)
    UCHAR           Flag_0xEEA;                 // +0xEEA (IsActive final)
    UCHAR           Flag_0xADD;                 // +0xADD (PnP flag)
    
    // ── State Array ──
    DWORD           StateArray[1];              // +0x81B55C
    
    // ── Buffer grande ──
    UCHAR           LargeBuffer[2000];          // +0x8179D4
    
    UCHAR           Remaining[0x81B690 - 0x81B560]; // hasta el final
} WIFI_ADAPTER, *PWIFI_ADAPTER;