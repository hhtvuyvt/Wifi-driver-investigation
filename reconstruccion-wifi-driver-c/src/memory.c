// ================================================================
// memory.c — Gestor de memoria rastreada NDIS y generación de Pool Tags
// ================================================================

#include "include/driver.h"

extern VOID WPP_SF_c(_In_ PVOID Context, _In_ USHORT Id, _In_ LPCGUID Guid, _In_ CHAR Value);

// ================================================================
// LookupNamedResource (FUN_140030b34)
// Construye un Pool Tag ASCII de 4 bytes: [FirstChar][LastChar][Len/10][Len%10]
// ================================================================
ULONG LookupNamedResource(_In_ PCSTR ResourceName)
{
    USHORT len = 0;
    UCHAR  firstChar = 0;
    UCHAR  lastChar = 0;
    UCHAR  tensDigit = '0';
    UCHAR  onesDigit = '0';

    if (ShouldLogVerbose() && (g_TraceProvider.KeywordMask & 0x02)) {
        LogNamedEvent(g_TraceProvider.ContextPtr, 0x0C, &g_EtwProviderGuid, ResourceName);
    }

    if (ResourceName != NULL && ResourceName[0] != '\0') {
        while (ResourceName[len] != '\0' && len < 0xFFFF) {
            len++;
        }

        firstChar = (UCHAR)ResourceName[0];
        lastChar = (UCHAR)ResourceName[len - 1];
        tensDigit = (UCHAR)('0' + ((len / 10) % 10));
        onesDigit = (UCHAR)('0' + (len % 10));
    }

    return ((ULONG)onesDigit << 24) |
        ((ULONG)tensDigit << 16) |
        ((ULONG)lastChar << 8) |
        ((ULONG)firstChar);
}

// ================================================================
// AllocateTrackedMemory
// Reserva memoria NDIS con prioridad normal y actualiza contadores globales
// Retorna: 0 (éxito) o 1 (fallo)
// ================================================================
ULONG AllocateTrackedMemory(
    _In_opt_ PWIFI_ADAPTER Adapter,
    _In_     ULONG         Tag,
    _Out_    PVOID* OutBuffer,
    _In_     SIZE_T        Size
)
{
    PVOID allocatedBuffer = NULL;

    UNREFERENCED_PARAMETER(Adapter);

    if (OutBuffer == NULL) {
        return 1;
    }

    if (ShouldLogVerbose() && (g_TraceProvider.KeywordMask & 0x02)) {
        WPP_SF_c(g_TraceProvider.ContextPtr, 0x58, &g_EtwProviderGuid, (CHAR)Tag);
    }

    allocatedBuffer = NdisAllocateMemoryWithTagPriority(
        NdisMiniportDriverHandle,
        (UINT)(Size & 0xFFFFFFFF),
        Tag,
        NormalPoolPriority
    );

    *OutBuffer = allocatedBuffer;

    if (allocatedBuffer != NULL) {
        g_AllocCount++;
        g_TotalAllocatedBytes += (Size & 0xFFFFFFFF);
        return 0;
    }

    return 1;
}

// ================================================================
// FreeTrackedMemory (FUN_140030ba4)
// Libera memoria NDIS y actualiza los contadores históricos de liberación
// ================================================================
VOID FreeTrackedMemory(
    _In_opt_ PVOID  Buffer,
    _In_     SIZE_T Size
)
{
    if (Buffer != NULL) {
        NdisFreeMemory(Buffer, (UINT)(Size & 0xFFFFFFFF), 0);
        g_FreeCount++;
        g_TotalFreedBytes += (Size & 0xFFFFFFFF);
    }
}
