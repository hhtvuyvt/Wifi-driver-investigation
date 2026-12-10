// ================================================================
// wait_firmware.c — Implementación de WaitFirmwareResponse (FUN_1400F7C84)
// Loop de espera y verificación de respuesta del firmware RTL8822C
// ================================================================

#include "include/driver.h"

// Prototipos de subrutinas internas de Realtek
extern VOID     FUN_1403DA3F8(PVOID CommandContext, ULONG CommandId, PVOID Param);
extern BOOLEAN  FUN_1401DA590(PWIFI_ADAPTER Adapter);
extern INT      FUN_140103974(PWIFI_ADAPTER Adapter);
extern PVOID    FUN_1401DA720(PWIFI_ADAPTER Adapter);
extern NTSTATUS FUN_1401DA400(PWIFI_ADAPTER Adapter, PVOID Buffer, UCHAR Mode);
extern VOID     FUN_1401DA868(PWIFI_ADAPTER Adapter, PVOID Buffer);

extern VOID     AcquireDriverLock(PWIFI_ADAPTER Adapter, ULONG LockType, PCSTR FileName, ULONG Line);
extern VOID     ReleaseDriverLock(PWIFI_ADAPTER Adapter, ULONG LockType, PCSTR FileName, ULONG Line);
extern VOID     RtFlushRxIndicateQueue(PWIFI_ADAPTER Adapter);

extern VOID     FUN_1400CB590(PWIFI_ADAPTER Adapter);
extern VOID     FUN_1400BA2DC(PWIFI_ADAPTER Adapter, UCHAR Mode);
extern VOID     FUN_140199CD4(PWIFI_ADAPTER Adapter);
extern ULONGLONG FUN_140030CD4(VOID);
extern VOID     FUN_140188AE4(PWIFI_ADAPTER Adapter);
extern VOID     FUN_14011AE48(PWIFI_ADAPTER Adapter, UCHAR Arg1, ULONG FlagMask, ULONG LineTag);

// Nombre de archivo original en .rdata (0x14048cd00) para rastreo de locks
static const CHAR g_FwFileTag[] = "hal_fw.c";

// ================================================================
// WaitFirmwareResponse (FUN_1400F7C84)
// ================================================================
NTSTATUS WaitFirmwareResponse(
    _In_ PWIFI_ADAPTER Adapter
)
{
    NTSTATUS status = STATUS_SUCCESS;
    UCHAR counter = 0;
    ULONG lineTag = 0;

    PVOID commandContext = Adapter->CommandContext_0xE70;
    PWIFI_ADAPTER_SUB_648 sub648 = Adapter->HalData;

    // 1. Enviar comando H2C 0x4D al microcontrolador del firmware
    FUN_1403DA3F8(
        (PUCHAR)commandContext + 0x777C20,
        0x4D,
        (PUCHAR)commandContext + 0x1D
    );
    Stub_DevicePnP_CancelOidHandler();

    // 2. Cacheo inicial del búfer de firmware (si bit 0 de 0x818454 está activo)
    if ((*(PULONG)((PUCHAR)Adapter + 0x818454) & 1) != 0 && FUN_1401DA590(Adapter) == TRUE) {
        if (Adapter->BufferCache_0x8A8 == NULL) {
            INT hwLevel = FUN_140103974(Adapter);
            UCHAR mode = (hwLevel > 0) ? 3 : 2;

            PUCHAR fwBuffer = (PUCHAR)FUN_1401DA720(Adapter);
            Adapter->BufferCache_0x8A8 = fwBuffer;

            if (fwBuffer != NULL) {
                NTSTATUS bufStatus = FUN_1401DA400(Adapter, fwBuffer, mode);
                if (bufStatus != STATUS_SUCCESS) {
                    FUN_1401DA868(Adapter, Adapter->BufferCache_0x8A8);
                    if (ShouldLog(3)) {
                        LogSimple(GetLogContextPtr(), 0x1A, g_LogContext);
                    }
                }
                if (ShouldLog(4)) {
                    ULONG fwSubType = (*(PUCHAR)Adapter->BufferCache_0x8A8 + 1) & 0x0F;
                    LogEventNoName(GetLogContextPtr(), 0x1B, g_LogContext, fwSubType);
                }
            }
        }
        else if (ShouldLog(3)) {
            LogSimple(GetLogContextPtr(), 0x19, g_LogContext);
        }
    }

    // 3. Bucle de sondeo (hasta 10 intentos: counter de 0 a 9)
    do {
        if (ShouldLog(4)) {
            LogEventNoName(GetLogContextPtr(), 0x1C, g_LogContext, counter);
        }

        if ((*(PUCHAR)((PUCHAR)sub648 + 0x241E) & 1) != 0) {
            // ── Camino C: Modo alternativo ──────────────────────
            AcquireDriverLock(Adapter, 2, g_FwFileTag, 0x25A);
            RtFlushRxIndicateQueue(Adapter);
            lineTag = 0x25C;
            goto CheckAndReleaseLock;
        }
        else if ((*(PULONG)((PUCHAR)Adapter + 0x818454) & 1) != 0) {
            // ── Camino B: Modo activo de carga de firmware ──────
            FUN_1400BA2DC(Adapter, 0);
            *((PUCHAR)Adapter + 0xEEB) = 1;

            INT hwLevel = FUN_140103974(Adapter);
            if (hwLevel > 0) {
                AcquireDriverLock(Adapter, 2, g_FwFileTag, 0x285);
                RtFlushRxIndicateQueue(Adapter);
                lineTag = 0x287;
                goto CheckAndReleaseLock;
            }
            else if (ShouldLog(4)) {
                LogSimple(GetLogContextPtr(), 0x1D, g_LogContext);
            }
        }
        else {
            // ── Camino A: Modo normal ───────────────────────────
            AcquireDriverLock(Adapter, 2, g_FwFileTag, 0x29C);
            RtFlushRxIndicateQueue(Adapter);
            lineTag = 0x29E;
            ReleaseDriverLock(Adapter, 2, g_FwFileTag, lineTag);

            if (Adapter->VTable_0xB48 != NULL) {
                typedef NTSTATUS(*PFN_CHECK_FW_STATUS)(PWIFI_ADAPTER, UCHAR);
                PFN_CHECK_FW_STATUS checkFwStatus = (PFN_CHECK_FW_STATUS)Adapter->VTable_0xB48;
                status = checkFwStatus(Adapter, *((PUCHAR)Adapter + 0x5B5A41));
            }
            FUN_1400CB590(Adapter);
            goto PostIterationReset;
        }

        goto NextIteration;

    CheckAndReleaseLock:
        ReleaseDriverLock(Adapter, 2, g_FwFileTag, lineTag);
        if (Adapter->VTable_0xB48 != NULL) {
            typedef NTSTATUS(*PFN_CHECK_FW_STATUS)(PWIFI_ADAPTER, UCHAR);
            PFN_CHECK_FW_STATUS checkFwStatus = (PFN_CHECK_FW_STATUS)Adapter->VTable_0xB48;
            status = checkFwStatus(Adapter, *((PUCHAR)Adapter + 0x5B5A41));
        }
        FUN_1400CB590(Adapter);
        *((PUCHAR)Adapter + 0xEEB) = 0;

    PostIterationReset:
        FUN_1400BA2DC(Adapter, 1);
        *((PUCHAR)Adapter + 0xC0F1) = 0;

    NextIteration:
        if (status == STATUS_SUCCESS) {
            break;
        }
        counter++;
    } while (counter <= 9);

    // 4. Post-bucle: Limpieza, registro de timestamp y notificación
    FUN_140199CD4(Adapter);
    *(PULONGLONG)((PUCHAR)Adapter + 0x817848) = FUN_140030CD4();
    FUN_140188AE4(Adapter);

    if ((*(PULONG)((PUCHAR)Adapter + 0x818454) & 1) != 0) {
        FUN_14011AE48(Adapter, 1, 0x4000000, lineTag);
    }

    return status;
}
