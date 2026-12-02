// ================================================================
// wait_firmware.c — Implementación de WaitFirmwareResponse
// Loop de espera de respuesta del firmware
// ================================================================

#include "include/driver.h"

// Prototipos de funciones externas (stubs)
extern VOID SendFirmwareCommand(PVOID Context, ULONG Command, PVOID Param);
extern BOOLEAN CheckBufferNeeded(PVOID Adapter);
extern LONG GetHardwareLevel(PVOID Adapter);
extern PVOID GetBuffer(PVOID Adapter);
extern NTSTATUS InitBuffer(PVOID Adapter, PVOID Buffer, UCHAR Mode);
extern VOID FreeBuffer(PVOID Adapter, PVOID Buffer);
extern VOID PreFlush(PVOID Adapter, ULONG OperationId);
extern VOID RtFlushRxIndicateQueue(PVOID Adapter);
extern VOID PostFlush(PVOID Adapter, ULONG OperationId);
extern VOID PostProcess(PVOID Adapter);
extern VOID SetMode(PVOID Adapter, ULONG Mode);
extern VOID CleanupPostLoop(PVOID Adapter);
extern PVOID GetCurrentTimestamp(VOID);
extern VOID InitAdditional(PVOID Adapter);
extern VOID NotifyCompletion(PVOID Adapter, ULONG Arg1, ULONG Arg2, ULONG Arg3);

// ================================================================
// WaitFirmwareResponse (FUN_1400F7C84)
// Firma corregida: solo recibe el puntero al adaptador
// ================================================================

NTSTATUS WaitFirmwareResponse(_In_ PWIFI_ADAPTER Adapter)
{
    NTSTATUS status = STATUS_SUCCESS;
    ULONG counter = 0;
    PVOID commandContext = Adapter->CommandContext_0xE70;
    PWIFI_ADAPTER_SUB_648 sub648 = Adapter->SubContext_0x648;

    // ── Inicialización: Enviar comando 0x4D al firmware ─
    SendFirmwareCommand(
        (PUCHAR)commandContext + 0x777C20,  // Contexto específico
        0x4D,                                // Código de comando (77)
        (PUCHAR)commandContext + 0x1D);      // Parámetro

    MiniportNoop(Adapter);  // Stub_DevicePnP_CancelOidHandler

    // ── Cacheo de buffer (solo primera vez) ─────────────
    if ((ADAPTER_FLAGS_818454(Adapter) & 1) != 0 && CheckBufferNeeded(Adapter)) {
        if (Adapter->BufferCache_0x8A8 == NULL) {
            LONG level = GetHardwareLevel(Adapter);
            UCHAR mode = (level > 0) ? 3 : 2;

            PVOID buffer = GetBuffer(Adapter);
            Adapter->BufferCache_0x8A8 = buffer;

            if (buffer != NULL) {
                status = InitBuffer(Adapter, buffer, mode);
                if (status != STATUS_SUCCESS) {
                    FreeBuffer(Adapter, buffer);
                    if (ShouldLog(2)) LogSimple(GetLogContextPtr(), 0x1A, g_LogContext);
                }
                if (ShouldLog(4)) {
                    LogEventNoName(GetLogContextPtr(), 0x1B, g_LogContext,
                        *((PUCHAR)buffer + 1) & 0xF);
                }
            }
        }
        else {
            if (ShouldLog(4)) LogSimple(GetLogContextPtr(), 0x19, g_LogContext);
        }
    }

    // ── Loop de retry (hasta 10 iteraciones) ────────────
    do {
        if (ShouldLog(4)) LogEventNoName(GetLogContextPtr(), 0x1C, g_LogContext, counter);

        if (sub648->Flag_0x241E & 1) {
            // ── Camino C: Modo alternativo ──────────────────
            PreFlush(Adapter, 0x25A);
            RtFlushRxIndicateQueue(Adapter);
            PostFlush(Adapter, 0x25C);

            if (Adapter->VTable_0xB48 != NULL) {
                typedef NTSTATUS(*PFN_VTABLE_CALL)(PVOID, UCHAR);
                PFN_VTABLE_CALL vtableCall = (PFN_VTABLE_CALL)Adapter->VTable_0xB48;
                status = vtableCall(Adapter, ADAPTER_STATE_5B5A41(Adapter));
            }
            PostProcess(Adapter);
            Adapter->Flag_EEB = 0;
        }
        else {
            if ((ADAPTER_FLAGS_818454(Adapter) & 1) != 0) {
                // ── Camino B: Modo activo ───────────────────
                SetMode(Adapter, 0);
                Adapter->Flag_EEB = 1;

                LONG level = GetHardwareLevel(Adapter);
                if (level > 0) {
                    PreFlush(Adapter, 0x285);
                    RtFlushRxIndicateQueue(Adapter);

                    if (Adapter->VTable_0xB48 != NULL) {
                        typedef NTSTATUS(*PFN_VTABLE_CALL)(PVOID, UCHAR);
                        PFN_VTABLE_CALL vtableCall = (PFN_VTABLE_CALL)Adapter->VTable_0xB48;
                        status = vtableCall(Adapter, ADAPTER_STATE_5B5A41(Adapter));
                    }
                    PostProcess(Adapter);
                }
                else {
                    if (ShouldLog(4)) LogSimple(GetLogContextPtr(), 0x1D, g_LogContext);
                }
            }
            else {
                // ── Camino A: Modo normal ───────────────────
                PreFlush(Adapter, 0x29C);
                RtFlushRxIndicateQueue(Adapter);
                PostFlush(Adapter, 0x29E);

                if (Adapter->VTable_0xB48 != NULL) {
                    typedef NTSTATUS(*PFN_VTABLE_CALL)(PVOID, UCHAR);
                    PFN_VTABLE_CALL vtableCall = (PFN_VTABLE_CALL)Adapter->VTable_0xB48;
                    status = vtableCall(Adapter, ADAPTER_STATE_5B5A41(Adapter));
                }
                PostProcess(Adapter);
            }
        }
        counter++;
    } while (status != STATUS_SUCCESS && counter <= 9);

    // ── Post-loop ───────────────────────────────────────
    CleanupPostLoop(Adapter);
    ADAPTER_TIMESTAMP_817848(Adapter) = (ULONGLONG)GetCurrentTimestamp();
    InitAdditional(Adapter);

    if (ADAPTER_FLAGS_818454(Adapter) & 1) {
        NotifyCompletion(Adapter, 1, 0x4000000, 0);
    }

    return status;
}