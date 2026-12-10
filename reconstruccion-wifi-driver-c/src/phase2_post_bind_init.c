// FxStubInitTypes, dirección original: 0x14007BF30

#include "include/driver.h"

NTSTATUS FxStubInitTypes(VOID)
{
    ULONG_PTR startAddress;
    ULONG_PTR endAddress;

    startAddress = (ULONG_PTR)&g_Phase2TableBoundaries.Start[0];
    endAddress = (ULONG_PTR)&g_Phase2TableBoundaries.End;

    if (startAddress > endAddress) {
        return STATUS_INVALID_IMAGE_FORMAT;
    }

    return STATUS_SUCCESS;
}