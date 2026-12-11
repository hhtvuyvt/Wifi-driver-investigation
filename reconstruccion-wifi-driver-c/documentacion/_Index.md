---
tags: [project, index]
---

# Realtek WiFi Driver — Reconstrucción en C

Proyecto de reconstrucción de un driver WiFi Realtek
(desofuscado desde .sys) a código C funcional.

## Estructura del código

| Archivo                   | Función                 | Estado      | Doc                   |
| ------------------------- | ----------------------- | ----------- | --------------------- |
| `driver_entry.c`          | [[FxDriverEntryWorker]]         | ✅ Completo  | [[FxDriverEntryWorker]]       |
| `wdf_bind_class_table.c`  | [[WdfBindClassTable]]   | ✅ Completo  | [[WdfBindClassTable]] |
| `phase2_post_bind_init.c` | [[FxStubInitTypes]]     | ✅ Completo  | [[FxStubInitTypes]]   |
| `register_device.c`       | [[RealtekDriverMain]]   | ⬜ Pendiente | —                     |
| `cleanup.c`               | [[EvtDriverCleanup]]    | ⬜ Pendiente | —                     |
| `hooks.c`                 | [[Custom_DriverUnload]] | ⬜ Pendiente | —                     |
| `globals.c`               | Variables globales      | ✅           | [[_Glossary]]         |

## Tipos compartidos

Definidos en `src/include/wdf_types.h`:

- `WDF_BIND_INFO` (0x30) — [[WdfBindClassTable]]
- `WDF_CLASS_BIND_ENTRY` (0x50) — [[WdfBindClassTable]]
- `WDF_OBJECT_CONTEXT_TYPE_INFO` (0x28; usado por el bloque inalcanzable) — [[FxStubInitTypes]]
- `WDF_DRIVER_GLOBALS` — [[FxDriverEntryWorker]]

## Flujo de ejecución

[[FxDriverEntryWorker]] → [[WdfBindClassTable]] → [[FxStubInitTypes]] → 