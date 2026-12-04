#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "driver.h"

// Declaración del SUT (compilado desde src/driver_entry.c)
NTSTATUS DriverEntry(
    _In_ PDRIVER_OBJECT  DriverObject,
    _In_ PUNICODE_STRING RegistryPath
);

// ================================================================
// Globales requeridas por driver_entry.c
// ================================================================
UNICODE_STRING DestinationString;
WCHAR          RegistryPathBuffer[REGISTRY_PATH_BUF_SIZE];
PVOID          pWdfGlobals;
PVOID          g_DriverObject_Backup;
PDRIVER_UNLOAD g_Original_DriverUnload;
PVOID          g_Internal_Wifi_Callback;
PVOID          g_Internal_Wifi_Callback_Backup;
WDF_BIND_INFO  g_WdfBindInfo;

// Replica del layout interno de WDF_GLOBALS_CUSTOM en driver_entry.c
typedef struct _TEST_WDF_GLOBALS {
    UCHAR Unknown1[0x08];
    ULONG Flags;               // +0x08
    UCHAR Unknown2[0x24];
    UCHAR UseDriverUnloadHook; // +0x30
} TEST_WDF_GLOBALS;

C_ASSERT(FIELD_OFFSET(TEST_WDF_GLOBALS, Flags) == 0x08);
C_ASSERT(FIELD_OFFSET(TEST_WDF_GLOBALS, UseDriverUnloadHook) == 0x30);

// ================================================================
// Estado configurable de los Fakes / Mocks
// ================================================================
typedef struct _MOCK_STATE {
    NTSTATUS wdfBindStatus;
    NTSTATUS bindClassStatus;
    NTSTATUS stubInitStatus;
    NTSTATUS realtekMainStatus;

    int wdfBindCalls;
    int bindClassCalls;
    int stubInitCalls;
    int realtekMainCalls;
    int cleanupCalls;

    TEST_WDF_GLOBALS fakeWdfGlobals;
} MOCK_STATE;

static MOCK_STATE g_Mock;

static VOID DummyOriginalUnload(PDRIVER_OBJECT DriverObject) {
    UNREFERENCED_PARAMETER(DriverObject);
}

static VOID DummyWifiCallback(VOID) {}

static void ResetEnv(void) {
    memset(&g_Mock, 0, sizeof(g_Mock));
    memset(&DestinationString, 0, sizeof(DestinationString));
    memset(RegistryPathBuffer, 0, sizeof(RegistryPathBuffer));
    memset(&g_WdfBindInfo, 0, sizeof(g_WdfBindInfo));

    pWdfGlobals = NULL;
    g_DriverObject_Backup = NULL;
    g_Original_DriverUnload = NULL;
    g_Internal_Wifi_Callback = (PVOID)DummyWifiCallback;
    g_Internal_Wifi_Callback_Backup = NULL;

    g_Mock.wdfBindStatus = STATUS_SUCCESS;
    g_Mock.bindClassStatus = STATUS_SUCCESS;
    g_Mock.stubInitStatus = STATUS_SUCCESS;
    g_Mock.realtekMainStatus = STATUS_SUCCESS;
}

// ================================================================
// Implementaciones Fake de dependencias externas
// ================================================================
NTSTATUS WdfVersionBind(
    PDRIVER_OBJECT DriverObject,
    PUNICODE_STRING RegistryPath,
    PWDF_BIND_INFO BindInfo,
    PVOID* OutGlobals
) {
    UNREFERENCED_PARAMETER(DriverObject);
    UNREFERENCED_PARAMETER(RegistryPath);
    UNREFERENCED_PARAMETER(BindInfo);
    g_Mock.wdfBindCalls++;
    if (g_Mock.wdfBindStatus >= 0 && OutGlobals != NULL) {
        *OutGlobals = &g_Mock.fakeWdfGlobals;
    }
    return g_Mock.wdfBindStatus;
}

NTSTATUS WdfBindClassTable(PWDF_BIND_INFO BindInfo) {
    UNREFERENCED_PARAMETER(BindInfo);
    g_Mock.bindClassCalls++;
    return g_Mock.bindClassStatus;
}

NTSTATUS FxStubInitTypes(VOID) {
    g_Mock.stubInitCalls++;
    return g_Mock.stubInitStatus;
}

NTSTATUS RealtekDriverMain(PDRIVER_OBJECT DriverObject, PCUNICODE_STRING RegistryPath) {
    UNREFERENCED_PARAMETER(DriverObject);
    UNREFERENCED_PARAMETER(RegistryPath);
    g_Mock.realtekMainCalls++;
    return g_Mock.realtekMainStatus;
}

NTSTATUS EvtDriverCleanup_Or_Destructor(VOID) {
    g_Mock.cleanupCalls++;
    return STATUS_SUCCESS;
}

void Custom_Realtek_DriverUnload(PDRIVER_OBJECT DriverObject) {
    UNREFERENCED_PARAMETER(DriverObject);
}

// ================================================================
// Casos de prueba
// ================================================================
static void Test_WdfVersionBind_Failure_NoCleanup(void) {
    ResetEnv();
    DRIVER_OBJECT drv = { DummyOriginalUnload };
    WCHAR pathBuf[] = L"\\Registry\\Machine\\System\\Test";
    UNICODE_STRING regPath = {
        (USHORT)(sizeof(pathBuf) - sizeof(WCHAR)),
        (USHORT)sizeof(pathBuf),
        pathBuf
    };

    g_Mock.wdfBindStatus = STATUS_UNSUCCESSFUL;

    NTSTATUS st = DriverEntry(&drv, ®Path);

    assert(st == STATUS_UNSUCCESSFUL);
    assert(g_DriverObject_Backup == &drv);
    assert(DestinationString.MaximumLength == REGISTRY_PATH_BUF_SIZE);
    assert(DestinationString.Length == regPath.Length);
    assert(memcmp(DestinationString.Buffer, pathBuf, regPath.Length) == 0);
    assert(g_Mock.wdfBindCalls == 1);
    assert(g_Mock.bindClassCalls == 0);
    assert(g_Mock.stubInitCalls == 0);
    assert(g_Mock.realtekMainCalls == 0);
    assert(g_Mock.cleanupCalls == 0);
    printf("[PASS] Test_WdfVersionBind_Failure_NoCleanup\n");
}

static void Test_InitChain_Rollbacks(void) {
    DRIVER_OBJECT drv = { DummyOriginalUnload };
    UNICODE_STRING regPath = { 0, 0, NULL };

    // 1. Fallo en WdfBindClassTable
    ResetEnv();
    g_Mock.bindClassStatus = STATUS_INSUFFICIENT_RESOURCES;
    assert(DriverEntry(&drv, ®Path) == STATUS_INSUFFICIENT_RESOURCES);
    assert(g_Mock.bindClassCalls == 1);
    assert(g_Mock.stubInitCalls == 0);
    assert(g_Mock.realtekMainCalls == 0);
    assert(g_Mock.cleanupCalls == 1);

    // 2. Fallo en FxStubInitTypes
    ResetEnv();
    g_Mock.stubInitStatus = STATUS_INVALID_PARAMETER;
    assert(DriverEntry(&drv, ®Path) == STATUS_INVALID_PARAMETER);
    assert(g_Mock.bindClassCalls == 1);
    assert(g_Mock.stubInitCalls == 1);
    assert(g_Mock.realtekMainCalls == 0);
    assert(g_Mock.cleanupCalls == 1);

    // 3. Fallo en RealtekDriverMain
    ResetEnv();
    g_Mock.realtekMainStatus = STATUS_UNSUCCESSFUL;
    assert(DriverEntry(&drv, ®Path) == STATUS_UNSUCCESSFUL);
    assert(g_Mock.bindClassCalls == 1);
    assert(g_Mock.stubInitCalls == 1);
    assert(g_Mock.realtekMainCalls == 1);
    assert(g_Mock.cleanupCalls == 1);
    assert(drv.DriverUnload == DummyOriginalUnload);

    printf("[PASS] Test_InitChain_Rollbacks\n");
}

static void Test_HookA_OverridesUnload_AndHasPriorityOverHookB(void) {
    ResetEnv();
    DRIVER_OBJECT drv = { DummyOriginalUnload };
    UNICODE_STRING regPath = { 0, 0, NULL };

    // Activamos ambos flags para comprobar que Hook A tiene prioridad
    g_Mock.fakeWdfGlobals.UseDriverUnloadHook = 1;
    g_Mock.fakeWdfGlobals.Flags = 0x2;

    NTSTATUS st = DriverEntry(&drv, ®Path);

    assert(st == STATUS_SUCCESS);
    assert(g_Mock.cleanupCalls == 0);
    assert(g_Original_DriverUnload == DummyOriginalUnload);
    assert(drv.DriverUnload == Custom_Realtek_DriverUnload);
    assert(g_Internal_Wifi_Callback == (PVOID)DummyWifiCallback);
    assert(g_Internal_Wifi_Callback_Backup == NULL);
    printf("[PASS] Test_HookA_OverridesUnload_AndHasPriorityOverHookB\n");
}

static void Test_HookA_WhenOriginalUnloadIsNull(void) {
    ResetEnv();
    DRIVER_OBJECT drv = { NULL };
    UNICODE_STRING regPath = { 0, 0, NULL };
    g_Mock.fakeWdfGlobals.UseDriverUnloadHook = 1;

    NTSTATUS st = DriverEntry(&drv, ®Path);

    assert(st == STATUS_SUCCESS);
    assert(g_Original_DriverUnload == NULL);
    assert(drv.DriverUnload == Custom_Realtek_DriverUnload);
    printf("[PASS] Test_HookA_WhenOriginalUnloadIsNull\n");
}

static void Test_HookB_OverridesInternalCallback(void) {
    ResetEnv();
    DRIVER_OBJECT drv = { DummyOriginalUnload };
    UNICODE_STRING regPath = { 0, 0, NULL };

    g_Mock.fakeWdfGlobals.UseDriverUnloadHook = 0;
    g_Mock.fakeWdfGlobals.Flags = 0x2;

    NTSTATUS st = DriverEntry(&drv, ®Path);

    assert(st == STATUS_SUCCESS);
    assert(drv.DriverUnload == DummyOriginalUnload);
    assert(g_Original_DriverUnload == NULL);
    assert(g_Internal_Wifi_Callback_Backup == (PVOID)DummyWifiCallback);
    assert(g_Internal_Wifi_Callback == (PVOID)EvtDriverCleanup_Or_Destructor);
    printf("[PASS] Test_HookB_OverridesInternalCallback\n");
}

static void Test_NoHooks_LeavesCallbacksIntact(void) {
    ResetEnv();
    DRIVER_OBJECT drv = { DummyOriginalUnload };
    UNICODE_STRING regPath = { 0, 0, NULL };

    g_Mock.fakeWdfGlobals.UseDriverUnloadHook = 0;
    g_Mock.fakeWdfGlobals.Flags = 0x0;

    NTSTATUS st = DriverEntry(&drv, ®Path);

    assert(st == STATUS_SUCCESS);
    assert(drv.DriverUnload == DummyOriginalUnload);
    assert(g_Original_DriverUnload == NULL);
    assert(g_Internal_Wifi_Callback == (PVOID)DummyWifiCallback);
    assert(g_Internal_Wifi_Callback_Backup == NULL);
    printf("[PASS] Test_NoHooks_LeavesCallbacksIntact\n");
}

int main(void) {
    Test_WdfVersionBind_Failure_NoCleanup();
    Test_InitChain_Rollbacks();
    Test_HookA_OverridesUnload_AndHasPriorityOverHookB();
    Test_HookA_WhenOriginalUnloadIsNull();
    Test_HookB_OverridesInternalCallback();
    Test_NoHooks_LeavesCallbacksIntact();
    printf("\nTodos los tests de driver_entry pasaron.\n");
    return 0;
}