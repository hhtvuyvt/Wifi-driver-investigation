# WdfVersionUnbindClass

Función shim (adaptador) que reordena los argumentos para invocar la lógica principal de desvinculación de una clase WDF específica. Actúa como el punto de entrada estándar cuando no hay una función de `CustomUnbindFn` definida.

> **[HECHO]** Es un thunk de reordenamiento de argumentos. No contiene lógica propia, solo prepara la pila/registros para `sub_140004AA0`.

---

## 1. Firma y Convención

```c
NTSTATUS __fastcall WdfVersionUnbindClass(
    PWDF_BIND_INFO BindInfo,    // rcx → a1 (No usado directamente aquí)
    PVOID          pWdfGlobals, // rdx → a2
    PVOID          ClassEntry   // r8  → a3 (Puntero a WDF_CLASS_BIND_ENTRY)
);
```

**Retorna:** `NTSTATUS` (Delegado a `sub_140004AA0`).
**Convención:** `__fastcall` x64.
**Llamado por:** [[PreUnbind_Cleanup]].

---

## 2. Mapa de Control de Flujo

```mermaid
flowchart TD
    Start(["<b>WdfVersionUnbindClass</b><br/>(BindInfo, pWdfGlobals, ClassEntry)"])
    Start --> Reorder["Reordenar argumentos:<br/>arg1 = ClassEntry<br/>arg2 = pWdfGlobals<br/>arg3 = pWdfGlobals"]
    Reorder --> CallCore["Llamar a sub_140004AA0"]
    CallCore --> Return["Retornar resultado"]

    style Start fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#000
    style CallCore fill:#fff9c4,stroke:#f9a825,stroke-width:2px,color:#000
```

---

## 3. Bloques de Código

```c
__int64 __fastcall WdfVersionUnbindClass(__int64 BindInfo, __int64 pWdfGlobals, __int64 ClassEntry)
{
  // Reordena: pasa ClassEntry como primer argumento, y pWdfGlobals como segundo y tercero
  return sub_140004AA0(ClassEntry, pWdfGlobals, pWdfGlobals);
}
```

---

## 4. Funciones Vinculadas (Regla de Oro)

### Llamada por (Caller directo)
| Función               | Dirección       | Relación                                          | Documentada en        |
| --------------------- | --------------- | ------------------------------------------------- | --------------------- |
| [[PreUnbind_Cleanup]] | `sub_14007C040` | Llamada como fallback si `CustomUnbindFn` es NULL | [[PreUnbind_Cleanup]] |

### Llama a (Callee directo)
| Función | Dirección | Relación | Documentada en |
|---------|-----------|----------|----------------|
| [[sub_140004AA0]] | `sub_140004AA0` | Lógica principal de desvinculación de la clase | [[sub_140004AA0]] |
