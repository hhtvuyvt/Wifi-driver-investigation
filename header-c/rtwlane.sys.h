typedef unsigned char undefined;

typedef unsigned char bool;
typedef unsigned char byte;
typedef unsigned int dword;
typedef unsigned long long GUID;
typedef pointer32 ImageBaseOffset32;

typedef long long longlong;
typedef unsigned long long qword;
typedef unsigned char uchar;
typedef unsigned int uint;
typedef unsigned long ulong;
typedef unsigned long long ulonglong;
typedef unsigned char undefined1;
typedef unsigned short undefined2;
typedef unsigned int undefined4;
typedef unsigned long long undefined5;
typedef unsigned long long undefined6;
typedef unsigned long long undefined8;
typedef unsigned short ushort;
typedef unsigned short wchar16;
typedef short wchar_t;
typedef unsigned short word;
typedef enum $0FC989869F227A36D749990E523E5F04 {
} $0FC989869F227A36D749990E523E5F04;

typedef enum $1E0CD456A045F170DB9AE34035C8F954 {
} $1E0CD456A045F170DB9AE34035C8F954;

typedef enum $2A8472B1E6C2A8931738C92032F03B5A {
} $2A8472B1E6C2A8931738C92032F03B5A;

typedef struct $2F642FF65A2C0B5567E803A6696CABCC
    $2F642FF65A2C0B5567E803A6696CABCC,
    *P$2F642FF65A2C0B5567E803A6696CABCC;

struct $2F642FF65A2C0B5567E803A6696CABCC {};

typedef enum $CD1AEEBAB641DEC86F01C12702A854EA {
} $CD1AEEBAB641DEC86F01C12702A854EA;

typedef union __m512 __m512, *P__m512;

union __m512 {
  float m512_f32[16];
};

typedef union __m512d __m512d, *P__m512d;

union __m512d {
  double m512d_f64[8];
};

typedef union __m512i __m512i, *P__m512i;

union __m512i {
  char m512i_i8[64];
  short m512i_i16[32];
  int m512i_i32[16];
  longlong m512i_i64[8];
  uchar m512i_u8[64];
  ushort m512i_u16[32];
  uint m512i_u32[16];
  ulonglong m512i_u64[8];
};

typedef struct _ACCESS_STATE _ACCESS_STATE, *P_ACCESS_STATE;

typedef struct _LUID _LUID, *P_LUID;

typedef struct _LUID LUID;

typedef uchar BOOLEAN;

typedef uint ULONG;

typedef uint DWORD;

typedef DWORD ACCESS_MASK;

typedef struct _SECURITY_SUBJECT_CONTEXT _SECURITY_SUBJECT_CONTEXT,
    *P_SECURITY_SUBJECT_CONTEXT;

typedef struct _SECURITY_SUBJECT_CONTEXT SECURITY_SUBJECT_CONTEXT;

typedef void *PVOID;

typedef PVOID PSECURITY_DESCRIPTOR;

typedef union _union_404 _union_404, *P_union_404;

typedef struct UNICODE_STRING UNICODE_STRING, *PUNICODE_STRING;

typedef int LONG;

typedef PVOID PACCESS_TOKEN;

typedef enum _SECURITY_IMPERSONATION_LEVEL {
  SecurityAnonymous = 0,
  SecurityIdentification = 1,
  SecurityImpersonation = 2,
  SecurityDelegation = 3
} _SECURITY_IMPERSONATION_LEVEL;

typedef enum _SECURITY_IMPERSONATION_LEVEL SECURITY_IMPERSONATION_LEVEL;

typedef struct _INITIAL_PRIVILEGE_SET _INITIAL_PRIVILEGE_SET,
    *P_INITIAL_PRIVILEGE_SET;

typedef struct _INITIAL_PRIVILEGE_SET INITIAL_PRIVILEGE_SET;

typedef struct _PRIVILEGE_SET _PRIVILEGE_SET, *P_PRIVILEGE_SET;

typedef struct _PRIVILEGE_SET PRIVILEGE_SET;

typedef struct _LUID_AND_ATTRIBUTES _LUID_AND_ATTRIBUTES,
    *P_LUID_AND_ATTRIBUTES;

typedef struct _LUID_AND_ATTRIBUTES LUID_AND_ATTRIBUTES;

struct _SECURITY_SUBJECT_CONTEXT {
  PACCESS_TOKEN ClientToken;
  SECURITY_IMPERSONATION_LEVEL ImpersonationLevel;
  PACCESS_TOKEN PrimaryToken;
  PVOID ProcessAuditId;
};

struct UNICODE_STRING {
  ushort Length;
  ushort MaximumLength;
  wchar_t *Buffer;
};

struct _LUID {
  DWORD LowPart;
  LONG HighPart;
};

struct _LUID_AND_ATTRIBUTES {
  LUID Luid;
  DWORD Attributes;
};

struct _PRIVILEGE_SET {
  DWORD PrivilegeCount;
  DWORD Control;
  LUID_AND_ATTRIBUTES Privilege[1];
};

struct _INITIAL_PRIVILEGE_SET {
  ULONG PrivilegeCount;
  ULONG Control;
  LUID_AND_ATTRIBUTES Privilege[3];
};

union _union_404 {
  INITIAL_PRIVILEGE_SET InitialPrivilegeSet;
  PRIVILEGE_SET PrivilegeSet;
};

struct _ACCESS_STATE {
  LUID OperationID;
  BOOLEAN SecurityEvaluated;
  BOOLEAN GenerateAudit;
  BOOLEAN GenerateOnClose;
  BOOLEAN PrivilegesAllocated;
  ULONG Flags;
  ACCESS_MASK RemainingDesiredAccess;
  ACCESS_MASK PreviouslyGrantedAccess;
  ACCESS_MASK OriginalDesiredAccess;
  SECURITY_SUBJECT_CONTEXT SubjectSecurityContext;
  PSECURITY_DESCRIPTOR SecurityDescriptor;
  PVOID AuxData;
  union _union_404 Privileges;
  BOOLEAN AuditPrivileges;
  struct UNICODE_STRING ObjectName;
  struct UNICODE_STRING ObjectTypeName;
};

typedef struct _ADAPTER_SUB_CONTEXT_LIST _ADAPTER_SUB_CONTEXT_LIST,
    *P_ADAPTER_SUB_CONTEXT_LIST;

typedef struct _LIST_ENTRY _LIST_ENTRY, *P_LIST_ENTRY;

struct _LIST_ENTRY {
  struct _LIST_ENTRY *Flink;
  struct _LIST_ENTRY *Blink;
};

struct _ADAPTER_SUB_CONTEXT_LIST {
  struct _LIST_ENTRY List;
  uchar IsActive;
  uchar Padding1[7];
  PVOID ParentAdapter;
};

typedef struct _ADAPTER_THREAD_CONTEXT _ADAPTER_THREAD_CONTEXT,
    *P_ADAPTER_THREAD_CONTEXT;

typedef uchar UCHAR;

typedef ushort USHORT;

typedef char CHAR;

struct _ADAPTER_THREAD_CONTEXT {
  PVOID Adapter;
  UCHAR State;
  UCHAR Pad1[7];
  PVOID Event;
  PVOID Param;
  PVOID StartRoutine;
  PVOID ThreadHandle;
  USHORT ActiveCount;
  USHORT CompletedCount;
  UCHAR Priority;
  CHAR Name[36];
  UCHAR Flag;
};

typedef struct _BATCH_INDICATION_CONTEXT _BATCH_INDICATION_CONTEXT,
    *P_BATCH_INDICATION_CONTEXT;

struct _BATCH_INDICATION_CONTEXT {
  PVOID ParentAdapter;
  UCHAR Reserved[32];
};

typedef struct _CALLBACK_OBJECT _CALLBACK_OBJECT, *P_CALLBACK_OBJECT;

struct _CALLBACK_OBJECT {};

typedef struct _CHNL_COMM_CONTEXT _CHNL_COMM_CONTEXT, *P_CHNL_COMM_CONTEXT;

typedef ulonglong ULONG_PTR;

typedef ULONG_PTR KSPIN_LOCK;

struct _CHNL_COMM_CONTEXT {
  struct _LIST_ENTRY CommandQueue;
  KSPIN_LOCK Lock;
};

typedef struct _CLIENT_ID _CLIENT_ID, *P_CLIENT_ID;

typedef void *HANDLE;

struct _CLIENT_ID {
  HANDLE UniqueProcess;
  HANDLE UniqueThread;
};

typedef struct _CM_FULL_RESOURCE_DESCRIPTOR _CM_FULL_RESOURCE_DESCRIPTOR,
    *P_CM_FULL_RESOURCE_DESCRIPTOR;

typedef enum _INTERFACE_TYPE {
  InterfaceTypeUndefined = -1,
  Internal = 0,
  Isa = 1,
  Eisa = 2,
  MicroChannel = 3,
  TurboChannel = 4,
  PCIBus = 5,
  VMEBus = 6,
  NuBus = 7,
  PCMCIABus = 8,
  CBus = 9,
  MPIBus = 10,
  MPSABus = 11,
  ProcessorInternal = 12,
  InternalPowerBus = 13,
  PNPISABus = 14,
  PNPBus = 15,
  MaximumInterfaceType = 16
} _INTERFACE_TYPE;

typedef enum _INTERFACE_TYPE INTERFACE_TYPE;

typedef struct _CM_PARTIAL_RESOURCE_LIST _CM_PARTIAL_RESOURCE_LIST,
    *P_CM_PARTIAL_RESOURCE_LIST;

typedef struct _CM_PARTIAL_RESOURCE_LIST CM_PARTIAL_RESOURCE_LIST;

typedef struct _CM_PARTIAL_RESOURCE_DESCRIPTOR _CM_PARTIAL_RESOURCE_DESCRIPTOR,
    *P_CM_PARTIAL_RESOURCE_DESCRIPTOR;

typedef struct _CM_PARTIAL_RESOURCE_DESCRIPTOR CM_PARTIAL_RESOURCE_DESCRIPTOR;

typedef union _union_355 _union_355, *P_union_355;

typedef struct _struct_356 _struct_356, *P_struct_356;

typedef struct _struct_357 _struct_357, *P_struct_357;

typedef struct _struct_358 _struct_358, *P_struct_358;

typedef struct _struct_359 _struct_359, *P_struct_359;

typedef struct _struct_363 _struct_363, *P_struct_363;

typedef struct _struct_364 _struct_364, *P_struct_364;

typedef struct _struct_365 _struct_365, *P_struct_365;

typedef struct _struct_366 _struct_366, *P_struct_366;

typedef struct _struct_367 _struct_367, *P_struct_367;

typedef struct _struct_368 _struct_368, *P_struct_368;

typedef struct _struct_369 _struct_369, *P_struct_369;

typedef struct _struct_370 _struct_370, *P_struct_370;

typedef union _LARGE_INTEGER _LARGE_INTEGER, *P_LARGE_INTEGER;

typedef union _LARGE_INTEGER LARGE_INTEGER;

typedef LARGE_INTEGER PHYSICAL_ADDRESS;

typedef ULONG_PTR KAFFINITY;

typedef union _union_360 _union_360, *P_union_360;

typedef struct _struct_145 _struct_145, *P_struct_145;

typedef struct _struct_146 _struct_146, *P_struct_146;

typedef longlong LONGLONG;

typedef struct _struct_361 _struct_361, *P_struct_361;

typedef struct _struct_362 _struct_362, *P_struct_362;

struct _struct_362 {
  ULONG Level;
  ULONG Vector;
  KAFFINITY Affinity;
};

struct _struct_361 {
  USHORT Reserved;
  USHORT MessageCount;
  ULONG Vector;
  KAFFINITY Affinity;
};

union _union_360 {
  struct _struct_361 Raw;
  struct _struct_362 Translated;
};

struct _struct_145 {
  DWORD LowPart;
  LONG HighPart;
};

struct _struct_146 {
  DWORD LowPart;
  LONG HighPart;
};

union _LARGE_INTEGER {
  struct _struct_145 field0;
  struct _struct_146 u;
  LONGLONG QuadPart;
};

struct _struct_358 {
  ULONG Level;
  ULONG Vector;
  KAFFINITY Affinity;
};

struct _struct_369 {
  PHYSICAL_ADDRESS Start;
  ULONG Length48;
};

struct _struct_357 {
  PHYSICAL_ADDRESS Start;
  ULONG Length;
};

struct _struct_368 {
  PHYSICAL_ADDRESS Start;
  ULONG Length40;
};

struct _struct_356 {
  PHYSICAL_ADDRESS Start;
  ULONG Length;
};

struct _struct_367 {
  ULONG DataSize;
  ULONG Reserved1;
  ULONG Reserved2;
};

struct _struct_366 {
  ULONG Start;
  ULONG Length;
  ULONG Reserved;
};

struct _struct_359 {
  union _union_360 field0_0x0;
};

struct _struct_364 {
  ULONG Channel;
  ULONG Port;
  ULONG Reserved1;
};

struct _struct_370 {
  PHYSICAL_ADDRESS Start;
  ULONG Length64;
};

struct _struct_363 {
  PHYSICAL_ADDRESS Start;
  ULONG Length;
};

struct _struct_365 {
  ULONG Data[3];
};

union _union_355 {
  struct _struct_356 Generic;
  struct _struct_357 Port;
  struct _struct_358 Interrupt;
  struct _struct_359 MessageInterrupt;
  struct _struct_363 Memory;
  struct _struct_364 Dma;
  struct _struct_365 DevicePrivate;
  struct _struct_366 BusNumber;
  struct _struct_367 DeviceSpecificData;
  struct _struct_368 Memory40;
  struct _struct_369 Memory48;
  struct _struct_370 Memory64;
};

struct _CM_PARTIAL_RESOURCE_DESCRIPTOR {
  UCHAR Type;
  UCHAR ShareDisposition;
  USHORT Flags;
  union _union_355 u;
};

struct _CM_PARTIAL_RESOURCE_LIST {
  USHORT Version;
  USHORT Revision;
  ULONG Count;
  CM_PARTIAL_RESOURCE_DESCRIPTOR PartialDescriptors[1];
};

struct _CM_FULL_RESOURCE_DESCRIPTOR {
  INTERFACE_TYPE InterfaceType;
  ULONG BusNumber;
  CM_PARTIAL_RESOURCE_LIST PartialResourceList;
};

typedef struct _CM_RESOURCE_LIST _CM_RESOURCE_LIST, *P_CM_RESOURCE_LIST;

typedef struct _CM_FULL_RESOURCE_DESCRIPTOR CM_FULL_RESOURCE_DESCRIPTOR;

struct _CM_RESOURCE_LIST {
  ULONG Count;
  CM_FULL_RESOURCE_DESCRIPTOR List[1];
};

typedef struct _COMPRESSED_DATA_INFO _COMPRESSED_DATA_INFO,
    *P_COMPRESSED_DATA_INFO;

struct _COMPRESSED_DATA_INFO {
  USHORT CompressionFormatAndEngine;
  UCHAR CompressionUnitShift;
  UCHAR ChunkShift;
  UCHAR ClusterShift;
  UCHAR Reserved;
  USHORT NumberOfChunks;
  ULONG CompressedChunkSizes[1];
};

typedef struct _CONTEXT _CONTEXT, *P_CONTEXT;

typedef ulonglong DWORD64;

typedef ushort WORD;

typedef union _union_535 _union_535, *P_union_535;

typedef struct _M128A _M128A, *P_M128A;

typedef struct _M128A M128A;

typedef struct _XMM_SAVE_AREA32 _XMM_SAVE_AREA32, *P_XMM_SAVE_AREA32;

typedef struct _XMM_SAVE_AREA32 XMM_SAVE_AREA32;

typedef struct _struct_536 _struct_536, *P_struct_536;

typedef ulonglong ULONGLONG;

typedef uchar BYTE;

struct _M128A {
  ULONGLONG Low;
  LONGLONG High;
};

struct _struct_536 {
  M128A Header[2];
  M128A Legacy[8];
  M128A Xmm0;
  M128A Xmm1;
  M128A Xmm2;
  M128A Xmm3;
  M128A Xmm4;
  M128A Xmm5;
  M128A Xmm6;
  M128A Xmm7;
  M128A Xmm8;
  M128A Xmm9;
  M128A Xmm10;
  M128A Xmm11;
  M128A Xmm12;
  M128A Xmm13;
  M128A Xmm14;
  M128A Xmm15;
};

struct _XMM_SAVE_AREA32 {
  WORD ControlWord;
  WORD StatusWord;
  BYTE TagWord;
  BYTE Reserved1;
  WORD ErrorOpcode;
  DWORD ErrorOffset;
  WORD ErrorSelector;
  WORD Reserved2;
  DWORD DataOffset;
  WORD DataSelector;
  WORD Reserved3;
  DWORD MxCsr;
  DWORD MxCsr_Mask;
  M128A FloatRegisters[8];
  M128A XmmRegisters[16];
  BYTE Reserved4[96];
};

union _union_535 {
  XMM_SAVE_AREA32 FltSave;
  struct _struct_536 field1;
};

struct _CONTEXT {
  DWORD64 P1Home;
  DWORD64 P2Home;
  DWORD64 P3Home;
  DWORD64 P4Home;
  DWORD64 P5Home;
  DWORD64 P6Home;
  DWORD ContextFlags;
  DWORD MxCsr;
  WORD SegCs;
  WORD SegDs;
  WORD SegEs;
  WORD SegFs;
  WORD SegGs;
  WORD SegSs;
  DWORD EFlags;
  DWORD64 Dr0;
  DWORD64 Dr1;
  DWORD64 Dr2;
  DWORD64 Dr3;
  DWORD64 Dr6;
  DWORD64 Dr7;
  DWORD64 Rax;
  DWORD64 Rcx;
  DWORD64 Rdx;
  DWORD64 Rbx;
  DWORD64 Rsp;
  DWORD64 Rbp;
  DWORD64 Rsi;
  DWORD64 Rdi;
  DWORD64 R8;
  DWORD64 R9;
  DWORD64 R10;
  DWORD64 R11;
  DWORD64 R12;
  DWORD64 R13;
  DWORD64 R14;
  DWORD64 R15;
  DWORD64 Rip;
  union _union_535 field38_0x100;
  M128A VectorRegister[26];
  DWORD64 VectorControl;
  DWORD64 DebugControl;
  DWORD64 LastBranchToRip;
  DWORD64 LastBranchFromRip;
  DWORD64 LastExceptionToRip;
  DWORD64 LastExceptionFromRip;
};

typedef struct _DEVICE_CAPABILITIES _DEVICE_CAPABILITIES,
    *P_DEVICE_CAPABILITIES;

typedef enum _DEVICE_POWER_STATE {
  PowerDeviceUnspecified = 0,
  PowerDeviceD0 = 1,
  PowerDeviceD1 = 2,
  PowerDeviceD2 = 3,
  PowerDeviceD3 = 4,
  PowerDeviceMaximum = 5
} _DEVICE_POWER_STATE;

typedef enum _DEVICE_POWER_STATE DEVICE_POWER_STATE;

typedef enum _SYSTEM_POWER_STATE {
  PowerSystemUnspecified = 0,
  PowerSystemWorking = 1,
  PowerSystemSleeping1 = 2,
  PowerSystemSleeping2 = 3,
  PowerSystemSleeping3 = 4,
  PowerSystemHibernate = 5,
  PowerSystemShutdown = 6,
  PowerSystemMaximum = 7
} _SYSTEM_POWER_STATE;

typedef enum _SYSTEM_POWER_STATE SYSTEM_POWER_STATE;

struct _DEVICE_CAPABILITIES {
  USHORT Size;
  USHORT Version;
  uint DeviceD1 : 1;
  uint DeviceD2 : 1;
  uint LockSupported : 1;
  uint EjectSupported : 1;
  uint Removable : 1;
  uint DockDevice : 1;
  uint UniqueID : 1;
  uint SilentInstall : 1;
  uint RawDeviceOK : 1;
  uint SurpriseRemovalOK : 1;
  uint WakeFromD0 : 1;
  uint WakeFromD1 : 1;
  uint WakeFromD2 : 1;
  uint WakeFromD3 : 1;
  uint HardwareDisabled : 1;
  uint NonDynamic : 1;
  uint WarmEjectSupported : 1;
  uint NoDisplayInUI : 1;
  uint Reserved1 : 1;
  uint WakeFromInterrupt : 1;
  uint SecureDevice : 1;
  uint ChildOfVgaEnabledBridge : 1;
  uint DecodeIoOnBoot : 1;
  uint Reserved : 9;
  ULONG Address;
  ULONG UINumber;
  DEVICE_POWER_STATE DeviceState[7];
  SYSTEM_POWER_STATE SystemWake;
  DEVICE_POWER_STATE DeviceWake;
  ULONG D1Latency;
  ULONG D2Latency;
  ULONG D3Latency;
};

typedef struct _DEVICE_OBJECT _DEVICE_OBJECT, *P_DEVICE_OBJECT;

typedef short CSHORT;

typedef struct _DRIVER_OBJECT _DRIVER_OBJECT, *P_DRIVER_OBJECT;

typedef struct _IRP _IRP, *P_IRP;

typedef struct _IO_TIMER _IO_TIMER, *P_IO_TIMER;

typedef struct _IO_TIMER *PIO_TIMER;

typedef struct _VPB _VPB, *P_VPB;

typedef struct _VPB *PVPB;

typedef char CCHAR;

typedef union _union_136 _union_136, *P_union_136;

typedef struct _KDEVICE_QUEUE _KDEVICE_QUEUE, *P_KDEVICE_QUEUE;

typedef struct _KDEVICE_QUEUE KDEVICE_QUEUE;

typedef struct _KDPC _KDPC, *P_KDPC;

typedef struct _KDPC KDPC;

typedef struct _KEVENT _KEVENT, *P_KEVENT;

typedef struct _KEVENT KEVENT;

typedef struct _DEVOBJ_EXTENSION _DEVOBJ_EXTENSION, *P_DEVOBJ_EXTENSION;

typedef struct _DEVICE_OBJECT *PDEVICE_OBJECT;

typedef struct _DRIVER_EXTENSION _DRIVER_EXTENSION, *P_DRIVER_EXTENSION;

typedef struct _DRIVER_EXTENSION *PDRIVER_EXTENSION;

typedef struct _UNICODE_STRING _UNICODE_STRING, *P_UNICODE_STRING;

typedef struct _UNICODE_STRING *PUNICODE_STRING;

typedef struct _FAST_IO_DISPATCH _FAST_IO_DISPATCH, *P_FAST_IO_DISPATCH;

typedef struct _FAST_IO_DISPATCH *PFAST_IO_DISPATCH;

typedef int NTSTATUS;

typedef NTSTATUS(DRIVER_INITIALIZE)(struct _DRIVER_OBJECT *, PUNICODE_STRING);

typedef DRIVER_INITIALIZE *PDRIVER_INITIALIZE;

typedef void(DRIVER_STARTIO)(struct _DEVICE_OBJECT *, struct _IRP *);

typedef DRIVER_STARTIO *PDRIVER_STARTIO;

typedef void(DRIVER_UNLOAD)(struct _DRIVER_OBJECT *);

typedef DRIVER_UNLOAD *PDRIVER_UNLOAD;

typedef NTSTATUS(DRIVER_DISPATCH)(struct _DEVICE_OBJECT *, struct _IRP *);

typedef DRIVER_DISPATCH *PDRIVER_DISPATCH;

typedef struct _MDL _MDL, *P_MDL;

typedef struct _MDL *PMDL;

typedef union _union_156 _union_156, *P_union_156;

typedef struct _LIST_ENTRY LIST_ENTRY;

typedef struct _IO_STATUS_BLOCK _IO_STATUS_BLOCK, *P_IO_STATUS_BLOCK;

typedef struct _IO_STATUS_BLOCK IO_STATUS_BLOCK;

typedef CCHAR KPROCESSOR_MODE;

typedef UCHAR KIRQL;

typedef struct _IO_STATUS_BLOCK *PIO_STATUS_BLOCK;

typedef struct _KEVENT *PKEVENT;

typedef union _union_158 _union_158, *P_union_158;

typedef void(DRIVER_CANCEL)(struct _DEVICE_OBJECT *, struct _IRP *);

typedef DRIVER_CANCEL *PDRIVER_CANCEL;

typedef union _union_161 _union_161, *P_union_161;

typedef ushort WCHAR;

typedef struct _WAIT_CONTEXT_BLOCK _WAIT_CONTEXT_BLOCK, *P_WAIT_CONTEXT_BLOCK;

typedef struct _WAIT_CONTEXT_BLOCK WAIT_CONTEXT_BLOCK;

typedef union _union_96 _union_96, *P_union_96;

typedef union _union_104 _union_104, *P_union_104;

typedef struct _SINGLE_LIST_ENTRY _SINGLE_LIST_ENTRY, *P_SINGLE_LIST_ENTRY;

typedef struct _SINGLE_LIST_ENTRY SINGLE_LIST_ENTRY;

typedef void(KDEFERRED_ROUTINE)(struct _KDPC *, PVOID, PVOID, PVOID);

typedef KDEFERRED_ROUTINE *PKDEFERRED_ROUTINE;

typedef struct _DISPATCHER_HEADER _DISPATCHER_HEADER, *P_DISPATCHER_HEADER;

typedef struct _DISPATCHER_HEADER DISPATCHER_HEADER;

typedef struct _DEVICE_OBJECT_POWER_EXTENSION _DEVICE_OBJECT_POWER_EXTENSION,
    *P_DEVICE_OBJECT_POWER_EXTENSION;

typedef NTSTATUS(DRIVER_ADD_DEVICE)(struct _DRIVER_OBJECT *,
                                    struct _DEVICE_OBJECT *);

typedef DRIVER_ADD_DEVICE *PDRIVER_ADD_DEVICE;

typedef WCHAR *PWSTR;

typedef struct _FILE_OBJECT _FILE_OBJECT, *P_FILE_OBJECT;

typedef union _LARGE_INTEGER *PLARGE_INTEGER;

typedef BOOLEAN(FAST_IO_CHECK_IF_POSSIBLE)(struct _FILE_OBJECT *,
                                           PLARGE_INTEGER, ULONG, BOOLEAN,
                                           ULONG, BOOLEAN, PIO_STATUS_BLOCK,
                                           struct _DEVICE_OBJECT *);

typedef FAST_IO_CHECK_IF_POSSIBLE *PFAST_IO_CHECK_IF_POSSIBLE;

typedef BOOLEAN(FAST_IO_READ)(struct _FILE_OBJECT *, PLARGE_INTEGER, ULONG,
                              BOOLEAN, ULONG, PVOID, PIO_STATUS_BLOCK,
                              struct _DEVICE_OBJECT *);

typedef FAST_IO_READ *PFAST_IO_READ;

typedef BOOLEAN(FAST_IO_WRITE)(struct _FILE_OBJECT *, PLARGE_INTEGER, ULONG,
                               BOOLEAN, ULONG, PVOID, PIO_STATUS_BLOCK,
                               struct _DEVICE_OBJECT *);

typedef FAST_IO_WRITE *PFAST_IO_WRITE;

typedef struct _FILE_BASIC_INFORMATION _FILE_BASIC_INFORMATION,
    *P_FILE_BASIC_INFORMATION;

typedef struct _FILE_BASIC_INFORMATION *PFILE_BASIC_INFORMATION;

typedef BOOLEAN(FAST_IO_QUERY_BASIC_INFO)(struct _FILE_OBJECT *, BOOLEAN,
                                          PFILE_BASIC_INFORMATION,
                                          PIO_STATUS_BLOCK,
                                          struct _DEVICE_OBJECT *);

typedef FAST_IO_QUERY_BASIC_INFO *PFAST_IO_QUERY_BASIC_INFO;

typedef struct _FILE_STANDARD_INFORMATION _FILE_STANDARD_INFORMATION,
    *P_FILE_STANDARD_INFORMATION;

typedef struct _FILE_STANDARD_INFORMATION *PFILE_STANDARD_INFORMATION;

typedef BOOLEAN(FAST_IO_QUERY_STANDARD_INFO)(struct _FILE_OBJECT *, BOOLEAN,
                                             PFILE_STANDARD_INFORMATION,
                                             PIO_STATUS_BLOCK,
                                             struct _DEVICE_OBJECT *);

typedef FAST_IO_QUERY_STANDARD_INFO *PFAST_IO_QUERY_STANDARD_INFO;

typedef struct _KPROCESS _KPROCESS, *P_KPROCESS;

typedef struct _KPROCESS *PEPROCESS;

typedef BOOLEAN(FAST_IO_LOCK)(struct _FILE_OBJECT *, PLARGE_INTEGER,
                              PLARGE_INTEGER, PEPROCESS, ULONG, BOOLEAN,
                              BOOLEAN, PIO_STATUS_BLOCK,
                              struct _DEVICE_OBJECT *);

typedef FAST_IO_LOCK *PFAST_IO_LOCK;

typedef BOOLEAN(FAST_IO_UNLOCK_SINGLE)(struct _FILE_OBJECT *, PLARGE_INTEGER,
                                       PLARGE_INTEGER, PEPROCESS, ULONG,
                                       PIO_STATUS_BLOCK,
                                       struct _DEVICE_OBJECT *);

typedef FAST_IO_UNLOCK_SINGLE *PFAST_IO_UNLOCK_SINGLE;

typedef BOOLEAN(FAST_IO_UNLOCK_ALL)(struct _FILE_OBJECT *, PEPROCESS,
                                    PIO_STATUS_BLOCK, struct _DEVICE_OBJECT *);

typedef FAST_IO_UNLOCK_ALL *PFAST_IO_UNLOCK_ALL;

typedef BOOLEAN(FAST_IO_UNLOCK_ALL_BY_KEY)(struct _FILE_OBJECT *, PVOID, ULONG,
                                           PIO_STATUS_BLOCK,
                                           struct _DEVICE_OBJECT *);

typedef FAST_IO_UNLOCK_ALL_BY_KEY *PFAST_IO_UNLOCK_ALL_BY_KEY;

typedef BOOLEAN(FAST_IO_DEVICE_CONTROL)(struct _FILE_OBJECT *, BOOLEAN, PVOID,
                                        ULONG, PVOID, ULONG, ULONG,
                                        PIO_STATUS_BLOCK,
                                        struct _DEVICE_OBJECT *);

typedef FAST_IO_DEVICE_CONTROL *PFAST_IO_DEVICE_CONTROL;

typedef void(FAST_IO_ACQUIRE_FILE)(struct _FILE_OBJECT *);

typedef FAST_IO_ACQUIRE_FILE *PFAST_IO_ACQUIRE_FILE;

typedef void(FAST_IO_RELEASE_FILE)(struct _FILE_OBJECT *);

typedef FAST_IO_RELEASE_FILE *PFAST_IO_RELEASE_FILE;

typedef void(FAST_IO_DETACH_DEVICE)(struct _DEVICE_OBJECT *,
                                    struct _DEVICE_OBJECT *);

typedef FAST_IO_DETACH_DEVICE *PFAST_IO_DETACH_DEVICE;

typedef struct _FILE_NETWORK_OPEN_INFORMATION _FILE_NETWORK_OPEN_INFORMATION,
    *P_FILE_NETWORK_OPEN_INFORMATION;

typedef BOOLEAN(FAST_IO_QUERY_NETWORK_OPEN_INFO)(
    struct _FILE_OBJECT *, BOOLEAN, struct _FILE_NETWORK_OPEN_INFORMATION *,
    struct _IO_STATUS_BLOCK *, struct _DEVICE_OBJECT *);

typedef FAST_IO_QUERY_NETWORK_OPEN_INFO *PFAST_IO_QUERY_NETWORK_OPEN_INFO;

typedef struct _ERESOURCE _ERESOURCE, *P_ERESOURCE;

typedef NTSTATUS(FAST_IO_ACQUIRE_FOR_MOD_WRITE)(struct _FILE_OBJECT *,
                                                PLARGE_INTEGER,
                                                struct _ERESOURCE **,
                                                struct _DEVICE_OBJECT *);

typedef FAST_IO_ACQUIRE_FOR_MOD_WRITE *PFAST_IO_ACQUIRE_FOR_MOD_WRITE;

typedef BOOLEAN(FAST_IO_MDL_READ)(struct _FILE_OBJECT *, PLARGE_INTEGER, ULONG,
                                  ULONG, PMDL *, PIO_STATUS_BLOCK,
                                  struct _DEVICE_OBJECT *);

typedef FAST_IO_MDL_READ *PFAST_IO_MDL_READ;

typedef BOOLEAN(FAST_IO_MDL_READ_COMPLETE)(struct _FILE_OBJECT *, PMDL,
                                           struct _DEVICE_OBJECT *);

typedef FAST_IO_MDL_READ_COMPLETE *PFAST_IO_MDL_READ_COMPLETE;

typedef BOOLEAN(FAST_IO_PREPARE_MDL_WRITE)(struct _FILE_OBJECT *,
                                           PLARGE_INTEGER, ULONG, ULONG, PMDL *,
                                           PIO_STATUS_BLOCK,
                                           struct _DEVICE_OBJECT *);

typedef FAST_IO_PREPARE_MDL_WRITE *PFAST_IO_PREPARE_MDL_WRITE;

typedef BOOLEAN(FAST_IO_MDL_WRITE_COMPLETE)(struct _FILE_OBJECT *,
                                            PLARGE_INTEGER, PMDL,
                                            struct _DEVICE_OBJECT *);

typedef FAST_IO_MDL_WRITE_COMPLETE *PFAST_IO_MDL_WRITE_COMPLETE;

typedef BOOLEAN(FAST_IO_READ_COMPRESSED)(struct _FILE_OBJECT *, PLARGE_INTEGER,
                                         ULONG, ULONG, PVOID, PMDL *,
                                         PIO_STATUS_BLOCK,
                                         struct _COMPRESSED_DATA_INFO *, ULONG,
                                         struct _DEVICE_OBJECT *);

typedef FAST_IO_READ_COMPRESSED *PFAST_IO_READ_COMPRESSED;

typedef BOOLEAN(FAST_IO_WRITE_COMPRESSED)(struct _FILE_OBJECT *, PLARGE_INTEGER,
                                          ULONG, ULONG, PVOID, PMDL *,
                                          PIO_STATUS_BLOCK,
                                          struct _COMPRESSED_DATA_INFO *, ULONG,
                                          struct _DEVICE_OBJECT *);

typedef FAST_IO_WRITE_COMPRESSED *PFAST_IO_WRITE_COMPRESSED;

typedef BOOLEAN(FAST_IO_MDL_READ_COMPLETE_COMPRESSED)(struct _FILE_OBJECT *,
                                                      PMDL,
                                                      struct _DEVICE_OBJECT *);

typedef FAST_IO_MDL_READ_COMPLETE_COMPRESSED
    *PFAST_IO_MDL_READ_COMPLETE_COMPRESSED;

typedef BOOLEAN(FAST_IO_MDL_WRITE_COMPLETE_COMPRESSED)(struct _FILE_OBJECT *,
                                                       PLARGE_INTEGER, PMDL,
                                                       struct _DEVICE_OBJECT *);

typedef FAST_IO_MDL_WRITE_COMPLETE_COMPRESSED
    *PFAST_IO_MDL_WRITE_COMPLETE_COMPRESSED;

typedef struct _FILE_NETWORK_OPEN_INFORMATION *PFILE_NETWORK_OPEN_INFORMATION;

typedef BOOLEAN(FAST_IO_QUERY_OPEN)(struct _IRP *,
                                    PFILE_NETWORK_OPEN_INFORMATION,
                                    struct _DEVICE_OBJECT *);

typedef FAST_IO_QUERY_OPEN *PFAST_IO_QUERY_OPEN;

typedef NTSTATUS(FAST_IO_RELEASE_FOR_MOD_WRITE)(struct _FILE_OBJECT *,
                                                struct _ERESOURCE *,
                                                struct _DEVICE_OBJECT *);

typedef FAST_IO_RELEASE_FOR_MOD_WRITE *PFAST_IO_RELEASE_FOR_MOD_WRITE;

typedef NTSTATUS(FAST_IO_ACQUIRE_FOR_CCFLUSH)(struct _FILE_OBJECT *,
                                              struct _DEVICE_OBJECT *);

typedef FAST_IO_ACQUIRE_FOR_CCFLUSH *PFAST_IO_ACQUIRE_FOR_CCFLUSH;

typedef NTSTATUS(FAST_IO_RELEASE_FOR_CCFLUSH)(struct _FILE_OBJECT *,
                                              struct _DEVICE_OBJECT *);

typedef FAST_IO_RELEASE_FOR_CCFLUSH *PFAST_IO_RELEASE_FOR_CCFLUSH;

typedef struct _EPROCESS _EPROCESS, *P_EPROCESS;

typedef union _union_140 _union_140, *P_union_140;

typedef struct _struct_159 _struct_159, *P_struct_159;

typedef struct _struct_162 _struct_162, *P_struct_162;

typedef struct _KAPC _KAPC, *P_KAPC;

typedef struct _KAPC KAPC;

typedef union _union_92 _union_92, *P_union_92;

typedef enum _IO_ALLOCATION_ACTION {
  KeepObject = 1,
  DeallocateObject = 2,
  DeallocateObjectKeepRegisters = 3
} _IO_ALLOCATION_ACTION;

typedef enum _IO_ALLOCATION_ACTION IO_ALLOCATION_ACTION;

typedef IO_ALLOCATION_ACTION(DRIVER_CONTROL)(struct _DEVICE_OBJECT *,
                                             struct _IRP *, PVOID, PVOID);

typedef DRIVER_CONTROL *PDRIVER_CONTROL;

typedef struct _KDPC *PKDPC;

typedef struct _struct_97 _struct_97, *P_struct_97;

typedef struct _struct_105 _struct_105, *P_struct_105;

typedef union _union_108 _union_108, *P_union_108;

typedef struct _SECTION_OBJECT_POINTERS _SECTION_OBJECT_POINTERS,
    *P_SECTION_OBJECT_POINTERS;

typedef struct _SECTION_OBJECT_POINTERS SECTION_OBJECT_POINTERS;

typedef SECTION_OBJECT_POINTERS *PSECTION_OBJECT_POINTERS;

typedef struct _IO_COMPLETION_CONTEXT _IO_COMPLETION_CONTEXT,
    *P_IO_COMPLETION_CONTEXT;

typedef struct _IO_COMPLETION_CONTEXT *PIO_COMPLETION_CONTEXT;

typedef struct _OWNER_ENTRY _OWNER_ENTRY, *P_OWNER_ENTRY;

typedef struct _OWNER_ENTRY *POWNER_ENTRY;

typedef short SHORT;

typedef union _union_388 _union_388, *P_union_388;

typedef struct _OWNER_ENTRY OWNER_ENTRY;

typedef union _union_390 _union_390, *P_union_390;

typedef union _union_160 _union_160, *P_union_160;

typedef union _union_163 _union_163, *P_union_163;

typedef struct _KTHREAD _KTHREAD, *P_KTHREAD;

typedef struct _KTHREAD *PETHREAD;

typedef CHAR *PCHAR;

typedef struct _struct_165 _struct_165, *P_struct_165;

typedef struct _FILE_OBJECT *PFILE_OBJECT;

typedef struct _KDEVICE_QUEUE_ENTRY _KDEVICE_QUEUE_ENTRY,
    *P_KDEVICE_QUEUE_ENTRY;

typedef struct _KDEVICE_QUEUE_ENTRY KDEVICE_QUEUE_ENTRY;

typedef struct _struct_93 _struct_93, *P_struct_93;

typedef union _union_109 _union_109, *P_union_109;

typedef struct _struct_110 _struct_110, *P_struct_110;

typedef struct _struct_111 _struct_111, *P_struct_111;

typedef struct _struct_116 _struct_116, *P_struct_116;

typedef struct _struct_119 _struct_119, *P_struct_119;

typedef struct _struct_122 _struct_122, *P_struct_122;

typedef struct _struct_127 _struct_127, *P_struct_127;

typedef ULONG_PTR ERESOURCE_THREAD;

typedef union _union_384 _union_384, *P_union_384;

typedef struct _struct_389 _struct_389, *P_struct_389;

typedef void (*PIO_APC_ROUTINE)(PVOID, PIO_STATUS_BLOCK, ULONG);

typedef struct _struct_164 _struct_164, *P_struct_164;

typedef union _union_166 _union_166, *P_union_166;

typedef union _union_112 _union_112, *P_union_112;

typedef union _union_114 _union_114, *P_union_114;

typedef union _union_117 _union_117, *P_union_117;

typedef union _union_120 _union_120, *P_union_120;

typedef union _union_123 _union_123, *P_union_123;

typedef union _union_125 _union_125, *P_union_125;

typedef struct _struct_385 _struct_385, *P_struct_385;

typedef struct _IO_STACK_LOCATION _IO_STACK_LOCATION, *P_IO_STACK_LOCATION;

typedef struct _struct_113 _struct_113, *P_struct_113;

typedef struct _struct_115 _struct_115, *P_struct_115;

typedef struct _struct_118 _struct_118, *P_struct_118;

typedef struct _struct_121 _struct_121, *P_struct_121;

typedef struct _struct_124 _struct_124, *P_struct_124;

typedef struct _struct_126 _struct_126, *P_struct_126;

typedef union _union_203 _union_203, *P_union_203;

typedef struct _IRP IRP;

typedef IRP *PIRP;

typedef NTSTATUS(IO_COMPLETION_ROUTINE)(PDEVICE_OBJECT, PIRP, PVOID);

typedef IO_COMPLETION_ROUTINE *PIO_COMPLETION_ROUTINE;

typedef struct _struct_204 _struct_204, *P_struct_204;

typedef struct _struct_205 _struct_205, *P_struct_205;

typedef struct _struct_206 _struct_206, *P_struct_206;

typedef struct _struct_207 _struct_207, *P_struct_207;

typedef struct _struct_208 _struct_208, *P_struct_208;

typedef struct _struct_209 _struct_209, *P_struct_209;

typedef struct _struct_210 _struct_210, *P_struct_210;

typedef struct _struct_211 _struct_211, *P_struct_211;

typedef struct _struct_212 _struct_212, *P_struct_212;

typedef struct _struct_213 _struct_213, *P_struct_213;

typedef struct _struct_216 _struct_216, *P_struct_216;

typedef struct _struct_217 _struct_217, *P_struct_217;

typedef struct _struct_218 _struct_218, *P_struct_218;

typedef struct _struct_219 _struct_219, *P_struct_219;

typedef struct _struct_220 _struct_220, *P_struct_220;

typedef struct _struct_221 _struct_221, *P_struct_221;

typedef struct _struct_222 _struct_222, *P_struct_222;

typedef struct _struct_223 _struct_223, *P_struct_223;

typedef struct _struct_224 _struct_224, *P_struct_224;

typedef struct _struct_225 _struct_225, *P_struct_225;

typedef struct _struct_226 _struct_226, *P_struct_226;

typedef struct _struct_227 _struct_227, *P_struct_227;

typedef struct _struct_229 _struct_229, *P_struct_229;

typedef struct _struct_230 _struct_230, *P_struct_230;

typedef struct _struct_231 _struct_231, *P_struct_231;

typedef struct _struct_232 _struct_232, *P_struct_232;

typedef struct _struct_233 _struct_233, *P_struct_233;

typedef struct _struct_234 _struct_234, *P_struct_234;

typedef struct _struct_235 _struct_235, *P_struct_235;

typedef struct _struct_236 _struct_236, *P_struct_236;

typedef struct _struct_237 _struct_237, *P_struct_237;

typedef struct _struct_238 _struct_238, *P_struct_238;

typedef struct _struct_239 _struct_239, *P_struct_239;

typedef struct _struct_240 _struct_240, *P_struct_240;

typedef struct _struct_241 _struct_241, *P_struct_241;

typedef struct _struct_242 _struct_242, *P_struct_242;

typedef struct _struct_244 _struct_244, *P_struct_244;

typedef struct _struct_245 _struct_245, *P_struct_245;

typedef struct _struct_246 _struct_246, *P_struct_246;

typedef struct _IO_SECURITY_CONTEXT _IO_SECURITY_CONTEXT,
    *P_IO_SECURITY_CONTEXT;

typedef struct _IO_SECURITY_CONTEXT *PIO_SECURITY_CONTEXT;

typedef struct _NAMED_PIPE_CREATE_PARAMETERS _NAMED_PIPE_CREATE_PARAMETERS,
    *P_NAMED_PIPE_CREATE_PARAMETERS;

typedef struct _NAMED_PIPE_CREATE_PARAMETERS *PNAMED_PIPE_CREATE_PARAMETERS;

typedef struct _MAILSLOT_CREATE_PARAMETERS _MAILSLOT_CREATE_PARAMETERS,
    *P_MAILSLOT_CREATE_PARAMETERS;

typedef struct _MAILSLOT_CREATE_PARAMETERS *PMAILSLOT_CREATE_PARAMETERS;

typedef enum _FILE_INFORMATION_CLASS {
  FileDirectoryInformation = 1,
  FileFullDirectoryInformation = 2,
  FileBothDirectoryInformation = 3,
  FileBasicInformation = 4,
  FileStandardInformation = 5,
  FileInternalInformation = 6,
  FileEaInformation = 7,
  FileAccessInformation = 8,
  FileNameInformation = 9,
  FileRenameInformation = 10,
  FileLinkInformation = 11,
  FileNamesInformation = 12,
  FileDispositionInformation = 13,
  FilePositionInformation = 14,
  FileFullEaInformation = 15,
  FileModeInformation = 16,
  FileAlignmentInformation = 17,
  FileAllInformation = 18,
  FileAllocationInformation = 19,
  FileEndOfFileInformation = 20,
  FileAlternateNameInformation = 21,
  FileStreamInformation = 22,
  FilePipeInformation = 23,
  FilePipeLocalInformation = 24,
  FilePipeRemoteInformation = 25,
  FileMailslotQueryInformation = 26,
  FileMailslotSetInformation = 27,
  FileCompressionInformation = 28,
  FileObjectIdInformation = 29,
  FileCompletionInformation = 30,
  FileMoveClusterInformation = 31,
  FileQuotaInformation = 32,
  FileReparsePointInformation = 33,
  FileNetworkOpenInformation = 34,
  FileAttributeTagInformation = 35,
  FileTrackingInformation = 36,
  FileIdBothDirectoryInformation = 37,
  FileIdFullDirectoryInformation = 38,
  FileValidDataLengthInformation = 39,
  FileShortNameInformation = 40,
  FileIoCompletionNotificationInformation = 41,
  FileIoStatusBlockRangeInformation = 42,
  FileIoPriorityHintInformation = 43,
  FileSfioReserveInformation = 44,
  FileSfioVolumeInformation = 45,
  FileHardLinkInformation = 46,
  FileProcessIdsUsingFileInformation = 47,
  FileNormalizedNameInformation = 48,
  FileNetworkPhysicalNameInformation = 49,
  FileIdGlobalTxDirectoryInformation = 50,
  FileIsRemoteDeviceInformation = 51,
  FileUnusedInformation = 52,
  FileNumaNodeInformation = 53,
  FileStandardLinkInformation = 54,
  FileRemoteProtocolInformation = 55,
  FileMaximumInformation = 56
} _FILE_INFORMATION_CLASS;

typedef enum _FILE_INFORMATION_CLASS FILE_INFORMATION_CLASS;

typedef enum _DIRECTORY_NOTIFY_INFORMATION_CLASS {
  DirectoryNotifyInformation = 1,
  DirectoryNotifyExtendedInformation = 2
} _DIRECTORY_NOTIFY_INFORMATION_CLASS;

typedef enum _DIRECTORY_NOTIFY_INFORMATION_CLASS
    DIRECTORY_NOTIFY_INFORMATION_CLASS;

typedef union _union_214 _union_214, *P_union_214;

typedef enum _FSINFOCLASS {
  FileFsVolumeInformation = 1,
  FileFsLabelInformation = 2,
  FileFsSizeInformation = 3,
  FileFsDeviceInformation = 4,
  FileFsAttributeInformation = 5,
  FileFsControlInformation = 6,
  FileFsFullSizeInformation = 7,
  FileFsObjectIdInformation = 8,
  FileFsDriverPathInformation = 9,
  FileFsMaximumInformation = 10
} _FSINFOCLASS;

typedef enum _FSINFOCLASS FS_INFORMATION_CLASS;

typedef DWORD SECURITY_INFORMATION;

typedef struct _SCSI_REQUEST_BLOCK _SCSI_REQUEST_BLOCK, *P_SCSI_REQUEST_BLOCK;

typedef PVOID PSID;

typedef struct _FILE_GET_QUOTA_INFORMATION _FILE_GET_QUOTA_INFORMATION,
    *P_FILE_GET_QUOTA_INFORMATION;

typedef struct _FILE_GET_QUOTA_INFORMATION *PFILE_GET_QUOTA_INFORMATION;

typedef enum _DEVICE_RELATION_TYPE {
  BusRelations = 0,
  EjectionRelations = 1,
  PowerRelations = 2,
  RemovalRelations = 3,
  TargetDeviceRelation = 4,
  SingleBusRelations = 5,
  TransportRelations = 6
} _DEVICE_RELATION_TYPE;

typedef enum _DEVICE_RELATION_TYPE DEVICE_RELATION_TYPE;

/* WARNING! conflicting data type names: /rtwlane_clean.h/GUID - /GUID */

typedef struct _INTERFACE _INTERFACE, *P_INTERFACE;

typedef struct _INTERFACE *PINTERFACE;

typedef struct _DEVICE_CAPABILITIES *PDEVICE_CAPABILITIES;

typedef struct _IO_RESOURCE_REQUIREMENTS_LIST _IO_RESOURCE_REQUIREMENTS_LIST,
    *P_IO_RESOURCE_REQUIREMENTS_LIST;

typedef struct _IO_RESOURCE_REQUIREMENTS_LIST *PIO_RESOURCE_REQUIREMENTS_LIST;

typedef enum $2A8472B1E6C2A8931738C92032F03B5A BUS_QUERY_ID_TYPE;

typedef enum $CD1AEEBAB641DEC86F01C12702A854EA DEVICE_TEXT_TYPE;

typedef DWORD LCID;

typedef enum _DEVICE_USAGE_NOTIFICATION_TYPE {
  DeviceUsageTypeUndefined = 0,
  DeviceUsageTypePaging = 1,
  DeviceUsageTypeHibernation = 2,
  DeviceUsageTypeDumpFile = 3,
  DeviceUsageTypeBoot = 4,
  DeviceUsageTypePostDisplay = 5
} _DEVICE_USAGE_NOTIFICATION_TYPE;

typedef enum _DEVICE_USAGE_NOTIFICATION_TYPE DEVICE_USAGE_NOTIFICATION_TYPE;

typedef struct _POWER_SEQUENCE _POWER_SEQUENCE, *P_POWER_SEQUENCE;

typedef struct _POWER_SEQUENCE *PPOWER_SEQUENCE;

typedef union _union_243 _union_243, *P_union_243;

typedef enum _POWER_STATE_TYPE {
  SystemPowerState = 0,
  DevicePowerState = 1
} _POWER_STATE_TYPE;

typedef enum _POWER_STATE_TYPE POWER_STATE_TYPE;

typedef union _POWER_STATE _POWER_STATE, *P_POWER_STATE;

typedef union _POWER_STATE POWER_STATE;

typedef enum $0FC989869F227A36D749990E523E5F04 POWER_ACTION;

typedef struct _CM_RESOURCE_LIST *PCM_RESOURCE_LIST;

typedef struct _SECURITY_QUALITY_OF_SERVICE _SECURITY_QUALITY_OF_SERVICE,
    *P_SECURITY_QUALITY_OF_SERVICE;

typedef struct _SECURITY_QUALITY_OF_SERVICE *PSECURITY_QUALITY_OF_SERVICE;

typedef struct _ACCESS_STATE *PACCESS_STATE;

typedef struct _struct_215 _struct_215, *P_struct_215;

typedef union _union_326 _union_326, *P_union_326;

typedef struct _SID _SID, *P_SID;

typedef struct _SID SID;

typedef void (*PINTERFACE_REFERENCE)(PVOID);

typedef void (*PINTERFACE_DEREFERENCE)(PVOID);

typedef struct _IO_RESOURCE_LIST _IO_RESOURCE_LIST, *P_IO_RESOURCE_LIST;

typedef struct _IO_RESOURCE_LIST IO_RESOURCE_LIST;

typedef struct _SYSTEM_POWER_STATE_CONTEXT _SYSTEM_POWER_STATE_CONTEXT,
    *P_SYSTEM_POWER_STATE_CONTEXT;

typedef struct _SYSTEM_POWER_STATE_CONTEXT SYSTEM_POWER_STATE_CONTEXT;

typedef BOOLEAN SECURITY_CONTEXT_TRACKING_MODE;

typedef struct _SID_IDENTIFIER_AUTHORITY _SID_IDENTIFIER_AUTHORITY,
    *P_SID_IDENTIFIER_AUTHORITY;

typedef struct _SID_IDENTIFIER_AUTHORITY SID_IDENTIFIER_AUTHORITY;

typedef struct _IO_RESOURCE_DESCRIPTOR _IO_RESOURCE_DESCRIPTOR,
    *P_IO_RESOURCE_DESCRIPTOR;

typedef struct _IO_RESOURCE_DESCRIPTOR IO_RESOURCE_DESCRIPTOR;

typedef union _union_195 _union_195, *P_union_195;

typedef union _union_335 _union_335, *P_union_335;

typedef struct _struct_196 _struct_196, *P_struct_196;

typedef struct _struct_336 _struct_336, *P_struct_336;

typedef struct _struct_337 _struct_337, *P_struct_337;

typedef struct _struct_338 _struct_338, *P_struct_338;

typedef struct _struct_339 _struct_339, *P_struct_339;

typedef struct _struct_340 _struct_340, *P_struct_340;

typedef struct _struct_341 _struct_341, *P_struct_341;

typedef struct _struct_342 _struct_342, *P_struct_342;

typedef struct _struct_343 _struct_343, *P_struct_343;

typedef struct _struct_344 _struct_344, *P_struct_344;

typedef struct _struct_345 _struct_345, *P_struct_345;

typedef struct _struct_346 _struct_346, *P_struct_346;

typedef struct _struct_347 _struct_347, *P_struct_347;

typedef struct _struct_348 _struct_348, *P_struct_348;

typedef enum _IRQ_DEVICE_POLICY {
  IrqPolicyMachineDefault = 0,
  IrqPolicyAllCloseProcessors = 1,
  IrqPolicyOneCloseProcessor = 2,
  IrqPolicyAllProcessorsInMachine = 3,
  IrqPolicySpecifiedProcessors = 4,
  IrqPolicySpreadMessagesAcrossAllProcessors = 5,
  IrqPolicyAllProcessorsInMachineWhenSteered = 6
} _IRQ_DEVICE_POLICY;

typedef enum _IRQ_DEVICE_POLICY IRQ_DEVICE_POLICY;

typedef enum _IRQ_PRIORITY {
  IrqPriorityUndefined = 0,
  IrqPriorityLow = 1,
  IrqPriorityNormal = 2,
  IrqPriorityHigh = 3
} _IRQ_PRIORITY;

typedef enum _IRQ_PRIORITY IRQ_PRIORITY;

struct _IO_SECURITY_CONTEXT {
  PSECURITY_QUALITY_OF_SERVICE SecurityQos;
  PACCESS_STATE AccessState;
  ACCESS_MASK DesiredAccess;
  ULONG FullCreateOptions;
};

struct _DEVICE_OBJECT_POWER_EXTENSION {};

struct _FILE_STANDARD_INFORMATION {
  LARGE_INTEGER AllocationSize;
  LARGE_INTEGER EndOfFile;
  ULONG NumberOfLinks;
  BOOLEAN DeletePending;
  BOOLEAN Directory;
};

union _union_160 {
  PIO_APC_ROUTINE UserApcRoutine;
  PVOID IssuingProcess;
};

struct _struct_159 {
  union _union_160 field0_0x0;
  PVOID UserApcContext;
};

struct _UNICODE_STRING {
  USHORT Length;
  USHORT MaximumLength;
  PWSTR Buffer;
};

struct _struct_124 {
  uchar CycleProfiling : 1;
  uchar CounterProfiling : 1;
  uchar GroupScheduling : 1;
  uchar AffinitySet : 1;
  uchar Tagged : 1;
  uchar EnergyProfiling : 1;
  uchar SchedulerAssist : 1;
  uchar ThreadReservedControlFlags : 1;
};

union _union_123 {
  UCHAR ThreadControlFlags;
  struct _struct_124 field1;
};

struct _struct_196 {
  uint Reserved1 : 8;
  uint TargetSystemState : 4;
  uint EffectiveSystemState : 4;
  uint CurrentSystemState : 4;
  uint IgnoreHibernationPath : 1;
  uint PseudoTransition : 1;
  uint KernelSoftReboot : 1;
  uint DirectedDripsTransition : 1;
  uint Reserved2 : 8;
};

union _union_195 {
  struct _struct_196 field0;
  ULONG ContextAsUlong;
};

struct _SYSTEM_POWER_STATE_CONTEXT {
  union _union_195 field0_0x0;
};

union _union_243 {
  ULONG SystemContext;
  SYSTEM_POWER_STATE_CONTEXT SystemPowerStateContext;
};

struct _struct_121 {
  uchar Abandoned : 1;
  uchar DisableIncrement : 1;
  uchar QueueReservedControlFlags : 6;
};

union _union_120 {
  UCHAR QueueControlFlags;
  struct _struct_121 field1;
};

struct _struct_126 {
  uchar ActiveDR7 : 1;
  uchar Instrumented : 1;
  uchar Minimal : 1;
  uchar Reserved4 : 3;
  uchar UmsScheduled : 1;
  uchar UmsPrimary : 1;
};

union _union_125 {
  UCHAR DebugActive;
  struct _struct_126 field1;
};

struct _VPB {
  CSHORT Type;
  CSHORT Size;
  USHORT Flags;
  USHORT VolumeLabelLength;
  struct _DEVICE_OBJECT *DeviceObject;
  struct _DEVICE_OBJECT *RealDevice;
  ULONG SerialNumber;
  ULONG ReferenceCount;
  WCHAR VolumeLabel[32];
};

union _union_140 {
  NTSTATUS Status;
  PVOID Pointer;
};

struct _struct_97 {
  longlong Reserved : 8;
  longlong Hint : 56;
};

union _union_96 {
  BOOLEAN Busy;
  struct _struct_97 field1;
};

struct _KDEVICE_QUEUE {
  CSHORT Type;
  CSHORT Size;
  LIST_ENTRY DeviceListHead;
  KSPIN_LOCK Lock;
  union _union_96 field4_0x20;
};

struct _struct_105 {
  UCHAR Type;
  UCHAR Importance;
  USHORT Number;
};

union _union_104 {
  ULONG TargetInfoAsUlong;
  struct _struct_105 field1;
};

struct _SINGLE_LIST_ENTRY {
  struct _SINGLE_LIST_ENTRY *Next;
};

struct _KDPC {
  union _union_104 field0_0x0;
  SINGLE_LIST_ENTRY DpcListEntry;
  KAFFINITY ProcessorHistory;
  PKDEFERRED_ROUTINE DeferredRoutine;
  PVOID DeferredContext;
  PVOID SystemArgument1;
  PVOID SystemArgument2;
  PVOID DpcData;
};

struct _struct_127 {
  UCHAR MutantType;
  UCHAR MutantSize;
  BOOLEAN DpcActive;
  UCHAR MutantReserved;
};

struct _struct_115 {
  uchar Index : 6;
  uchar Inserted : 1;
  uchar Expired : 1;
};

union _union_114 {
  UCHAR TimerMiscFlags;
  struct _struct_115 field1;
};

struct _struct_113 {
  uchar Absolute : 1;
  uchar Wake : 1;
  uchar EncodedTolerableDelay : 6;
};

union _union_112 {
  UCHAR TimerControlFlags;
  struct _struct_113 field1;
};

struct _struct_111 {
  UCHAR TimerType;
  union _union_112 field1_0x1;
  UCHAR Hand;
  union _union_114 field3_0x3;
};

struct _struct_110 {
  UCHAR Type;
  UCHAR Signalling;
  UCHAR Size;
  UCHAR Reserved1;
};

struct _struct_122 {
  UCHAR ThreadType;
  UCHAR ThreadReserved;
  union _union_123 field2_0x2;
  union _union_125 field3_0x3;
};

struct _struct_119 {
  UCHAR QueueType;
  union _union_120 field1_0x1;
  UCHAR QueueSize;
  UCHAR QueueReserved;
};

union _union_109 {
  LONG Lock;
  LONG LockNV;
};

struct _struct_118 {
  uchar Timer2Inserted : 1;
  uchar Timer2Expiring : 1;
  uchar Timer2CancelPending : 1;
  uchar Timer2SetPending : 1;
  uchar Timer2Running : 1;
  uchar Timer2Disabled : 1;
  uchar Timer2ReservedFlags : 2;
};

union _union_117 {
  UCHAR Timer2Flags;
  struct _struct_118 field1;
};

struct _struct_116 {
  UCHAR Timer2Type;
  union _union_117 field1_0x1;
  UCHAR Timer2ComponentId;
  UCHAR Timer2RelativeId;
};

union _union_108 {
  union _union_109 field0;
  struct _struct_110 field1;
  struct _struct_111 field2;
  struct _struct_116 field3;
  struct _struct_119 field4;
  struct _struct_122 field5;
  struct _struct_127 field6;
};

struct _DISPATCHER_HEADER {
  union _union_108 field0_0x0;
  LONG SignalState;
  LIST_ENTRY WaitListHead;
};

struct _KEVENT {
  DISPATCHER_HEADER Header;
};

struct _KDEVICE_QUEUE_ENTRY {
  LIST_ENTRY DeviceListEntry;
  ULONG SortKey;
  BOOLEAN Inserted;
};

struct _struct_93 {
  LIST_ENTRY DmaWaitEntry;
  ULONG NumberOfChannels;
  uint SyncCallback : 1;
  uint DmaContext : 1;
  uint ZeroMapRegisters : 1;
  uint Reserved : 9;
  uint NumberOfRemapPages : 20;
};

union _union_92 {
  KDEVICE_QUEUE_ENTRY WaitQueueEntry;
  struct _struct_93 field1;
};

struct _WAIT_CONTEXT_BLOCK {
  union _union_92 field0_0x0;
  PDRIVER_CONTROL DeviceRoutine;
  PVOID DeviceContext;
  ULONG NumberOfMapRegisters;
  PVOID DeviceObject;
  PVOID CurrentIrp;
  PKDPC BufferChainingDpc;
};

union _union_136 {
  LIST_ENTRY ListEntry;
  WAIT_CONTEXT_BLOCK Wcb;
};

struct _DEVICE_OBJECT {
  CSHORT Type;
  USHORT Size;
  LONG ReferenceCount;
  struct _DRIVER_OBJECT *DriverObject;
  struct _DEVICE_OBJECT *NextDevice;
  struct _DEVICE_OBJECT *AttachedDevice;
  struct _IRP *CurrentIrp;
  PIO_TIMER Timer;
  ULONG Flags;
  ULONG Characteristics;
  PVPB Vpb;
  PVOID DeviceExtension;
  ULONG DeviceType;
  CCHAR StackSize;
  union _union_136 Queue;
  ULONG AlignmentRequirement;
  KDEVICE_QUEUE DeviceQueue;
  KDPC Dpc;
  ULONG ActiveThreadCount;
  PSECURITY_DESCRIPTOR SecurityDescriptor;
  KEVENT DeviceLock;
  USHORT SectorSize;
  USHORT Spare1;
  struct _DEVOBJ_EXTENSION *DeviceObjectExtension;
  PVOID Reserved;
};

struct _struct_385 {
  uint IoPriorityBoosted : 1;
  uint OwnerReferenced : 1;
  uint IoQoSPriorityBoosted : 1;
  uint OwnerCount : 29;
};

union _union_384 {
  struct _struct_385 field0;
  ULONG TableSize;
};

struct _OWNER_ENTRY {
  ERESOURCE_THREAD OwnerThread;
  union _union_384 field1_0x8;
};

struct _struct_209 {
  ULONG Length;
  PUNICODE_STRING FileName;
  FILE_INFORMATION_CLASS FileInformationClass;
  ULONG FileIndex;
};

struct _struct_204 {
  PIO_SECURITY_CONTEXT SecurityContext;
  ULONG Options;
  USHORT FileAttributes;
  USHORT ShareAccess;
  ULONG EaLength;
};

struct _struct_208 {
  ULONG Length;
  ULONG Key;
  ULONG Flags;
  LARGE_INTEGER ByteOffset;
};

struct _FAST_IO_DISPATCH {
  ULONG SizeOfFastIoDispatch;
  PFAST_IO_CHECK_IF_POSSIBLE FastIoCheckIfPossible;
  PFAST_IO_READ FastIoRead;
  PFAST_IO_WRITE FastIoWrite;
  PFAST_IO_QUERY_BASIC_INFO FastIoQueryBasicInfo;
  PFAST_IO_QUERY_STANDARD_INFO FastIoQueryStandardInfo;
  PFAST_IO_LOCK FastIoLock;
  PFAST_IO_UNLOCK_SINGLE FastIoUnlockSingle;
  PFAST_IO_UNLOCK_ALL FastIoUnlockAll;
  PFAST_IO_UNLOCK_ALL_BY_KEY FastIoUnlockAllByKey;
  PFAST_IO_DEVICE_CONTROL FastIoDeviceControl;
  PFAST_IO_ACQUIRE_FILE AcquireFileForNtCreateSection;
  PFAST_IO_RELEASE_FILE ReleaseFileForNtCreateSection;
  PFAST_IO_DETACH_DEVICE FastIoDetachDevice;
  PFAST_IO_QUERY_NETWORK_OPEN_INFO FastIoQueryNetworkOpenInfo;
  PFAST_IO_ACQUIRE_FOR_MOD_WRITE AcquireForModWrite;
  PFAST_IO_MDL_READ MdlRead;
  PFAST_IO_MDL_READ_COMPLETE MdlReadComplete;
  PFAST_IO_PREPARE_MDL_WRITE PrepareMdlWrite;
  PFAST_IO_MDL_WRITE_COMPLETE MdlWriteComplete;
  PFAST_IO_READ_COMPRESSED FastIoReadCompressed;
  PFAST_IO_WRITE_COMPRESSED FastIoWriteCompressed;
  PFAST_IO_MDL_READ_COMPLETE_COMPRESSED MdlReadCompleteCompressed;
  PFAST_IO_MDL_WRITE_COMPLETE_COMPRESSED MdlWriteCompleteCompressed;
  PFAST_IO_QUERY_OPEN FastIoQueryOpen;
  PFAST_IO_RELEASE_FOR_MOD_WRITE ReleaseForModWrite;
  PFAST_IO_ACQUIRE_FOR_CCFLUSH AcquireForCcFlush;
  PFAST_IO_RELEASE_FOR_CCFLUSH ReleaseForCcFlush;
};

struct _struct_207 {
  ULONG Length;
  ULONG Key;
  ULONG Flags;
  LARGE_INTEGER ByteOffset;
};

struct _struct_206 {
  PIO_SECURITY_CONTEXT SecurityContext;
  ULONG Options;
  USHORT Reserved;
  USHORT ShareAccess;
  PMAILSLOT_CREATE_PARAMETERS Parameters;
};

struct _struct_205 {
  PIO_SECURITY_CONTEXT SecurityContext;
  ULONG Options;
  USHORT Reserved;
  USHORT ShareAccess;
  PNAMED_PIPE_CREATE_PARAMETERS Parameters;
};

struct _struct_164 {
  PVOID DriverContext[4];
};

union _union_163 {
  KDEVICE_QUEUE_ENTRY DeviceQueueEntry;
  struct _struct_164 field1;
};

union _union_166 {
  struct _IO_STACK_LOCATION *CurrentStackLocation;
  ULONG PacketType;
};

struct _struct_165 {
  LIST_ENTRY ListEntry;
  union _union_166 field1_0x10;
};

struct _struct_162 {
  union _union_163 field0_0x0;
  PETHREAD Thread;
  PCHAR AuxiliaryBuffer;
  struct _struct_165 field3_0x30;
  PFILE_OBJECT OriginalFileObject;
};

struct _DRIVER_OBJECT {
  CSHORT Type;
  CSHORT Size;
  PDEVICE_OBJECT DeviceObject;
  ULONG Flags;
  PVOID DriverStart;
  ULONG DriverSize;
  PVOID DriverSection;
  PDRIVER_EXTENSION DriverExtension;
  struct UNICODE_STRING DriverName;
  PUNICODE_STRING HardwareDatabase;
  PFAST_IO_DISPATCH FastIoDispatch;
  PDRIVER_INITIALIZE DriverInit;
  PDRIVER_STARTIO DriverStartIo;
  PDRIVER_UNLOAD DriverUnload;
  PDRIVER_DISPATCH MajorFunction[28];
};

struct _NAMED_PIPE_CREATE_PARAMETERS {
  ULONG NamedPipeType;
  ULONG ReadMode;
  ULONG CompletionMode;
  ULONG MaximumInstances;
  ULONG InboundQuota;
  ULONG OutboundQuota;
  LARGE_INTEGER DefaultTimeout;
  BOOLEAN TimeoutSpecified;
};

union _POWER_STATE {
  SYSTEM_POWER_STATE SystemState;
  DEVICE_POWER_STATE DeviceState;
};

struct _IO_COMPLETION_CONTEXT {
  PVOID Port;
  PVOID Key;
};

struct _MAILSLOT_CREATE_PARAMETERS {
  ULONG MailslotQuota;
  ULONG MaximumMessageSize;
  LARGE_INTEGER ReadTimeout;
  BOOLEAN TimeoutSpecified;
};

struct _DRIVER_EXTENSION {
  struct _DRIVER_OBJECT *DriverObject;
  PDRIVER_ADD_DEVICE AddDevice;
  ULONG Count;
  struct UNICODE_STRING ServiceKeyName;
};

struct _SID_IDENTIFIER_AUTHORITY {
  BYTE Value[6];
};

struct _struct_389 {
  UCHAR ReservedLowFlags;
  UCHAR WaiterPriority;
};

struct _struct_237 {
  BUS_QUERY_ID_TYPE IdType;
};

struct _struct_236 {
  BOOLEAN Lock;
};

struct _struct_235 {
  ULONG WhichSpace;
  PVOID Buffer;
  ULONG Offset;
  ULONG Length;
};

struct _struct_234 {
  PIO_RESOURCE_REQUIREMENTS_LIST IoResourceRequirementList;
};

union _union_326 {
  ULONG InternalStatus;
  ULONG QueueSortKey;
  ULONG LinkTimeoutValue;
};

struct _struct_239 {
  BOOLEAN InPath;
  BOOLEAN Reserved[3];
  DEVICE_USAGE_NOTIFICATION_TYPE Type;
};

struct _struct_238 {
  DEVICE_TEXT_TYPE DeviceTextType;
  LCID LocaleId;
};

struct _struct_233 {
  PDEVICE_CAPABILITIES Capabilities;
};

struct _struct_220 {
  ULONG OutputBufferLength;
  ULONG InputBufferLength;
  ULONG FsControlCode;
  PVOID Type3InputBuffer;
};

struct _struct_221 {
  PLARGE_INTEGER Length;
  ULONG Key;
  LARGE_INTEGER ByteOffset;
};

struct _struct_222 {
  ULONG OutputBufferLength;
  ULONG InputBufferLength;
  ULONG IoControlCode;
  PVOID Type3InputBuffer;
};

struct _struct_227 {
  struct _SCSI_REQUEST_BLOCK *Srb;
};

struct _struct_210 {
  ULONG Length;
  ULONG CompletionFilter;
};

struct _struct_218 {
  ULONG Length;
  FS_INFORMATION_CLASS FsInformationClass;
};

struct _struct_219 {
  ULONG Length;
  FS_INFORMATION_CLASS FsInformationClass;
};

struct _struct_215 {
  BOOLEAN ReplaceIfExists;
  BOOLEAN AdvanceOnly;
};

union _union_214 {
  struct _struct_215 field0;
  ULONG ClusterCount;
  HANDLE DeleteHandle;
};

struct _struct_213 {
  ULONG Length;
  FILE_INFORMATION_CLASS FileInformationClass;
  PFILE_OBJECT FileObject;
  union _union_214 field3_0x10;
};

struct _struct_241 {
  PPOWER_SEQUENCE PowerSequence;
};

struct _struct_244 {
  PCM_RESOURCE_LIST AllocatedResources;
  PCM_RESOURCE_LIST AllocatedResourcesTranslated;
};

struct _struct_230 {
  ULONG Length;
};

struct _struct_224 {
  SECURITY_INFORMATION SecurityInformation;
  PSECURITY_DESCRIPTOR SecurityDescriptor;
};

struct _struct_226 {
  PVPB Vpb;
  PDEVICE_OBJECT DeviceObject;
};

struct _struct_216 {
  ULONG Length;
  PVOID EaList;
  ULONG EaListLength;
  ULONG EaIndex;
};

struct _struct_212 {
  ULONG Length;
  FILE_INFORMATION_CLASS FileInformationClass;
};

struct _struct_242 {
  union _union_243 field0_0x0;
  POWER_STATE_TYPE Type;
  POWER_STATE State;
  POWER_ACTION ShutdownType;
};

struct _struct_240 {
  SYSTEM_POWER_STATE PowerState;
};

struct _struct_245 {
  ULONG_PTR ProviderId;
  PVOID DataPath;
  ULONG BufferSize;
  PVOID Buffer;
};

struct _struct_231 {
  DEVICE_RELATION_TYPE Type;
};

struct _struct_229 {
  ULONG Length;
  PSID StartSid;
  PFILE_GET_QUOTA_INFORMATION SidList;
  ULONG SidListLength;
};

struct _struct_225 {
  PVPB Vpb;
  PDEVICE_OBJECT DeviceObject;
};

struct _struct_217 {
  ULONG Length;
};

struct _struct_246 {
  PVOID Argument1;
  PVOID Argument2;
  PVOID Argument3;
  PVOID Argument4;
};

struct _struct_232 {
  GUID *InterfaceType;
  USHORT Size;
  USHORT Version;
  PINTERFACE Interface;
  PVOID InterfaceSpecificData;
};

struct _struct_223 {
  SECURITY_INFORMATION SecurityInformation;
  ULONG Length;
};

struct _struct_211 {
  ULONG Length;
  ULONG CompletionFilter;
  DIRECTORY_NOTIFY_INFORMATION_CLASS DirectoryNotifyInformationClass;
};

union _union_203 {
  struct _struct_204 Create;
  struct _struct_205 CreatePipe;
  struct _struct_206 CreateMailslot;
  struct _struct_207 Read;
  struct _struct_208 Write;
  struct _struct_209 QueryDirectory;
  struct _struct_210 NotifyDirectory;
  struct _struct_211 NotifyDirectoryEx;
  struct _struct_212 QueryFile;
  struct _struct_213 SetFile;
  struct _struct_216 QueryEa;
  struct _struct_217 SetEa;
  struct _struct_218 QueryVolume;
  struct _struct_219 SetVolume;
  struct _struct_220 FileSystemControl;
  struct _struct_221 LockControl;
  struct _struct_222 DeviceIoControl;
  struct _struct_223 QuerySecurity;
  struct _struct_224 SetSecurity;
  struct _struct_225 MountVolume;
  struct _struct_226 VerifyVolume;
  struct _struct_227 Scsi;
  struct _struct_229 QueryQuota;
  struct _struct_230 SetQuota;
  struct _struct_231 QueryDeviceRelations;
  struct _struct_232 QueryInterface;
  struct _struct_233 DeviceCapabilities;
  struct _struct_234 FilterResourceRequirements;
  struct _struct_235 ReadWriteConfig;
  struct _struct_236 SetLock;
  struct _struct_237 QueryId;
  struct _struct_238 QueryDeviceText;
  struct _struct_239 UsageNotification;
  struct _struct_240 WaitWake;
  struct _struct_241 PowerSequence;
  struct _struct_242 Power;
  struct _struct_244 StartDevice;
  struct _struct_245 WMI;
  struct _struct_246 Others;
};

struct _struct_342 {
  ULONG Data[3];
};

struct _struct_336 {
  ULONG Length;
  ULONG Alignment;
  PHYSICAL_ADDRESS MinimumAddress;
  PHYSICAL_ADDRESS MaximumAddress;
};

struct _struct_338 {
  ULONG MinimumVector;
  ULONG MaximumVector;
  IRQ_DEVICE_POLICY AffinityPolicy;
  IRQ_PRIORITY PriorityPolicy;
  KAFFINITY TargetedProcessors;
};

struct _struct_347 {
  ULONG Length64;
  ULONG Alignment64;
  PHYSICAL_ADDRESS MinimumAddress;
  PHYSICAL_ADDRESS MaximumAddress;
};

struct _struct_345 {
  ULONG Length40;
  ULONG Alignment40;
  PHYSICAL_ADDRESS MinimumAddress;
  PHYSICAL_ADDRESS MaximumAddress;
};

struct _struct_340 {
  ULONG RequestLine;
  ULONG Reserved;
  ULONG Channel;
  ULONG TransferWidth;
};

struct _struct_348 {
  UCHAR Class;
  UCHAR Type;
  UCHAR Reserved1;
  UCHAR Reserved2;
  ULONG IdLowPart;
  ULONG IdHighPart;
};

struct _struct_339 {
  ULONG MinimumChannel;
  ULONG MaximumChannel;
};

struct _struct_346 {
  ULONG Length48;
  ULONG Alignment48;
  PHYSICAL_ADDRESS MinimumAddress;
  PHYSICAL_ADDRESS MaximumAddress;
};

struct _struct_343 {
  ULONG Length;
  ULONG MinBusNumber;
  ULONG MaxBusNumber;
  ULONG Reserved;
};

struct _struct_341 {
  ULONG Length;
  ULONG Alignment;
  PHYSICAL_ADDRESS MinimumAddress;
  PHYSICAL_ADDRESS MaximumAddress;
};

struct _struct_344 {
  ULONG Priority;
  ULONG Reserved1;
  ULONG Reserved2;
};

struct _struct_337 {
  ULONG Length;
  ULONG Alignment;
  PHYSICAL_ADDRESS MinimumAddress;
  PHYSICAL_ADDRESS MaximumAddress;
};

union _union_335 {
  struct _struct_336 Port;
  struct _struct_337 Memory;
  struct _struct_338 Interrupt;
  struct _struct_339 Dma;
  struct _struct_340 DmaV3;
  struct _struct_341 Generic;
  struct _struct_342 DevicePrivate;
  struct _struct_343 BusNumber;
  struct _struct_344 ConfigData;
  struct _struct_345 Memory40;
  struct _struct_346 Memory48;
  struct _struct_347 Memory64;
  struct _struct_348 Connection;
};

struct _IO_RESOURCE_DESCRIPTOR {
  UCHAR Option;
  UCHAR Type;
  UCHAR ShareDisposition;
  UCHAR Spare1;
  USHORT Flags;
  USHORT Spare2;
  union _union_335 u;
};

struct _IO_RESOURCE_LIST {
  USHORT Version;
  USHORT Revision;
  ULONG Count;
  IO_RESOURCE_DESCRIPTOR Descriptors[1];
};

struct _IO_RESOURCE_REQUIREMENTS_LIST {
  ULONG ListSize;
  INTERFACE_TYPE InterfaceType;
  ULONG BusNumber;
  ULONG SlotNumber;
  ULONG Reserved[3];
  ULONG AlternativeLists;
  IO_RESOURCE_LIST List[1];
};

struct _KTHREAD {};

union _union_156 {
  struct _IRP *MasterIrp;
  LONG IrpCount;
  PVOID SystemBuffer;
};

struct _KAPC {
  UCHAR Type;
  UCHAR SpareByte0;
  UCHAR Size;
  UCHAR SpareByte1;
  ULONG SpareLong0;
  struct _KTHREAD *Thread;
  LIST_ENTRY ApcListEntry;
  PVOID Reserved[3];
  PVOID NormalContext;
  PVOID SystemArgument1;
  PVOID SystemArgument2;
  CCHAR ApcStateIndex;
  KPROCESSOR_MODE ApcMode;
  BOOLEAN Inserted;
};

union _union_161 {
  struct _struct_162 Overlay;
  KAPC Apc;
  PVOID CompletionKey;
};

union _union_158 {
  struct _struct_159 AsynchronousParameters;
  LARGE_INTEGER AllocationSize;
};

struct _IO_STATUS_BLOCK {
  union _union_140 field0_0x0;
  ULONG_PTR Information;
};

struct _IRP {
  CSHORT Type;
  USHORT Size;
  PMDL MdlAddress;
  ULONG Flags;
  union _union_156 AssociatedIrp;
  LIST_ENTRY ThreadListEntry;
  IO_STATUS_BLOCK IoStatus;
  KPROCESSOR_MODE RequestorMode;
  BOOLEAN PendingReturned;
  CHAR StackCount;
  CHAR CurrentLocation;
  BOOLEAN Cancel;
  KIRQL CancelIrql;
  CCHAR ApcEnvironment;
  UCHAR AllocationFlags;
  PIO_STATUS_BLOCK UserIosb;
  PKEVENT UserEvent;
  union _union_158 Overlay;
  PDRIVER_CANCEL CancelRoutine;
  PVOID UserBuffer;
  union _union_161 Tail;
};

struct _EPROCESS {};

struct _IO_TIMER {};

struct _SID {
  BYTE Revision;
  BYTE SubAuthorityCount;
  SID_IDENTIFIER_AUTHORITY IdentifierAuthority;
  DWORD SubAuthority[1];
};

struct _FILE_GET_QUOTA_INFORMATION {
  ULONG NextEntryOffset;
  ULONG SidLength;
  SID Sid;
};

struct _KPROCESS {};

struct _FILE_BASIC_INFORMATION {
  LARGE_INTEGER CreationTime;
  LARGE_INTEGER LastAccessTime;
  LARGE_INTEGER LastWriteTime;
  LARGE_INTEGER ChangeTime;
  ULONG FileAttributes;
};

union _union_390 {
  PVOID Address;
  ULONG_PTR CreatorBackTraceIndex;
};

struct _FILE_OBJECT {
  CSHORT Type;
  CSHORT Size;
  PDEVICE_OBJECT DeviceObject;
  PVPB Vpb;
  PVOID FsContext;
  PVOID FsContext2;
  PSECTION_OBJECT_POINTERS SectionObjectPointer;
  PVOID PrivateCacheMap;
  NTSTATUS FinalStatus;
  struct _FILE_OBJECT *RelatedFileObject;
  BOOLEAN LockOperation;
  BOOLEAN DeletePending;
  BOOLEAN ReadAccess;
  BOOLEAN WriteAccess;
  BOOLEAN DeleteAccess;
  BOOLEAN SharedRead;
  BOOLEAN SharedWrite;
  BOOLEAN SharedDelete;
  ULONG Flags;
  struct UNICODE_STRING FileName;
  LARGE_INTEGER CurrentByteOffset;
  ULONG Waiters;
  ULONG Busy;
  PVOID LastLock;
  KEVENT Lock;
  KEVENT Event;
  PIO_COMPLETION_CONTEXT CompletionContext;
  KSPIN_LOCK IrpListLock;
  LIST_ENTRY IrpList;
  PVOID FileObjectExtension;
};

struct _SECURITY_QUALITY_OF_SERVICE {
  DWORD Length;
  SECURITY_IMPERSONATION_LEVEL ImpersonationLevel;
  SECURITY_CONTEXT_TRACKING_MODE ContextTrackingMode;
  BOOLEAN EffectiveOnly;
};

union _union_388 {
  USHORT Flag;
  struct _struct_389 field1;
};

struct _ERESOURCE {
  LIST_ENTRY SystemResourcesList;
  POWNER_ENTRY OwnerTable;
  SHORT ActiveCount;
  union _union_388 field3_0x1a;
  PVOID SharedWaiters;
  PVOID ExclusiveWaiters;
  OWNER_ENTRY OwnerEntry;
  ULONG ActiveEntries;
  ULONG ContentionCount;
  ULONG NumberOfSharedWaiters;
  ULONG NumberOfExclusiveWaiters;
  PVOID Reserved2;
  union _union_390 field12_0x58;
  KSPIN_LOCK SpinLock;
};

struct _INTERFACE {
  USHORT Size;
  USHORT Version;
  PVOID Context;
  PINTERFACE_REFERENCE InterfaceReference;
  PINTERFACE_DEREFERENCE InterfaceDereference;
};

struct _POWER_SEQUENCE {
  ULONG SequenceD1;
  ULONG SequenceD2;
  ULONG SequenceD3;
};

struct _IO_STACK_LOCATION {
  UCHAR MajorFunction;
  UCHAR MinorFunction;
  UCHAR Flags;
  UCHAR Control;
  union _union_203 Parameters;
  PDEVICE_OBJECT DeviceObject;
  PFILE_OBJECT FileObject;
  PIO_COMPLETION_ROUTINE CompletionRoutine;
  PVOID Context;
};

struct _DEVOBJ_EXTENSION {
  CSHORT Type;
  USHORT Size;
  PDEVICE_OBJECT DeviceObject;
  ULONG PowerFlags;
  struct _DEVICE_OBJECT_POWER_EXTENSION *Dope;
  ULONG ExtensionFlags;
  PVOID DeviceNode;
  PDEVICE_OBJECT AttachedTo;
  LONG StartIoCount;
  LONG StartIoKey;
  ULONG StartIoFlags;
  PVPB Vpb;
  PVOID DependencyNode;
  PVOID InterruptContext;
  PVOID VerifierContext;
};

struct _SECTION_OBJECT_POINTERS {
  PVOID DataSectionObject;
  PVOID SharedCacheMap;
  PVOID ImageSectionObject;
};

struct _MDL {
  struct _MDL *Next;
  CSHORT Size;
  CSHORT MdlFlags;
  struct _EPROCESS *Process;
  PVOID MappedSystemVa;
  PVOID StartVa;
  ULONG ByteCount;
  ULONG ByteOffset;
};

struct _FILE_NETWORK_OPEN_INFORMATION {
  LARGE_INTEGER CreationTime;
  LARGE_INTEGER LastAccessTime;
  LARGE_INTEGER LastWriteTime;
  LARGE_INTEGER ChangeTime;
  LARGE_INTEGER AllocationSize;
  LARGE_INTEGER EndOfFile;
  ULONG FileAttributes;
};

struct _SCSI_REQUEST_BLOCK {
  USHORT Length;
  UCHAR Function;
  UCHAR SrbStatus;
  UCHAR ScsiStatus;
  UCHAR PathId;
  UCHAR TargetId;
  UCHAR Lun;
  UCHAR QueueTag;
  UCHAR QueueAction;
  UCHAR CdbLength;
  UCHAR SenseInfoBufferLength;
  ULONG SrbFlags;
  ULONG DataTransferLength;
  ULONG TimeOutValue;
  PVOID DataBuffer;
  PVOID SenseInfoBuffer;
  struct _SCSI_REQUEST_BLOCK *NextSrb;
  PVOID OriginalRequest;
  PVOID SrbExtension;
  union _union_326 field19_0x40;
  ULONG Reserved;
  UCHAR Cdb[16];
};

typedef struct _DOT11D_CONTEXT _DOT11D_CONTEXT, *P_DOT11D_CONTEXT;

struct _DOT11D_CONTEXT {
  UCHAR Reserved[4416];
};

typedef struct _EVENT_DATA_DESCRIPTOR _EVENT_DATA_DESCRIPTOR,
    *P_EVENT_DATA_DESCRIPTOR;

typedef union _union_72 _union_72, *P_union_72;

typedef struct _struct_73 _struct_73, *P_struct_73;

struct _struct_73 {
  UCHAR Type;
  UCHAR Reserved1;
  USHORT Reserved2;
};

union _union_72 {
  ULONG Reserved;
  struct _struct_73 field1;
};

struct _EVENT_DATA_DESCRIPTOR {
  ULONGLONG Ptr;
  ULONG Size;
  union _union_72 field2_0xc;
};

typedef struct _EVENT_DESCRIPTOR _EVENT_DESCRIPTOR, *P_EVENT_DESCRIPTOR;

struct _EVENT_DESCRIPTOR {
  USHORT Id;
  UCHAR Version;
  UCHAR Channel;
  UCHAR Level;
  UCHAR Opcode;
  USHORT Task;
  ULONGLONG Keyword;
};

typedef struct _EVENT_FILTER_DESCRIPTOR _EVENT_FILTER_DESCRIPTOR,
    *P_EVENT_FILTER_DESCRIPTOR;

struct _EVENT_FILTER_DESCRIPTOR {
  ULONGLONG Ptr;
  ULONG Size;
  ULONG Type;
};

typedef struct _EXT_PWR_INFO_CONTEXT _EXT_PWR_INFO_CONTEXT,
    *P_EXT_PWR_INFO_CONTEXT;

struct _EXT_PWR_INFO_CONTEXT {
  uchar Reserved[112];
};

typedef struct _GUID _GUID, *P_GUID;

struct _GUID {
  uint Data1;
  ushort Data2;
  ushort Data3;
  uchar Data4[8];
};

typedef struct _IO_CSQ _IO_CSQ, *P_IO_CSQ;

typedef void(IO_CSQ_INSERT_IRP)(struct _IO_CSQ *, PIRP);

typedef IO_CSQ_INSERT_IRP *PIO_CSQ_INSERT_IRP;

typedef struct _IO_CSQ *PIO_CSQ;

typedef void(IO_CSQ_REMOVE_IRP)(PIO_CSQ, PIRP);

typedef IO_CSQ_REMOVE_IRP *PIO_CSQ_REMOVE_IRP;

typedef PIRP(IO_CSQ_PEEK_NEXT_IRP)(PIO_CSQ, PIRP, PVOID);

typedef IO_CSQ_PEEK_NEXT_IRP *PIO_CSQ_PEEK_NEXT_IRP;

typedef KIRQL *PKIRQL;

typedef void(IO_CSQ_ACQUIRE_LOCK)(PIO_CSQ, PKIRQL);

typedef IO_CSQ_ACQUIRE_LOCK *PIO_CSQ_ACQUIRE_LOCK;

typedef void(IO_CSQ_RELEASE_LOCK)(PIO_CSQ, KIRQL);

typedef IO_CSQ_RELEASE_LOCK *PIO_CSQ_RELEASE_LOCK;

typedef void(IO_CSQ_COMPLETE_CANCELED_IRP)(PIO_CSQ, PIRP);

typedef IO_CSQ_COMPLETE_CANCELED_IRP *PIO_CSQ_COMPLETE_CANCELED_IRP;

struct _IO_CSQ {
  ULONG Type;
  PIO_CSQ_INSERT_IRP CsqInsertIrp;
  PIO_CSQ_REMOVE_IRP CsqRemoveIrp;
  PIO_CSQ_PEEK_NEXT_IRP CsqPeekNextIrp;
  PIO_CSQ_ACQUIRE_LOCK CsqAcquireLock;
  PIO_CSQ_RELEASE_LOCK CsqReleaseLock;
  PIO_CSQ_COMPLETE_CANCELED_IRP CsqCompleteCanceledIrp;
  PVOID ReservePointer;
};

typedef struct _IO_INTERRUPT_MESSAGE_INFO _IO_INTERRUPT_MESSAGE_INFO,
    *P_IO_INTERRUPT_MESSAGE_INFO;

typedef struct _IO_INTERRUPT_MESSAGE_INFO_ENTRY
    _IO_INTERRUPT_MESSAGE_INFO_ENTRY,
    *P_IO_INTERRUPT_MESSAGE_INFO_ENTRY;

typedef struct _IO_INTERRUPT_MESSAGE_INFO_ENTRY IO_INTERRUPT_MESSAGE_INFO_ENTRY;

typedef struct _KINTERRUPT _KINTERRUPT, *P_KINTERRUPT;

typedef struct _KINTERRUPT *PKINTERRUPT;

typedef enum _KINTERRUPT_MODE {
  LevelSensitive = 0,
  Latched = 1
} _KINTERRUPT_MODE;

typedef enum _KINTERRUPT_MODE KINTERRUPT_MODE;

typedef enum _KINTERRUPT_POLARITY {
  InterruptPolarityUnknown = 0,
  InterruptActiveHigh = 1,
  InterruptRisingEdge = 1,
  InterruptActiveLow = 2,
  InterruptFallingEdge = 2
} _KINTERRUPT_POLARITY;

typedef enum _KINTERRUPT_POLARITY KINTERRUPT_POLARITY;

struct _IO_INTERRUPT_MESSAGE_INFO_ENTRY {
  PHYSICAL_ADDRESS MessageAddress;
  KAFFINITY TargetProcessorSet;
  PKINTERRUPT InterruptObject;
  ULONG MessageData;
  ULONG Vector;
  KIRQL Irql;
  KINTERRUPT_MODE Mode;
  KINTERRUPT_POLARITY Polarity;
};

struct _KINTERRUPT {};

struct _IO_INTERRUPT_MESSAGE_INFO {
  KIRQL UnifiedIrql;
  ULONG MessageCount;
  IO_INTERRUPT_MESSAGE_INFO_ENTRY MessageInfo[1];
};

typedef struct _NDIS_CONFIGURATION_OBJECT _NDIS_CONFIGURATION_OBJECT,
    *P_NDIS_CONFIGURATION_OBJECT;

typedef struct NDIS_OBJECT_HEADER NDIS_OBJECT_HEADER, *PNDIS_OBJECT_HEADER;

typedef PVOID NDIS_HANDLE;

struct NDIS_OBJECT_HEADER {
  uchar Type;
  uchar Revision;
  ushort Size;
};

struct _NDIS_CONFIGURATION_OBJECT {
  struct NDIS_OBJECT_HEADER Header;
  NDIS_HANDLE NdisHandle;
  ULONG Flags;
};

typedef struct _NDIS_CONFIGURATION_PARAMETER _NDIS_CONFIGURATION_PARAMETER,
    *P_NDIS_CONFIGURATION_PARAMETER;

typedef enum _NDIS_PARAMETER_TYPE {
  NdisParameterInteger = 0,
  NdisParameterHexInteger = 1,
  NdisParameterString = 2,
  NdisParameterMultiString = 3,
  NdisParameterBinary = 4
} _NDIS_PARAMETER_TYPE;

typedef enum _NDIS_PARAMETER_TYPE NDIS_PARAMETER_TYPE;

typedef union _union_408 _union_408, *P_union_408;

typedef struct UNICODE_STRING NDIS_STRING;

typedef struct $2F642FF65A2C0B5567E803A6696CABCC BINARY_DATA;

union _union_408 {
  ULONG IntegerData;
  NDIS_STRING StringData;
  BINARY_DATA BinaryData;
};

struct _NDIS_CONFIGURATION_PARAMETER {
  NDIS_PARAMETER_TYPE ParameterType;
  union _union_408 ParameterData;
};

typedef struct _NDIS_DEVICE_OBJECT_ATTRIBUTES _NDIS_DEVICE_OBJECT_ATTRIBUTES,
    *P_NDIS_DEVICE_OBJECT_ATTRIBUTES;

typedef struct UNICODE_STRING *PNDIS_STRING;

typedef struct UNICODE_STRING *PCUNICODE_STRING;

typedef GUID *LPCGUID;

struct _NDIS_DEVICE_OBJECT_ATTRIBUTES {
  struct NDIS_OBJECT_HEADER Header;
  PNDIS_STRING DeviceName;
  PNDIS_STRING SymbolicName;
  PDRIVER_DISPATCH *MajorFunctions;
  ULONG ExtensionSize;
  PCUNICODE_STRING DefaultSDDLString;
  LPCGUID DeviceClassGuid;
};

typedef struct _NDIS_EVENT _NDIS_EVENT, *P_NDIS_EVENT;

struct _NDIS_EVENT {
  KEVENT Event;
};

typedef enum _NDIS_INTERFACE_TYPE {
  NdisInterfaceInternal = 0,
  NdisInterfaceIsa = 1,
  NdisInterfaceEisa = 2,
  NdisInterfaceMca = 3,
  NdisInterfaceTurboChannel = 4,
  NdisInterfacePci = 5,
  NdisInterfacePcMcia = 8,
  NdisInterfaceCBus = 9,
  NdisInterfaceMPIBus = 10,
  NdisInterfaceMPSABus = 11,
  NdisInterfaceProcessorInternal = 12,
  NdisInterfaceInternalPowerBus = 13,
  NdisInterfacePNPISABus = 14,
  NdisInterfacePNPBus = 15,
  NdisInterfaceUSB = 16,
  NdisInterfaceIrda = 17,
  NdisInterface1394 = 18,
  NdisMaximumInterfaceType = 19
} _NDIS_INTERFACE_TYPE;

typedef enum _NDIS_INTERRUPT_TYPE {
  NDIS_CONNECT_LINE_BASED = 1,
  NDIS_CONNECT_MESSAGE_BASED = 2
} _NDIS_INTERRUPT_TYPE;

typedef struct _NDIS_MINIPORT_ADAPTER_REGISTRATION_ATTRIBUTES
    _NDIS_MINIPORT_ADAPTER_REGISTRATION_ATTRIBUTES,
    *P_NDIS_MINIPORT_ADAPTER_REGISTRATION_ATTRIBUTES;

typedef uint UINT;

typedef enum _NDIS_INTERFACE_TYPE NDIS_INTERFACE_TYPE;

struct _NDIS_MINIPORT_ADAPTER_REGISTRATION_ATTRIBUTES {
  struct NDIS_OBJECT_HEADER Header;
  NDIS_HANDLE MiniportAdapterContext;
  ULONG AttributeFlags;
  UINT CheckForHangTimeInSeconds;
  NDIS_INTERFACE_TYPE InterfaceType;
};

typedef struct _NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS
    _NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS,
    *P_NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS;

typedef int NDIS_STATUS;

typedef struct _NDIS_MINIPORT_INIT_PARAMETERS _NDIS_MINIPORT_INIT_PARAMETERS,
    *P_NDIS_MINIPORT_INIT_PARAMETERS;

typedef struct _NDIS_MINIPORT_INIT_PARAMETERS *PNDIS_MINIPORT_INIT_PARAMETERS;

typedef struct _NDIS_WDI_INIT_PARAMETERS _NDIS_WDI_INIT_PARAMETERS,
    *P_NDIS_WDI_INIT_PARAMETERS;

typedef struct _NDIS_WDI_INIT_PARAMETERS *PNDIS_WDI_INIT_PARAMETERS;

typedef struct _NDIS_MINIPORT_ADAPTER_REGISTRATION_ATTRIBUTES
    *PNDIS_MINIPORT_ADAPTER_REGISTRATION_ATTRIBUTES;

typedef NDIS_STATUS(MINIPORT_WDI_ALLOCATE_ADAPTER)(
    NDIS_HANDLE, NDIS_HANDLE, PNDIS_MINIPORT_INIT_PARAMETERS,
    PNDIS_WDI_INIT_PARAMETERS, PNDIS_MINIPORT_ADAPTER_REGISTRATION_ATTRIBUTES);

typedef MINIPORT_WDI_ALLOCATE_ADAPTER *MINIPORT_WDI_ALLOCATE_ADAPTER_HANDLER;

typedef void(MINIPORT_WDI_FREE_ADAPTER)(NDIS_HANDLE);

typedef MINIPORT_WDI_FREE_ADAPTER *MINIPORT_WDI_FREE_ADAPTER_HANDLER;

typedef NDIS_STATUS(MINIPORT_WDI_OPEN_ADAPTER)(NDIS_HANDLE,
                                               PNDIS_MINIPORT_INIT_PARAMETERS);

typedef MINIPORT_WDI_OPEN_ADAPTER *MINIPORT_WDI_OPEN_ADAPTER_HANDLER;

typedef NDIS_STATUS(MINIPORT_WDI_CLOSE_ADAPTER)(NDIS_HANDLE);

typedef MINIPORT_WDI_CLOSE_ADAPTER *MINIPORT_WDI_CLOSE_ADAPTER_HANDLER;

typedef NDIS_STATUS(MINIPORT_WDI_START_ADAPTER_OPERATION)(NDIS_HANDLE);

typedef MINIPORT_WDI_START_ADAPTER_OPERATION
    *MINIPORT_WDI_START_OPERATION_HANDLER;

typedef void(MINIPORT_WDI_STOP_ADAPTER_OPERATION)(NDIS_HANDLE);

typedef MINIPORT_WDI_STOP_ADAPTER_OPERATION
    *MINIPORT_WDI_STOP_OPERATION_HANDLER;

typedef struct _NDIS_MINIPORT_PAUSE_PARAMETERS _NDIS_MINIPORT_PAUSE_PARAMETERS,
    *P_NDIS_MINIPORT_PAUSE_PARAMETERS;

typedef struct _NDIS_MINIPORT_PAUSE_PARAMETERS *PNDIS_MINIPORT_PAUSE_PARAMETERS;

typedef NDIS_STATUS(MINIPORT_WDI_POST_ADAPTER_PAUSE)(
    NDIS_HANDLE, PNDIS_MINIPORT_PAUSE_PARAMETERS);

typedef MINIPORT_WDI_POST_ADAPTER_PAUSE *MINIPORT_WDI_POST_PAUSE_HANDLER;

typedef struct _NDIS_MINIPORT_RESTART_PARAMETERS
    _NDIS_MINIPORT_RESTART_PARAMETERS,
    *P_NDIS_MINIPORT_RESTART_PARAMETERS;

typedef struct _NDIS_MINIPORT_RESTART_PARAMETERS
    *PNDIS_MINIPORT_RESTART_PARAMETERS;

typedef NDIS_STATUS(MINIPORT_WDI_POST_ADAPTER_RESTART)(
    NDIS_HANDLE, PNDIS_MINIPORT_RESTART_PARAMETERS);

typedef MINIPORT_WDI_POST_ADAPTER_RESTART *MINIPORT_WDI_POST_RESTART_HANDLER;

typedef enum $1E0CD456A045F170DB9AE34035C8F954 eDiagnoseLevel;

typedef uint UINT32;

typedef uchar UINT8;

typedef NDIS_STATUS(MINIPORT_WDI_ADAPTER_HANG_DIAGNOSE)(NDIS_HANDLE,
                                                        eDiagnoseLevel, UINT32,
                                                        UINT8 *, UINT32 *);

typedef MINIPORT_WDI_ADAPTER_HANG_DIAGNOSE *MINIPORT_WDI_HANG_DIAGNOSE_HANDLER;

typedef struct _NDIS_WDI_DATA_API _NDIS_WDI_DATA_API, *P_NDIS_WDI_DATA_API;

typedef struct _NDIS_WDI_DATA_API *PNDIS_WDI_DATA_API;

typedef NDIS_HANDLE *PTAL_TXRX_HANDLE;

typedef struct _NDIS_MINIPORT_WDI_DATA_HANDLERS
    _NDIS_MINIPORT_WDI_DATA_HANDLERS,
    *P_NDIS_MINIPORT_WDI_DATA_HANDLERS;

typedef struct _NDIS_MINIPORT_WDI_DATA_HANDLERS
    *PNDIS_MINIPORT_WDI_DATA_HANDLERS;

typedef NDIS_STATUS(MINIPORT_WDI_TAL_TXRX_INITIALIZE)(
    NDIS_HANDLE, NDIS_HANDLE, PNDIS_WDI_DATA_API, PTAL_TXRX_HANDLE,
    PNDIS_MINIPORT_WDI_DATA_HANDLERS, UINT32 *);

typedef MINIPORT_WDI_TAL_TXRX_INITIALIZE
    *MINIPORT_WDI_TAL_TXRX_INITIALIZE_HANDLER;

typedef NDIS_HANDLE TAL_TXRX_HANDLE;

typedef void(MINIPORT_WDI_TAL_TXRX_DEINITIALIZE)(TAL_TXRX_HANDLE);

typedef MINIPORT_WDI_TAL_TXRX_DEINITIALIZE
    *MINIPORT_WDI_TAL_TXRX_DEINITIALIZE_HANDLER;

typedef NDIS_STATUS(MINIPORT_WDI_IDLE_NOTIFICATION)(NDIS_HANDLE, BOOLEAN);

typedef MINIPORT_WDI_IDLE_NOTIFICATION *MINIPORT_WDI_IDLE_NOTIFICATION_HANDLER;

typedef void(MINIPORT_WDI_CANCEL_IDLE_NOTIFICATION)(NDIS_HANDLE);

typedef MINIPORT_WDI_CANCEL_IDLE_NOTIFICATION
    *MINIPORT_WDI_CANCEL_IDLE_NOTIFICATION_HANDLER;

typedef CM_PARTIAL_RESOURCE_LIST *PNDIS_RESOURCE_LIST;

typedef ULONG NET_IFINDEX;

typedef union _NET_LUID_LH _NET_LUID_LH, *P_NET_LUID_LH;

typedef union _NET_LUID_LH NET_LUID_LH;

typedef NET_LUID_LH NET_LUID;

typedef struct _NDIS_PORT_AUTHENTICATION_PARAMETERS
    _NDIS_PORT_AUTHENTICATION_PARAMETERS,
    *P_NDIS_PORT_AUTHENTICATION_PARAMETERS;

typedef struct _NDIS_PORT_AUTHENTICATION_PARAMETERS
    *PNDIS_PORT_AUTHENTICATION_PARAMETERS;

typedef struct _NDIS_PCI_DEVICE_CUSTOM_PROPERTIES
    _NDIS_PCI_DEVICE_CUSTOM_PROPERTIES,
    *P_NDIS_PCI_DEVICE_CUSTOM_PROPERTIES;

typedef struct _NDIS_PCI_DEVICE_CUSTOM_PROPERTIES
    *PNDIS_PCI_DEVICE_CUSTOM_PROPERTIES;

typedef void(NDIS_WDI_OPEN_ADAPTER_COMPLETE)(NDIS_HANDLE, NDIS_STATUS);

typedef NDIS_WDI_OPEN_ADAPTER_COMPLETE *NDIS_WDI_OPEN_ADAPTER_COMPLETE_HANDLER;

typedef void(NDIS_WDI_CLOSE_ADAPTER_COMPLETE)(NDIS_HANDLE, NDIS_STATUS);

typedef NDIS_WDI_CLOSE_ADAPTER_COMPLETE
    *NDIS_WDI_CLOSE_ADAPTER_COMPLETE_HANDLER;

typedef enum _NDIS_DEVICE_POWER_STATE {
  NdisDeviceStateUnspecified = 0,
  NdisDeviceStateD0 = 1,
  NdisDeviceStateD1 = 2,
  NdisDeviceStateD2 = 3,
  NdisDeviceStateD3 = 4,
  NdisDeviceStateMaximum = 5
} _NDIS_DEVICE_POWER_STATE;

typedef enum _NDIS_DEVICE_POWER_STATE NDIS_DEVICE_POWER_STATE;

typedef void(NDIS_WDI_IDLE_NOTIFICATION_CONFIRM)(NDIS_HANDLE,
                                                 NDIS_DEVICE_POWER_STATE);

typedef NDIS_WDI_IDLE_NOTIFICATION_CONFIRM
    *NDIS_WDI_IDLE_NOTIFICATION_CONFIRM_HANDLER;

typedef void(NDIS_WDI_IDLE_NOTIFICATION_COMPLETE)(NDIS_HANDLE);

typedef NDIS_WDI_IDLE_NOTIFICATION_COMPLETE
    *NDIS_WDI_IDLE_NOTIFICATION_COMPLETE_HANDLER;

typedef struct _NDIS_RESTART_ATTRIBUTES _NDIS_RESTART_ATTRIBUTES,
    *P_NDIS_RESTART_ATTRIBUTES;

typedef struct _NDIS_RESTART_ATTRIBUTES *PNDIS_RESTART_ATTRIBUTES;

typedef ushort UINT16;

typedef struct _NET_BUFFER_LIST _NET_BUFFER_LIST, *P_NET_BUFFER_LIST;

typedef struct _NET_BUFFER_LIST *PNET_BUFFER_LIST;

typedef void(NDIS_WDI_TX_DEQUEUE_IND)(NDIS_HANDLE, UINT32, UINT8, UINT16,
                                      PNET_BUFFER_LIST *);

typedef NDIS_WDI_TX_DEQUEUE_IND *NDIS_WDI_TX_DEQUEUE_IND_HANDLER;

typedef enum _WDI_TX_FRAME_STATUS {
  WDI_TxFrameStatus_Ok = 0,
  WDI_TxFrameStatus_Discard = 1,
  WDI_TxFrameStatus_NoAck = 2,
  WDI_TxFrameStatus_TransferCancelled = 3,
  WDI_TxFrameStatus_SendCancelled = 4,
  WDI_TxFrameStatus_SendPostponed = 5,
  WDI_TxFrameStatus_TransferFailed = 128
} _WDI_TX_FRAME_STATUS;

typedef enum _WDI_TX_FRAME_STATUS WDI_TX_FRAME_STATUS;

typedef void(NDIS_WDI_TX_TRANSFER_COMPLETE_IND)(NDIS_HANDLE,
                                                WDI_TX_FRAME_STATUS,
                                                PNET_BUFFER_LIST);

typedef NDIS_WDI_TX_TRANSFER_COMPLETE_IND
    *NDIS_WDI_TX_TRANSFER_COMPLETE_IND_HANDLER;

typedef UINT16 WDI_FRAME_ID;

typedef struct _WDI_TX_COMPLETE_DATA _WDI_TX_COMPLETE_DATA,
    *P_WDI_TX_COMPLETE_DATA;

typedef struct _WDI_TX_COMPLETE_DATA WDI_TX_COMPLETE_DATA;

typedef void(NDIS_WDI_TX_SEND_COMPLETE_IND)(NDIS_HANDLE, WDI_TX_FRAME_STATUS,
                                            UINT16, WDI_FRAME_ID *,
                                            WDI_TX_COMPLETE_DATA *);

typedef NDIS_WDI_TX_SEND_COMPLETE_IND *NDIS_WDI_TX_SEND_COMPLETE_IND_HANDLER;

typedef UINT16 WDI_PORT_ID;

typedef UINT16 WDI_PEER_ID;

typedef UINT8 WDI_EXTENDED_TID;

typedef ushort *PUINT16;

typedef void(NDIS_WDI_TX_QUERY_RA_TID_STATE)(NDIS_HANDLE, WDI_PORT_ID,
                                             WDI_PEER_ID, WDI_EXTENDED_TID,
                                             NDIS_STATUS *, PUINT16);

typedef NDIS_WDI_TX_QUERY_RA_TID_STATE *NDIS_WDI_TX_QUERY_RA_TID_STATE_HANDLER;

typedef enum _WDI_TX_PAUSE_REASON {
  WDI_TX_PAUSE_REASON_IHV_END = -2147483648,
  WDI_TX_PAUSE_REASON_NULL = 0,
  WDI_TX_PAUSE_REASON_CREDIT = 1,
  WDI_TX_PAUSE_REASON_PEER_CREATE = 2,
  WDI_TX_PAUSE_REASON_PS = 4,
  WDI_TX_PAUSE_REASON_IHV_START = 16777216
} _WDI_TX_PAUSE_REASON;

typedef enum _WDI_TX_PAUSE_REASON WDI_TX_PAUSE_REASON;

typedef void(NDIS_WDI_TX_SEND_PAUSE_IND)(NDIS_HANDLE, WDI_PORT_ID, WDI_PEER_ID,
                                         UINT32, WDI_TX_PAUSE_REASON);

typedef NDIS_WDI_TX_SEND_PAUSE_IND *NDIS_WDI_TX_SEND_PAUSE_IND_HANDLER;

typedef void(NDIS_WDI_TX_SEND_RESTART_IND)(NDIS_HANDLE, WDI_PORT_ID,
                                           WDI_PEER_ID, UINT32,
                                           WDI_TX_PAUSE_REASON);

typedef NDIS_WDI_TX_SEND_RESTART_IND *NDIS_WDI_TX_SEND_RESTART_IND_HANDLER;

typedef void(NDIS_WDI_TX_RELEASE_FRAMES_IND)(NDIS_HANDLE, WDI_PORT_ID,
                                             WDI_PEER_ID, UINT32, UINT8, UINT16,
                                             PNET_BUFFER_LIST *);

typedef NDIS_WDI_TX_RELEASE_FRAMES_IND *NDIS_WDI_TX_RELEASE_FRAMES_IND_HANDLER;

typedef enum _WDI_EXEMPTION_ACTION_TYPE {
  WDI_EXEMPT_NO_EXEMPTION = 0,
  WDI_EXEMPT_ALWAYS = 1,
  WDI_EXEMPT_ON_KEY_MAPPING_KEY_UNAVAILABLE = 2
} _WDI_EXEMPTION_ACTION_TYPE;

typedef enum _WDI_EXEMPTION_ACTION_TYPE WDI_EXEMPTION_ACTION_TYPE;

typedef void(NDIS_WDI_TX_INJECT_FRAME_IND)(NDIS_HANDLE, WDI_PORT_ID,
                                           WDI_PEER_ID, WDI_EXTENDED_TID,
                                           PNET_BUFFER_LIST, BOOLEAN, BOOLEAN,
                                           UINT16, WDI_EXEMPTION_ACTION_TYPE);

typedef NDIS_WDI_TX_INJECT_FRAME_IND *NDIS_WDI_TX_INJECT_FRAME_IND_HANDLER;

typedef void(NDIS_WDI_TX_ABORT_CONFIRM)(NDIS_HANDLE);

typedef NDIS_WDI_TX_ABORT_CONFIRM *NDIS_WDI_TX_ABORT_CONFIRM_HANDLER;

typedef enum _WDI_RX_INDICATION_LEVEL {
  WDI_RX_INDICATION_DISPATCH_GENERAL_WITH_LOW_RESOURCES = -2147483648,
  WDI_RX_INDICATION_FLAG_RESOURCES = -2147483648,
  WDI_RX_INDICATION_DISPATCH_FIRST_OF_DPC_WITH_LOW_RESSOURCES = -2147483647,
  WDI_RX_INDICATION_FROM_RX_RESUME_FRAMES_WITH_LOW_RESOURCES = -2147483646,
  WDI_RX_INDICATION_PASSIVE_WITH_LOW_RESOURCES = -2147483645,
  WDI_RX_INDICATION_DISPATCH_GENERAL = 0,
  WDI_RX_INDICATION_DISPATCH_FIRST_OF_DPC = 1,
  WDI_RX_INDICATION_FROM_RX_RESUME_FRAMES = 2,
  WDI_RX_INDICATION_PASSIVE = 3
} _WDI_RX_INDICATION_LEVEL;

typedef enum _WDI_RX_INDICATION_LEVEL WDI_RX_INDICATION_LEVEL;

typedef struct _NDIS_RECEIVE_THROTTLE_PARAMETERS
    _NDIS_RECEIVE_THROTTLE_PARAMETERS,
    *P_NDIS_RECEIVE_THROTTLE_PARAMETERS;

typedef struct _NDIS_RECEIVE_THROTTLE_PARAMETERS
    *PNDIS_RECEIVE_THROTTLE_PARAMETERS;

typedef void(NDIS_WDI_RX_INORDER_DATA_IND)(NDIS_HANDLE, WDI_RX_INDICATION_LEVEL,
                                           WDI_PEER_ID, WDI_EXTENDED_TID,
                                           PNDIS_RECEIVE_THROTTLE_PARAMETERS,
                                           NDIS_STATUS *);

typedef NDIS_WDI_RX_INORDER_DATA_IND *NDIS_WDI_RX_INORDER_DATA_IND_HANDLER;

typedef void(NDIS_WDI_RX_STOP_CONFIRM)(NDIS_HANDLE);

typedef NDIS_WDI_RX_STOP_CONFIRM *NDIS_WDI_RX_STOP_CONFIRM_HANDLER;

typedef void(NDIS_WDI_RX_FLUSH_CONFIRM)(NDIS_HANDLE);

typedef NDIS_WDI_RX_FLUSH_CONFIRM *NDIS_WDI_RX_FLUSH_CONFIRM_HANDLER;

typedef struct _WDI_MAC_ADDRESS _WDI_MAC_ADDRESS, *P_WDI_MAC_ADDRESS;

typedef struct _WDI_MAC_ADDRESS WDI_MAC_ADDRESS;

typedef void(NDIS_WDI_PEER_CREATE_IND)(NDIS_HANDLE, WDI_PORT_ID, WDI_PEER_ID,
                                       WDI_MAC_ADDRESS);

typedef NDIS_WDI_PEER_CREATE_IND *NDIS_WDI_PEER_CREATE_IND_HANDLER;

typedef void(NDIS_WDI_PEER_DELETE_IND)(NDIS_HANDLE, WDI_PORT_ID, WDI_PEER_ID,
                                       NDIS_STATUS *);

typedef NDIS_WDI_PEER_DELETE_IND *NDIS_WDI_PEER_DELETE_IND_HANDLER;

typedef struct _WDI_FRAME_METADATA _WDI_FRAME_METADATA, *P_WDI_FRAME_METADATA;

typedef struct _WDI_FRAME_METADATA *PWDI_FRAME_METADATA;

typedef PWDI_FRAME_METADATA(NDIS_WDI_ALLOCATE_WDI_FRAME_METADATA)(NDIS_HANDLE);

typedef NDIS_WDI_ALLOCATE_WDI_FRAME_METADATA
    *NDIS_WDI_ALLOCATE_WDI_FRAME_METADATA_HANDLER;

typedef void(NDIS_WDI_FREE_WDI_FRAME_METADATA)(NDIS_HANDLE,
                                               PWDI_FRAME_METADATA);

typedef NDIS_WDI_FREE_WDI_FRAME_METADATA
    *NDIS_WDI_FREE_WDI_FRAME_METADATA_HANDLER;

typedef ulonglong UINT64;

typedef void(NDIS_WDI_TX_QUERY_SUSPECT_FRAME_COMPLETE_STATUS)(
    NDIS_HANDLE, UINT64, PNET_BUFFER_LIST, BOOLEAN *, BOOLEAN *, NDIS_STATUS *);

typedef NDIS_WDI_TX_QUERY_SUSPECT_FRAME_COMPLETE_STATUS
    *NDIS_WDI_TX_QUERY_SUSPECT_FRAME_COMPLETE_STATUS_HANDLER;

typedef void(MINIPORT_WDI_TX_ABORT)(TAL_TXRX_HANDLE, WDI_PORT_ID, WDI_PEER_ID,
                                    NDIS_STATUS *);

typedef MINIPORT_WDI_TX_ABORT *MINIPORT_WDI_TX_ABORT_HANDLER;

typedef void(MINIPORT_WDI_TX_TARGET_DESC_INIT)(TAL_TXRX_HANDLE,
                                               PNET_BUFFER_LIST, NDIS_STATUS *);

typedef MINIPORT_WDI_TX_TARGET_DESC_INIT
    *MINIPORT_WDI_TX_TARGET_DESC_INIT_HANDLER;

typedef void(MINIPORT_WDI_TX_TARGET_DESC_DEINIT)(TAL_TXRX_HANDLE,
                                                 PNET_BUFFER_LIST);

typedef MINIPORT_WDI_TX_TARGET_DESC_DEINIT
    *MINIPORT_WDI_TX_TARGET_DESC_DEINIT_HANDLER;

typedef void(MINIPORT_WDI_TX_DATA_SEND)(TAL_TXRX_HANDLE, WDI_PORT_ID,
                                        WDI_PEER_ID, WDI_EXTENDED_TID, UINT16,
                                        UINT32, BOOLEAN);

typedef MINIPORT_WDI_TX_DATA_SEND *MINIPORT_WDI_TX_DATA_SEND_HANDLER;

typedef void(MINIPORT_WDI_TX_TAL_SEND)(TAL_TXRX_HANDLE, WDI_PORT_ID,
                                       WDI_PEER_ID, WDI_EXTENDED_TID, UINT16,
                                       UINT32, BOOLEAN);

typedef MINIPORT_WDI_TX_TAL_SEND *MINIPORT_WDI_TX_TAL_SEND_HANDLER;

typedef void(MINIPORT_WDI_TX_TAL_SEND_COMPLETE)(TAL_TXRX_HANDLE,
                                                PNET_BUFFER_LIST,
                                                WDI_TX_FRAME_STATUS);

typedef MINIPORT_WDI_TX_TAL_SEND_COMPLETE
    *MINIPORT_WDI_TX_TAL_SEND_COMPLETE_HANDLER;

typedef void(MINIPORT_WDI_TX_TAL_QUEUE_IN_ORDER)(TAL_TXRX_HANDLE, WDI_PEER_ID,
                                                 UINT32);

typedef MINIPORT_WDI_TX_TAL_QUEUE_IN_ORDER
    *MINIPORT_WDI_TX_TAL_QUEUE_IN_ORDER_HANDLER;

typedef void(MINIPORT_WDI_TX_PEER_BACKLOG)(TAL_TXRX_HANDLE, WDI_PORT_ID,
                                           WDI_PEER_ID, BOOLEAN);

typedef MINIPORT_WDI_TX_PEER_BACKLOG *MINIPORT_WDI_TX_PEER_BACKLOG_HANDLER;

typedef void(MINIPORT_WDI_RX_STOP)(TAL_TXRX_HANDLE, WDI_PORT_ID, NDIS_STATUS *);

typedef MINIPORT_WDI_RX_STOP *MINIPORT_WDI_RX_STOP_HANDLER;

typedef void(MINIPORT_WDI_RX_FLUSH)(TAL_TXRX_HANDLE, WDI_PORT_ID);

typedef MINIPORT_WDI_RX_FLUSH *MINIPORT_WDI_RX_FLUSH_HANDLER;

typedef void(MINIPORT_WDI_RX_RESTART)(TAL_TXRX_HANDLE, WDI_PORT_ID);

typedef MINIPORT_WDI_RX_RESTART *MINIPORT_WDI_RX_RESTART_HANDLER;

typedef void(MINIPORT_WDI_RX_GET_MPDUS)(TAL_TXRX_HANDLE, WDI_PEER_ID,
                                        WDI_EXTENDED_TID, PNET_BUFFER_LIST *);

typedef MINIPORT_WDI_RX_GET_MPDUS *MINIPORT_WDI_RX_GET_MPDUS_HANDLER;

typedef void(MINIPORT_WDI_RX_RETURN_FRAMES)(TAL_TXRX_HANDLE, PNET_BUFFER_LIST);

typedef MINIPORT_WDI_RX_RETURN_FRAMES *MINIPORT_WDI_RX_RETURN_FRAMES_HANDLER;

typedef void(MINIPORT_WDI_RX_RESUME)(TAL_TXRX_HANDLE);

typedef MINIPORT_WDI_RX_RESUME *MINIPORT_WDI_RX_RESUME_HANDLER;

typedef enum _WDI_RX_THROTTLE_LEVEL {
  WDI_RxThrottleLevelNone = 0,
  WDI_RxThrottleLevelMedium = 1,
  WDI_RxThrottleLevelAggressive = 2,
  WDI_RxThrottleLevelMax = 15
} _WDI_RX_THROTTLE_LEVEL;

typedef enum _WDI_RX_THROTTLE_LEVEL WDI_RX_THROTTLE_LEVEL;

typedef void(MINIPORT_WDI_RX_THROTTLE)(TAL_TXRX_HANDLE, WDI_RX_THROTTLE_LEVEL);

typedef MINIPORT_WDI_RX_THROTTLE *MINIPORT_WDI_RX_THROTTLE_HANDLER;

typedef void(MINIPORT_WDI_RX_PPDU_RSSI)(TAL_TXRX_HANDLE, PNET_BUFFER_LIST,
                                        UINT8 *);

typedef MINIPORT_WDI_RX_PPDU_RSSI *MINIPORT_WDI_RX_PPDU_RSSI_HANDLER;

typedef struct _WDI_TXRX_TARGET_CONFIGURATION _WDI_TXRX_TARGET_CONFIGURATION,
    *P_WDI_TXRX_TARGET_CONFIGURATION;

typedef struct _WDI_TXRX_TARGET_CONFIGURATION *PWDI_TXRX_TARGET_CONFIGURATION;

typedef struct _TAL_TXRX_PARAMETERS _TAL_TXRX_PARAMETERS,
    *P_TAL_TXRX_PARAMETERS;

typedef struct _TAL_TXRX_PARAMETERS *PTAL_TXRX_PARAMETERS;

typedef NDIS_STATUS(MINIPORT_WDI_TAL_TXRX_START)(TAL_TXRX_HANDLE,
                                                 PWDI_TXRX_TARGET_CONFIGURATION,
                                                 PTAL_TXRX_PARAMETERS);

typedef MINIPORT_WDI_TAL_TXRX_START *MINIPORT_WDI_TAL_TXRX_START_HANDLER;

typedef void(MINIPORT_WDI_TAL_TXRX_STOP)(TAL_TXRX_HANDLE);

typedef MINIPORT_WDI_TAL_TXRX_STOP *MINIPORT_WDI_TAL_TXRX_STOP_HANDLER;

typedef enum _WDI_OPERATION_MODE {
  WDI_OPERATION_MODE_STA = 1,
  WDI_OPERATION_MODE_P2P_DEVICE = 8,
  WDI_OPERATION_MODE_P2P_CLIENT = 16,
  WDI_OPERATION_MODE_P2P_GO = 32
} _WDI_OPERATION_MODE;

typedef enum _WDI_OPERATION_MODE WDI_OPERATION_MODE;

typedef void(MINIPORT_WDI_TAL_TXRX_ADD_PORT)(TAL_TXRX_HANDLE, WDI_PORT_ID,
                                             WDI_OPERATION_MODE);

typedef MINIPORT_WDI_TAL_TXRX_ADD_PORT *MINIPORT_WDI_TAL_TXRX_ADD_PORT_HANDLER;

typedef void(MINIPORT_WDI_TAL_TXRX_DELETE_PORT)(TAL_TXRX_HANDLE, WDI_PORT_ID);

typedef MINIPORT_WDI_TAL_TXRX_DELETE_PORT
    *MINIPORT_WDI_TAL_TXRX_DELETE_PORT_HANDLER;

typedef void(MINIPORT_WDI_TAL_TXRX_SET_PORT_OPMODE)(TAL_TXRX_HANDLE,
                                                    WDI_PORT_ID,
                                                    WDI_OPERATION_MODE);

typedef MINIPORT_WDI_TAL_TXRX_SET_PORT_OPMODE
    *MINIPORT_WDI_TAL_TXRX_SET_PORT_OPMODE_HANDLER;

typedef void(MINIPORT_WDI_TAL_TXRX_RESET_PORT)(TAL_TXRX_HANDLE, WDI_PORT_ID);

typedef MINIPORT_WDI_TAL_TXRX_RESET_PORT
    *MINIPORT_WDI_TAL_TXRX_RESET_PORT_HANDLER;

typedef struct _WDI_TXRX_PEER_CFG _WDI_TXRX_PEER_CFG, *P_WDI_TXRX_PEER_CFG;

typedef struct _WDI_TXRX_PEER_CFG *PWDI_TXRX_PEER_CFG;

typedef void(MINIPORT_WDI_TAL_TXRX_PEER_CONFIG)(TAL_TXRX_HANDLE, WDI_PORT_ID,
                                                WDI_PEER_ID,
                                                PWDI_TXRX_PEER_CFG);

typedef MINIPORT_WDI_TAL_TXRX_PEER_CONFIG
    *MINIPORT_WDI_TAL_TXRX_PEER_CONFIG_HANDLER;

typedef void(MINIPORT_WDI_TAL_TXRX_PEER_DELETE_CONFIRM)(TAL_TXRX_HANDLE,
                                                        WDI_PORT_ID,
                                                        WDI_PEER_ID);

typedef MINIPORT_WDI_TAL_TXRX_PEER_DELETE_CONFIRM
    *MINIPORT_WDI_TAL_TXRX_PEER_DELETE_CONFIRM_HANDLER;

typedef void(MINIPORT_WDI_TX_SUSPECT_FRAME_LIST_ABORT)(TAL_TXRX_HANDLE, UINT64,
                                                       UINT16,
                                                       PNET_BUFFER_LIST *);

typedef MINIPORT_WDI_TX_SUSPECT_FRAME_LIST_ABORT
    *MINIPORT_WDI_TX_SUSPECT_FRAME_LIST_ABORT_HANDLER;

typedef ulonglong ULONG64;

typedef struct _struct_442 _struct_442, *P_struct_442;

typedef enum _NDIS_PORT_CONTROL_STATE {
  NdisPortControlStateUnknown = 0,
  NdisPortControlStateControlled = 1,
  NdisPortControlStateUncontrolled = 2
} _NDIS_PORT_CONTROL_STATE;

typedef enum _NDIS_PORT_CONTROL_STATE NDIS_PORT_CONTROL_STATE;

typedef enum _NDIS_PORT_AUTHORIZATION_STATE {
  NdisPortAuthorizationUnknown = 0,
  NdisPortAuthorized = 1,
  NdisPortUnauthorized = 2,
  NdisPortReauthorizing = 3
} _NDIS_PORT_AUTHORIZATION_STATE;

typedef enum _NDIS_PORT_AUTHORIZATION_STATE NDIS_PORT_AUTHORIZATION_STATE;

typedef ULONG NDIS_OID;

typedef union _union_480 _union_480, *P_union_480;

typedef struct _NET_BUFFER_LIST_CONTEXT _NET_BUFFER_LIST_CONTEXT,
    *P_NET_BUFFER_LIST_CONTEXT;

typedef struct _NET_BUFFER_LIST_CONTEXT *PNET_BUFFER_LIST_CONTEXT;

typedef union _union_482 _union_482, *P_union_482;

typedef union _WDI_TXRX_MPDU_PN _WDI_TXRX_MPDU_PN, *P_WDI_TXRX_MPDU_PN;

typedef union _WDI_TXRX_MPDU_PN WDI_TXRX_MPDU_PN;

typedef union _union_492 _union_492, *P_union_492;

typedef struct _WDI_TXRX_PARAMETERS _WDI_TXRX_PARAMETERS,
    *P_WDI_TXRX_PARAMETERS;

typedef struct _WDI_TXRX_PARAMETERS WDI_TXRX_PARAMETERS;

typedef enum _WDI_TXRX_PEER_QOS_CAPS {
  WDI_TXRX_PeerCfgQosNone = 0,
  WDI_TXRX_PeerCfgQosCapable = 1,
  WDI_TXRX_PeerCfgUapsdTids = 2
} _WDI_TXRX_PEER_QOS_CAPS;

typedef enum _WDI_TXRX_PEER_QOS_CAPS WDI_TXRX_PEER_QOS_CAPS;

typedef struct _struct_481 _struct_481, *P_struct_481;

typedef union _SLIST_HEADER _SLIST_HEADER, *P_SLIST_HEADER;

typedef union _SLIST_HEADER SLIST_HEADER;

typedef union _NET_BUFFER_LIST_HEADER _NET_BUFFER_LIST_HEADER,
    *P_NET_BUFFER_LIST_HEADER;

typedef union _NET_BUFFER_LIST_HEADER NET_BUFFER_LIST_HEADER;

typedef struct _WDI_TX_METADATA _WDI_TX_METADATA, *P_WDI_TX_METADATA;

typedef struct _WDI_TX_METADATA WDI_TX_METADATA;

typedef struct _WDI_RX_METADATA _WDI_RX_METADATA, *P_WDI_RX_METADATA;

typedef struct _WDI_RX_METADATA WDI_RX_METADATA;

typedef struct _WDI_TXRX_TARGET_CAPABILITIES _WDI_TXRX_TARGET_CAPABILITIES,
    *P_WDI_TXRX_TARGET_CAPABILITIES;

typedef struct _WDI_TXRX_TARGET_CAPABILITIES WDI_TXRX_CAPABILITIES;

typedef struct _NET_BUFFER _NET_BUFFER, *P_NET_BUFFER;

typedef struct _NET_BUFFER *PNET_BUFFER;

typedef struct _struct_468 _struct_468, *P_struct_468;

typedef struct _struct_469 _struct_469, *P_struct_469;

typedef struct _struct_470 _struct_470, *P_struct_470;

typedef struct _struct_471 _struct_471, *P_struct_471;

typedef struct _struct_476 _struct_476, *P_struct_476;

typedef enum _WDI_FRAME_PAYLOAD_TYPE {
  WDI_FRAME_MSDU = 0,
  WDI_FRAME_MSDU_FRAGMENT = 1
} _WDI_FRAME_PAYLOAD_TYPE;

typedef enum _WDI_FRAME_PAYLOAD_TYPE WDI_FRAME_PAYLOAD_TYPE;

typedef enum _WDI_INTERCONNECT_TYPE {
  WDI_INTERCONNECT_MEMORY_MAPPED = 0,
  WDI_INTERCONNECT_MESSAGE_BASED = 1,
  WDI_INTERCONNECT_UNKNOWN = 255
} _WDI_INTERCONNECT_TYPE;

typedef enum _WDI_INTERCONNECT_TYPE WDI_INTERCONNECT_TYPE;

typedef struct _struct_494 _struct_494, *P_struct_494;

typedef struct _struct_495 _struct_495, *P_struct_495;

typedef union _union_513 _union_513, *P_union_513;

typedef PHYSICAL_ADDRESS NDIS_PHYSICAL_ADDRESS;

typedef union _union_516 _union_516, *P_union_516;

typedef struct _struct_514 _struct_514, *P_struct_514;

typedef union _NET_BUFFER_HEADER _NET_BUFFER_HEADER, *P_NET_BUFFER_HEADER;

typedef union _NET_BUFFER_HEADER NET_BUFFER_HEADER;

typedef struct _NET_BUFFER_SHARED_MEMORY _NET_BUFFER_SHARED_MEMORY,
    *P_NET_BUFFER_SHARED_MEMORY;

typedef struct _NET_BUFFER_SHARED_MEMORY *PNET_BUFFER_SHARED_MEMORY;

typedef struct _SCATTER_GATHER_LIST _SCATTER_GATHER_LIST,
    *P_SCATTER_GATHER_LIST;

typedef struct _SCATTER_GATHER_LIST *PSCATTER_GATHER_LIST;

typedef union _union_515 _union_515, *P_union_515;

typedef struct _struct_508 _struct_508, *P_struct_508;

typedef struct _SCATTER_GATHER_ELEMENT _SCATTER_GATHER_ELEMENT,
    *P_SCATTER_GATHER_ELEMENT;

typedef struct _SCATTER_GATHER_ELEMENT SCATTER_GATHER_ELEMENT;

typedef ULONG_PTR SIZE_T;

typedef union _union_509 _union_509, *P_union_509;

union _WDI_TXRX_MPDU_PN {
  UINT32 Pn24;
  UINT64 Pn48;
  UINT64 Pn128[2];
};

struct _WDI_TX_METADATA {
  WDI_PORT_ID PortID;
  WDI_PEER_ID PeerID;
  WDI_EXTENDED_TID ExTID;
  BOOLEAN IsUnicast;
  BOOLEAN bAllowLegacyRates;
  UINT16 Ethertype;
  BOOLEAN bTxCompleteRequired;
  UINT8 PnLength;
  UINT16 TxCost;
  WDI_EXEMPTION_ACTION_TYPE ExemptionAction;
  WDI_TXRX_MPDU_PN MpduPn;
  UINT64 ReplayIHVReserved0;
  UINT64 ReplayIHVReserved1;
  UINT16 SeqCtl;
  UINT16 wPad;
};

struct _WDI_RX_METADATA {
  WDI_FRAME_PAYLOAD_TYPE PayloadType;
};

union _union_492 {
  WDI_TX_METADATA txMetaData;
  WDI_RX_METADATA rxMetaData;
};

union _union_509 {
  ULONG DataLength;
  SIZE_T stDataLength;
};

struct _struct_508 {
  PNET_BUFFER Next;
  PMDL CurrentMdl;
  ULONG CurrentMdlOffset;
  union _union_509 field3_0x18;
  PMDL MdlChain;
  ULONG DataOffset;
};

struct _struct_469 {
  ulonglong Depth : 16;
  ulonglong Sequence : 9;
  ulonglong NextEntry : 39;
  ulonglong HeaderType : 1;
  ulonglong Init : 1;
  ulonglong Reserved : 59;
  ulonglong Region : 3;
};

struct _struct_471 {
  ulonglong Depth : 16;
  ulonglong Sequence : 48;
  ulonglong HeaderType : 1;
  ulonglong Reserved : 3;
  ulonglong NextEntry : 60;
};

struct _struct_468 {
  ULONGLONG Alignment;
  ULONGLONG Region;
};

struct _struct_470 {
  ulonglong Depth : 16;
  ulonglong Sequence : 48;
  ulonglong HeaderType : 1;
  ulonglong Init : 1;
  ulonglong Reserved : 2;
  ulonglong NextEntry : 60;
};

union _SLIST_HEADER {
  struct _struct_468 field0;
  struct _struct_469 Header8;
  struct _struct_470 Header16;
  struct _struct_471 HeaderX64;
};

union _NET_BUFFER_HEADER {
  struct _struct_508 field0;
  SLIST_HEADER Link;
};

struct _WDI_TXRX_PEER_CFG {
  WDI_TXRX_PEER_QOS_CAPS PeerQoSConfig;
};

struct _NDIS_WDI_DATA_API {
  struct NDIS_OBJECT_HEADER Header;
  NDIS_WDI_TX_DEQUEUE_IND_HANDLER TxDequeueIndication;
  NDIS_WDI_TX_TRANSFER_COMPLETE_IND_HANDLER TxTransferCompleteIndication;
  NDIS_WDI_TX_SEND_COMPLETE_IND_HANDLER TxSendCompleteIndication;
  NDIS_WDI_TX_QUERY_RA_TID_STATE_HANDLER TxQueryRATIDState;
  NDIS_WDI_TX_SEND_PAUSE_IND_HANDLER TxSendPauseIndication;
  NDIS_WDI_TX_SEND_RESTART_IND_HANDLER TxSendRestartIndication;
  NDIS_WDI_TX_RELEASE_FRAMES_IND_HANDLER TxReleaseFrameIndication;
  NDIS_WDI_TX_INJECT_FRAME_IND_HANDLER TxInjectFrameIndication;
  NDIS_WDI_TX_ABORT_CONFIRM_HANDLER TxAbortConfirm;
  NDIS_WDI_RX_INORDER_DATA_IND_HANDLER RxInorderDataIndication;
  NDIS_WDI_RX_STOP_CONFIRM_HANDLER RxStopConfirm;
  NDIS_WDI_RX_FLUSH_CONFIRM_HANDLER RxFlushConfirm;
  NDIS_WDI_PEER_CREATE_IND_HANDLER PeerCreateIndication;
  NDIS_WDI_PEER_DELETE_IND_HANDLER PeerDeleteIndication;
  NDIS_WDI_ALLOCATE_WDI_FRAME_METADATA_HANDLER AllocateWiFiFrameMetaData;
  NDIS_WDI_FREE_WDI_FRAME_METADATA_HANDLER FreeWiFiFrameMetaData;
  NDIS_WDI_TX_QUERY_SUSPECT_FRAME_COMPLETE_STATUS_HANDLER
      TxQuerySuspectFrameCompleteStatus;
};

struct _NDIS_WDI_INIT_PARAMETERS {
  struct NDIS_OBJECT_HEADER Header;
  ULONG WdiVersion;
  NDIS_WDI_OPEN_ADAPTER_COMPLETE_HANDLER OpenAdapterCompleteHandler;
  NDIS_WDI_CLOSE_ADAPTER_COMPLETE_HANDLER CloseAdapterCompleteHandler;
  NDIS_WDI_IDLE_NOTIFICATION_CONFIRM_HANDLER UeIdleNotificationConfirm;
  NDIS_WDI_IDLE_NOTIFICATION_COMPLETE_HANDLER UeIdleNotificationComplete;
};

struct _struct_494 {
  BOOLEAN TargetPriorityQueueing;
  UINT16 MaxScatterGatherElementsPerFrame;
  BOOLEAN ExplicitSendCompleteFlagRequired;
  UINT8 bPad;
  UINT16 MinEffectiveSize;
  UINT16 FrameSizeGranularity;
};

struct _struct_495 {
  BOOLEAN RxTxForwarding;
  UINT32 MaxThroughput;
};

struct _WDI_TXRX_TARGET_CAPABILITIES {
  WDI_INTERCONNECT_TYPE InterconnectType;
  struct _struct_494 TransmitCapabilities;
  struct _struct_495 ReceiveCapabilities;
};

struct _WDI_TXRX_PARAMETERS {
  WDI_TXRX_CAPABILITIES TxRxCapabilities;
};

struct _struct_442 {
  ulonglong Reserved : 24;
  ulonglong NetLuidIndex : 24;
  ulonglong IfType : 16;
};

struct _NET_BUFFER_SHARED_MEMORY {
  PNET_BUFFER_SHARED_MEMORY NextSharedMemorySegment;
  ULONG SharedMemoryFlags;
  NDIS_HANDLE SharedMemoryHandle;
  ULONG SharedMemoryOffset;
  ULONG SharedMemoryLength;
};

union _NET_LUID_LH {
  ULONG64 Value;
  struct _struct_442 Info;
};

struct _NDIS_PCI_DEVICE_CUSTOM_PROPERTIES {
  struct NDIS_OBJECT_HEADER Header;
  UINT32 DeviceType;
  UINT32 CurrentSpeedAndMode;
  UINT32 CurrentPayloadSize;
  UINT32 MaxPayloadSize;
  UINT32 MaxReadRequestSize;
  UINT32 CurrentLinkSpeed;
  UINT32 CurrentLinkWidth;
  UINT32 MaxLinkSpeed;
  UINT32 MaxLinkWidth;
  UINT32 PciExpressVersion;
  UINT32 InterruptType;
  UINT32 MaxInterruptMessages;
};

struct _NDIS_MINIPORT_WDI_DATA_HANDLERS {
  struct NDIS_OBJECT_HEADER Header;
  MINIPORT_WDI_TX_ABORT_HANDLER TxAbortHandler;
  MINIPORT_WDI_TX_TARGET_DESC_INIT_HANDLER TxTargetDescInitHandler;
  MINIPORT_WDI_TX_TARGET_DESC_DEINIT_HANDLER TxTargetDescDeInitHandler;
  MINIPORT_WDI_TX_DATA_SEND_HANDLER TxDataSendHandler;
  MINIPORT_WDI_TX_TAL_SEND_HANDLER TxTalSendHandler;
  MINIPORT_WDI_TX_TAL_SEND_COMPLETE_HANDLER TxTalSendCompleteHandler;
  MINIPORT_WDI_TX_TAL_QUEUE_IN_ORDER_HANDLER TxTalQueueInOrderHandler;
  MINIPORT_WDI_TX_PEER_BACKLOG_HANDLER TxPeerBacklogHandler;
  MINIPORT_WDI_RX_STOP_HANDLER RxStopHandler;
  MINIPORT_WDI_RX_FLUSH_HANDLER RxFlushHandler;
  MINIPORT_WDI_RX_RESTART_HANDLER RxRestartHandler;
  MINIPORT_WDI_RX_GET_MPDUS_HANDLER RxGetMpdusHandler;
  MINIPORT_WDI_RX_RETURN_FRAMES_HANDLER RxReturnFramesHandler;
  MINIPORT_WDI_RX_RESUME_HANDLER RxResumeHandler;
  MINIPORT_WDI_RX_THROTTLE_HANDLER RxThrottleHandler;
  MINIPORT_WDI_RX_PPDU_RSSI_HANDLER RxPpduRssiHandler;
  MINIPORT_WDI_TAL_TXRX_START_HANDLER TalTxRxStartHandler;
  MINIPORT_WDI_TAL_TXRX_STOP_HANDLER TalTxRxStopHandler;
  MINIPORT_WDI_TAL_TXRX_ADD_PORT_HANDLER TalTxRxAddPortHandler;
  MINIPORT_WDI_TAL_TXRX_DELETE_PORT_HANDLER TalTxRxDeletePortHandler;
  MINIPORT_WDI_TAL_TXRX_SET_PORT_OPMODE_HANDLER TalTxRxSetPortOpModeHandler;
  MINIPORT_WDI_TAL_TXRX_RESET_PORT_HANDLER TalTxRxResetPortHandler;
  MINIPORT_WDI_TAL_TXRX_PEER_CONFIG_HANDLER TalTxRxPeerConfigHandler;
  MINIPORT_WDI_TAL_TXRX_PEER_DELETE_CONFIRM_HANDLER
      TalTxRxPeerDeleteConfirmHandler;
  MINIPORT_WDI_TX_SUSPECT_FRAME_LIST_ABORT_HANDLER TxSuspectFrameAbortHandler;
};

struct _NET_BUFFER_LIST_CONTEXT {
  PNET_BUFFER_LIST_CONTEXT Next;
  USHORT Size;
  USHORT Offset;
  UCHAR ContextData[0];
};

union _union_482 {
  NDIS_STATUS Status;
  ULONG NdisReserved2;
};

struct _struct_481 {
  PNET_BUFFER_LIST Next;
  PNET_BUFFER FirstNetBuffer;
};

struct _struct_476 {
  PNET_BUFFER_LIST Next;
  PNET_BUFFER FirstNetBuffer;
};

union _NET_BUFFER_LIST_HEADER {
  struct _struct_476 field0;
  SLIST_HEADER Link;
};

union _union_480 {
  struct _struct_481 field0;
  SLIST_HEADER Link;
  NET_BUFFER_LIST_HEADER NetBufferListHeader;
};

struct _NDIS_MINIPORT_PAUSE_PARAMETERS {
  struct NDIS_OBJECT_HEADER Header;
  ULONG Flags;
  ULONG PauseReason;
};

union _union_516 {
  PNET_BUFFER_SHARED_MEMORY SharedMemoryInfo;
  PSCATTER_GATHER_LIST ScatterGatherList;
};

union _union_515 {
  ULONG DataLength;
  SIZE_T stDataLength;
};

struct _struct_514 {
  PNET_BUFFER Next;
  PMDL CurrentMdl;
  ULONG CurrentMdlOffset;
  union _union_515 field3_0x18;
  PMDL MdlChain;
  ULONG DataOffset;
};

union _union_513 {
  struct _struct_514 field0;
  SLIST_HEADER Link;
  NET_BUFFER_HEADER NetBufferHeader;
};

struct _WDI_FRAME_METADATA {
  LIST_ENTRY Linkage;
  PNET_BUFFER_LIST pNBL;
  WDI_FRAME_ID FrameID;
  UINT16 wPad;
  UINT32 dPad;
  union _union_492 u;
};

struct _NDIS_RESTART_ATTRIBUTES {
  PNDIS_RESTART_ATTRIBUTES Next;
  NDIS_OID Oid;
  ULONG DataLength;
  UCHAR Data[1];
};

struct _NDIS_MINIPORT_INIT_PARAMETERS {
  struct NDIS_OBJECT_HEADER Header;
  ULONG Flags;
  PNDIS_RESOURCE_LIST AllocatedResources;
  NDIS_HANDLE IMDeviceInstanceContext;
  NDIS_HANDLE MiniportAddDeviceContext;
  NET_IFINDEX IfIndex;
  NET_LUID NetLuid;
  PNDIS_PORT_AUTHENTICATION_PARAMETERS DefaultPortAuthStates;
  PNDIS_PCI_DEVICE_CUSTOM_PROPERTIES PciDeviceCustomProperties;
};

struct _SCATTER_GATHER_ELEMENT {
  PHYSICAL_ADDRESS Address;
  ULONG Length;
  ULONG_PTR Reserved;
};

struct _NET_BUFFER {
  union _union_513 field0_0x0;
  USHORT ChecksumBias;
  USHORT Reserved;
  NDIS_HANDLE NdisPoolHandle;
  PVOID NdisReserved[2];
  PVOID ProtocolReserved[6];
  PVOID MiniportReserved[4];
  NDIS_PHYSICAL_ADDRESS DataPhysicalAddress;
  union _union_516 field8_0xa8;
};

struct _NET_BUFFER_LIST {
  union _union_480 field0_0x0;
  PNET_BUFFER_LIST_CONTEXT Context;
  PNET_BUFFER_LIST ParentNetBufferList;
  NDIS_HANDLE NdisPoolHandle;
  PVOID NdisReserved[2];
  PVOID ProtocolReserved[4];
  PVOID MiniportReserved[2];
  PVOID Scratch;
  NDIS_HANDLE SourceHandle;
  ULONG NblFlags;
  LONG ChildRefCount;
  ULONG Flags;
  union _union_482 field12_0x84;
  PVOID NetBufferListInfo[18];
};

struct _WDI_TX_COMPLETE_DATA {
  UINT16 SeqCtl;
  UINT8 PnLength;
  UINT8 RetryCount;
  UINT16 wPad;
  WDI_TXRX_MPDU_PN MpduPN;
  UINT64 ReplayIHVReserved0;
  UINT64 ReplayIHVReserved1;
};

struct _NDIS_PORT_AUTHENTICATION_PARAMETERS {
  struct NDIS_OBJECT_HEADER Header;
  NDIS_PORT_CONTROL_STATE SendControlState;
  NDIS_PORT_CONTROL_STATE RcvControlState;
  NDIS_PORT_AUTHORIZATION_STATE SendAuthorizationState;
  NDIS_PORT_AUTHORIZATION_STATE RcvAuthorizationState;
};

struct _WDI_MAC_ADDRESS {
  UINT8 Address[6];
};

struct _SCATTER_GATHER_LIST {
  ULONG NumberOfElements;
  ULONG_PTR Reserved;
  SCATTER_GATHER_ELEMENT Elements[0];
};

struct _WDI_TXRX_TARGET_CONFIGURATION {
  WDI_TXRX_PARAMETERS TxRxParams;
  UINT8 MaxNumPorts;
  UINT8 MaxNumPeers;
};

struct _NDIS_MINIPORT_RESTART_PARAMETERS {
  struct NDIS_OBJECT_HEADER Header;
  PNDIS_RESTART_ATTRIBUTES RestartAttributes;
  ULONG Flags;
};

struct _NDIS_RECEIVE_THROTTLE_PARAMETERS {
  ULONG MaxNblsToIndicate;
  uint MoreNblsPending : 1;
};

struct _TAL_TXRX_PARAMETERS {
  UINT16 MaxOutstandingTransfers;
};

struct _NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS {
  struct NDIS_OBJECT_HEADER Header;
  ULONG WdiVersion;
  MINIPORT_WDI_ALLOCATE_ADAPTER_HANDLER AllocateAdapterHandler;
  MINIPORT_WDI_FREE_ADAPTER_HANDLER FreeAdapterHandler;
  MINIPORT_WDI_OPEN_ADAPTER_HANDLER OpenAdapterHandler;
  MINIPORT_WDI_CLOSE_ADAPTER_HANDLER CloseAdapterHandler;
  MINIPORT_WDI_START_OPERATION_HANDLER StartOperationHandler;
  MINIPORT_WDI_STOP_OPERATION_HANDLER StopOperationHandler;
  MINIPORT_WDI_POST_PAUSE_HANDLER PostPauseHandler;
  MINIPORT_WDI_POST_RESTART_HANDLER PostRestartHandler;
  MINIPORT_WDI_HANG_DIAGNOSE_HANDLER HangDiagnoseHandler;
  MINIPORT_WDI_TAL_TXRX_INITIALIZE_HANDLER TalTxRxInitializeHandler;
  MINIPORT_WDI_TAL_TXRX_DEINITIALIZE_HANDLER TalTxRxDeinitializeHandler;
  MINIPORT_WDI_IDLE_NOTIFICATION_HANDLER LeIdleNotificationHandler;
  MINIPORT_WDI_CANCEL_IDLE_NOTIFICATION_HANDLER LeCancelIdleNotificationHandler;
};

typedef struct _NDIS_MINIPORT_INTERRUPT_CHARACTERISTICS
    _NDIS_MINIPORT_INTERRUPT_CHARACTERISTICS,
    *P_NDIS_MINIPORT_INTERRUPT_CHARACTERISTICS;

typedef uchar *PBOOLEAN;

typedef ULONG *PULONG;

typedef BOOLEAN(MINIPORT_ISR)(NDIS_HANDLE, PBOOLEAN, PULONG);

typedef MINIPORT_ISR *MINIPORT_ISR_HANDLER;

typedef void(MINIPORT_INTERRUPT_DPC)(NDIS_HANDLE, PVOID, PVOID, PVOID);

typedef MINIPORT_INTERRUPT_DPC *MINIPORT_INTERRUPT_DPC_HANDLER;

typedef void(MINIPORT_DISABLE_INTERRUPT)(NDIS_HANDLE);

typedef MINIPORT_DISABLE_INTERRUPT *MINIPORT_DISABLE_INTERRUPT_HANDLER;

typedef void(MINIPORT_ENABLE_INTERRUPT)(NDIS_HANDLE);

typedef MINIPORT_ENABLE_INTERRUPT *MINIPORT_ENABLE_INTERRUPT_HANDLER;

typedef BOOLEAN(MINIPORT_MESSAGE_INTERRUPT)(NDIS_HANDLE, ULONG, PBOOLEAN,
                                            PULONG);

typedef MINIPORT_MESSAGE_INTERRUPT *MINIPORT_MSI_ISR_HANDLER;

typedef void(MINIPORT_MESSAGE_INTERRUPT_DPC)(NDIS_HANDLE, ULONG, PVOID, PVOID,
                                             PVOID);

typedef MINIPORT_MESSAGE_INTERRUPT_DPC *MINIPORT_MSI_INTERRUPT_DPC_HANDLER;

typedef void(MINIPORT_DISABLE_MESSAGE_INTERRUPT)(NDIS_HANDLE, ULONG);

typedef MINIPORT_DISABLE_MESSAGE_INTERRUPT
    *MINIPORT_DISABLE_MSI_INTERRUPT_HANDLER;

typedef void(MINIPORT_ENABLE_MESSAGE_INTERRUPT)(NDIS_HANDLE, ULONG);

typedef MINIPORT_ENABLE_MESSAGE_INTERRUPT
    *MINIPORT_ENABLE_MSI_INTERRUPT_HANDLER;

typedef enum _NDIS_INTERRUPT_TYPE NDIS_INTERRUPT_TYPE;

typedef struct _IO_INTERRUPT_MESSAGE_INFO *PIO_INTERRUPT_MESSAGE_INFO;

struct _NDIS_MINIPORT_INTERRUPT_CHARACTERISTICS {
  struct NDIS_OBJECT_HEADER Header;
  MINIPORT_ISR_HANDLER InterruptHandler;
  MINIPORT_INTERRUPT_DPC_HANDLER InterruptDpcHandler;
  MINIPORT_DISABLE_INTERRUPT_HANDLER DisableInterruptHandler;
  MINIPORT_ENABLE_INTERRUPT_HANDLER EnableInterruptHandler;
  BOOLEAN MsiSupported;
  BOOLEAN MsiSyncWithAllMessages;
  MINIPORT_MSI_ISR_HANDLER MessageInterruptHandler;
  MINIPORT_MSI_INTERRUPT_DPC_HANDLER MessageInterruptDpcHandler;
  MINIPORT_DISABLE_MSI_INTERRUPT_HANDLER DisableMessageInterruptHandler;
  MINIPORT_ENABLE_MSI_INTERRUPT_HANDLER EnableMessageInterruptHandler;
  NDIS_INTERRUPT_TYPE InterruptType;
  PIO_INTERRUPT_MESSAGE_INFO MessageInfoTable;
};

typedef struct _NDIS_OBJECT_HEADER _NDIS_OBJECT_HEADER, *P_NDIS_OBJECT_HEADER;

struct _NDIS_OBJECT_HEADER {
  UCHAR Type;
  UCHAR Revision;
  USHORT Size;
};

typedef struct _NDIS_PORT_CHARACTERISTICS _NDIS_PORT_CHARACTERISTICS,
    *P_NDIS_PORT_CHARACTERISTICS;

typedef ULONG NDIS_PORT_NUMBER;

typedef enum _NDIS_PORT_TYPE {
  NdisPortTypeUndefined = 0,
  NdisPortTypeBridge = 1,
  NdisPortTypeRasConnection = 2,
  NdisPortType8021xSupplicant = 3,
  NdisPortTypeMax = 4
} _NDIS_PORT_TYPE;

typedef enum _NDIS_PORT_TYPE NDIS_PORT_TYPE;

typedef enum _NET_IF_MEDIA_CONNECT_STATE {
  MediaConnectStateUnknown = 0,
  MediaConnectStateConnected = 1,
  MediaConnectStateDisconnected = 2
} _NET_IF_MEDIA_CONNECT_STATE;

typedef enum _NET_IF_MEDIA_CONNECT_STATE NET_IF_MEDIA_CONNECT_STATE;

typedef NET_IF_MEDIA_CONNECT_STATE NDIS_MEDIA_CONNECT_STATE;

typedef enum _NET_IF_DIRECTION_TYPE {
  NET_IF_DIRECTION_SENDRECEIVE = 0,
  NET_IF_DIRECTION_SENDONLY = 1,
  NET_IF_DIRECTION_RECEIVEONLY = 2,
  NET_IF_DIRECTION_MAXIMUM = 3
} _NET_IF_DIRECTION_TYPE;

typedef enum _NET_IF_DIRECTION_TYPE NET_IF_DIRECTION_TYPE;

struct _NDIS_PORT_CHARACTERISTICS {
  struct NDIS_OBJECT_HEADER Header;
  NDIS_PORT_NUMBER PortNumber;
  ULONG Flags;
  NDIS_PORT_TYPE Type;
  NDIS_MEDIA_CONNECT_STATE MediaConnectState;
  ULONG64 XmitLinkSpeed;
  ULONG64 RcvLinkSpeed;
  NET_IF_DIRECTION_TYPE Direction;
  NDIS_PORT_CONTROL_STATE SendControlState;
  NDIS_PORT_CONTROL_STATE RcvControlState;
  NDIS_PORT_AUTHORIZATION_STATE SendAuthorizationState;
  NDIS_PORT_AUTHORIZATION_STATE RcvAuthorizationState;
};

typedef struct _NDIS_SG_DMA_DESCRIPTION _NDIS_SG_DMA_DESCRIPTION,
    *P_NDIS_SG_DMA_DESCRIPTION;

typedef void(MINIPORT_PROCESS_SG_LIST)(PDEVICE_OBJECT, PVOID,
                                       PSCATTER_GATHER_LIST, PVOID);

typedef MINIPORT_PROCESS_SG_LIST *MINIPORT_PROCESS_SG_LIST_HANDLER;

typedef PHYSICAL_ADDRESS *PNDIS_PHYSICAL_ADDRESS;

typedef void(MINIPORT_ALLOCATE_SHARED_MEM_COMPLETE)(NDIS_HANDLE, PVOID,
                                                    PNDIS_PHYSICAL_ADDRESS,
                                                    ULONG, PVOID);

typedef MINIPORT_ALLOCATE_SHARED_MEM_COMPLETE
    *MINIPORT_ALLOCATE_SHARED_MEM_COMPLETE_HANDLER;

struct _NDIS_SG_DMA_DESCRIPTION {
  struct NDIS_OBJECT_HEADER Header;
  ULONG Flags;
  ULONG MaximumPhysicalMapping;
  MINIPORT_PROCESS_SG_LIST_HANDLER ProcessSGListHandler;
  MINIPORT_ALLOCATE_SHARED_MEM_COMPLETE_HANDLER
      SharedMemAllocateCompleteHandler;
  ULONG ScatterGatherListSize;
};

typedef struct _NDIS_STATUS_INDICATION _NDIS_STATUS_INDICATION,
    *P_NDIS_STATUS_INDICATION;

struct _NDIS_STATUS_INDICATION {
  struct NDIS_OBJECT_HEADER Header;
  NDIS_HANDLE SourceHandle;
  NDIS_PORT_NUMBER PortNumber;
  NDIS_STATUS StatusCode;
  ULONG Flags;
  NDIS_HANDLE DestinationHandle;
  PVOID RequestId;
  PVOID StatusBuffer;
  ULONG StatusBufferSize;
  GUID Guid;
  PVOID NdisReserved[4];
};

typedef struct _NDIS_TIMER_CHARACTERISTICS _NDIS_TIMER_CHARACTERISTICS,
    *P_NDIS_TIMER_CHARACTERISTICS;

typedef void(NDIS_TIMER_FUNCTION)(PVOID, PVOID, PVOID, PVOID);

typedef NDIS_TIMER_FUNCTION *PNDIS_TIMER_FUNCTION;

struct _NDIS_TIMER_CHARACTERISTICS {
  struct NDIS_OBJECT_HEADER Header;
  ULONG AllocationTag;
  PNDIS_TIMER_FUNCTION TimerFunction;
  PVOID FunctionContext;
};

typedef struct _NET_BUFFER_DATA _NET_BUFFER_DATA, *P_NET_BUFFER_DATA;

typedef union _union_505 _union_505, *P_union_505;

union _union_505 {
  ULONG DataLength;
  SIZE_T stDataLength;
};

struct _NET_BUFFER_DATA {
  PNET_BUFFER Next;
  PMDL CurrentMdl;
  ULONG CurrentMdlOffset;
  union _union_505 field3_0x18;
  PMDL MdlChain;
  ULONG DataOffset;
};

typedef union _NET_BUFFER_DATA_LENGTH _NET_BUFFER_DATA_LENGTH,
    *P_NET_BUFFER_DATA_LENGTH;

union _NET_BUFFER_DATA_LENGTH {
  ULONG DataLength;
  SIZE_T stDataLength;
};

typedef struct _NET_BUFFER_LIST_DATA _NET_BUFFER_LIST_DATA,
    *P_NET_BUFFER_LIST_DATA;

struct _NET_BUFFER_LIST_DATA {
  PNET_BUFFER_LIST Next;
  PNET_BUFFER FirstNetBuffer;
};

typedef struct _NET_BUFFER_LIST_POOL_PARAMETERS
    _NET_BUFFER_LIST_POOL_PARAMETERS,
    *P_NET_BUFFER_LIST_POOL_PARAMETERS;

struct _NET_BUFFER_LIST_POOL_PARAMETERS {
  struct NDIS_OBJECT_HEADER Header;
  UCHAR ProtocolId;
  BOOLEAN fAllocateNetBuffer;
  USHORT ContextSize;
  ULONG PoolTag;
  ULONG DataSize;
};

typedef struct _NET_PNP_EVENT _NET_PNP_EVENT, *P_NET_PNP_EVENT;

typedef enum _NET_PNP_EVENT_CODE {
  NetEventSetPower = 0,
  NetEventQueryPower = 1,
  NetEventQueryRemoveDevice = 2,
  NetEventCancelRemoveDevice = 3,
  NetEventReconfigure = 4,
  NetEventBindList = 5,
  NetEventBindsComplete = 6,
  NetEventPnPCapabilities = 7,
  NetEventPause = 8,
  NetEventRestart = 9,
  NetEventPortActivation = 10,
  NetEventPortDeactivation = 11,
  NetEventIMReEnableDevice = 12,
  NetEventNDKEnable = 13,
  NetEventNDKDisable = 14,
  NetEventFilterPreDetach = 15,
  NetEventBindFailed = 16,
  NetEventSwitchActivate = 17,
  NetEventAllowBindsAbove = 18,
  NetEventInhibitBindsAbove = 19,
  NetEventAllowStart = 20,
  NetEventRequirePause = 21,
  NetEventUploadGftFlowEntries = 22,
  NetEventMaximum = 23
} _NET_PNP_EVENT_CODE;

typedef enum _NET_PNP_EVENT_CODE NET_PNP_EVENT_CODE;

struct _NET_PNP_EVENT {
  NET_PNP_EVENT_CODE NetEvent;
  PVOID Buffer;
  ULONG BufferLength;
  ULONG_PTR NdisReserved[4];
  ULONG_PTR TransportReserved[4];
  ULONG_PTR TdiReserved[4];
  ULONG_PTR TdiClientReserved[4];
};

typedef struct _NET_PNP_EVENT_NOTIFICATION _NET_PNP_EVENT_NOTIFICATION,
    *P_NET_PNP_EVENT_NOTIFICATION;

typedef struct _NET_PNP_EVENT NET_PNP_EVENT;

struct _NET_PNP_EVENT_NOTIFICATION {
  struct NDIS_OBJECT_HEADER Header;
  NDIS_PORT_NUMBER PortNumber;
  NET_PNP_EVENT NetPnPEvent;
  ULONG Flags;
};

typedef struct _OBJECT_ATTRIBUTES _OBJECT_ATTRIBUTES, *P_OBJECT_ATTRIBUTES;

struct _OBJECT_ATTRIBUTES {
  ULONG Length;
  HANDLE RootDirectory;
  PUNICODE_STRING ObjectName;
  ULONG Attributes;
  PVOID SecurityDescriptor;
  PVOID SecurityQualityOfService;
};

typedef struct _PORT_COMMON_INFO _PORT_COMMON_INFO, *P_PORT_COMMON_INFO;

/* WARNING! conflicting data type names: /winsmcrd.h/UCHAR - /WinDef.h/UCHAR */

typedef struct _BATCH_INDICATION_CONTEXT *PBATCH_INDICATION_CONTEXT;

typedef struct _CHNL_COMM_CONTEXT *PCHNL_COMM_CONTEXT;

typedef struct _DOT11D_CONTEXT *PDOT11D_CONTEXT;

typedef struct _EXT_PWR_INFO_CONTEXT EXT_PWR_INFO_CONTEXT;

typedef EXT_PWR_INFO_CONTEXT *PEXT_PWR_INFO_CONTEXT;

typedef struct _TX_INTR_MITIGATE_CONTEXT _TX_INTR_MITIGATE_CONTEXT,
    *P_TX_INTR_MITIGATE_CONTEXT;

typedef struct _TX_INTR_MITIGATE_CONTEXT TX_INTR_MITIGATE_CONTEXT;

typedef TX_INTR_MITIGATE_CONTEXT *PTX_INTR_MITIGATE_CONTEXT;

struct _PORT_COMMON_INFO {
  PVOID ParentAdapter;
  UCHAR Unknown1[34944];
  PBATCH_INDICATION_CONTEXT BatchIndicationContext;
  PCHNL_COMM_CONTEXT ChnlCommContext;
  UCHAR Unknown2[48];
  PDOT11D_CONTEXT Dot11dContext;
  UCHAR Unknown3[8];
  PEXT_PWR_INFO_CONTEXT ExtPwrInfoContext;
  UCHAR Unknown4[8];
  PTX_INTR_MITIGATE_CONTEXT TxIntrMitigateContext;
  PVOID QueueHead1;
  PVOID QueueHead2;
  UCHAR Unknown5[20];
};

struct _TX_INTR_MITIGATE_CONTEXT {
  UCHAR Reserved[32];
};

typedef struct _STRING _STRING, *P_STRING;

struct _STRING {
  USHORT Length;
  USHORT MaximumLength;
  PCHAR Buffer;
};

typedef struct _WIFI_ADAPTER _WIFI_ADAPTER, *P_WIFI_ADAPTER;

typedef struct _PORT_COMMON_INFO PORT_COMMON_INFO;

typedef PORT_COMMON_INFO *PPORT_COMMON_INFO;

typedef struct _WIFI_ADAPTER {
  // ── Campos iniciales (0x000 - 0x048) ──
  NDIS_HANDLE MiniportAdapterHandle;     // +0x000 (param_1)
  UCHAR Pad1[0x18];                      // +0x008
  PDEVICE_OBJECT PhysicalDeviceObject;   // +0x020 (puVar1 + 4)
  PDEVICE_OBJECT FunctionalDeviceObject; // +0x028 (puVar1 + 5)
  PDEVICE_OBJECT NextDeviceObject;       // +0x030 (puVar1 + 6)
  UCHAR DeviceStackDepth;                // +0x038 (puVar1[6] + 0x4C + 1)
  UCHAR Pad2[0x07];                      // +0x039
  PVOID WdfDeviceContext;                // +0x040
  UCHAR Pad3[0x44];                      // +0x048
  PVOID PnpWorkItem;  // +0x088 (puVar1 + 0x77 = +0x3B8... wait)
  UCHAR Pad3b[0x1A4]; // +0x090
  ULONG IsActive;     // +0x234 (puVar1 + 0x84)
  UCHAR Pad4[0x1A];   // +0x238

  // ── Sub-estructura 1 (0x648) ──
  PVOID SubContext_0x648; // +0x648 (local_118[0xc9])
  UCHAR Pad5[0x88];       // +0x650

  // ── PortCommonInfo (0x6D8) ──
  PPORT_COMMON_INFO PortCommonInfo; // +0x6D8 (local_118[0xdb])
  UCHAR Pad6[0x40];                 // +0x6E0

  // ── DeviceId y Flags ──
  USHORT DeviceId;              // +0x1D2 (check == 0x39)
  UCHAR Pad7[0x62CA48 - 0x1D4]; // +0x1D4

  // ── Flags de capacidades hardware ──
  UCHAR FlagA_0x62CFAF;  // +0x62CFAF
  UCHAR FlagC1_0x62CFB1; // +0x62CFB1
  UCHAR FlagC2_0x62CFB2; // +0x62CFB2
  UCHAR Pad8[0x02];      // +0x62CFB3
  UCHAR FlagB1_0x62CFB5; // +0x62CFB5
  UCHAR FlagB2_0x62CFB6; // +0x62CFB6
  UCHAR FlagB3_0x62CFB7; // +0x62CFB7
  UCHAR Pad9[0x8];       // +0x62CFB8

  // ── Más campos ──
  UCHAR Flag_0xC59EB;   // +0xC59EB (RxHandleInterrupt flag)
  UCHAR Pad10[0x3D6F0]; // +0xC59EC

  // ── Virtual call table ──
  PVOID VirtualCallTable; // +0x0B28 (local_118[0x165])
  // ... más padding hasta 0x1036AB ...

  // ── State Machine ──
  UCHAR StateCounter;   // +0x1036AB
  UCHAR StateSnapshot1; // +0x1036AC
  UCHAR StateSnapshot2; // +0x1036AD
  UCHAR StateSnapshot3; // +0x1036AE
  UCHAR StateSnapshot4; // +0x1036AF
  UCHAR StateSnapshot5; // +0x1036B0
  UCHAR StateSnapshot6; // +0x1036B1
  ULONG StateSnapshot7; // +0x1036B2

  // ── Thread Contexts ──
  UCHAR Pad11[0x10323A - 0x1036B6]; // ...
  PVOID RxHandleInterruptContext;   // +0x10323A
  UCHAR Pad12[0x0B];                // +0x103242
  UCHAR InterruptThreadFlag;        // +0x103246
  UCHAR Pad13[0x01];                // +0x103247
  PVOID InterruptThreadContext;     // +0x103248

  // ── Otros campos ──
  UCHAR Flag_0x102F3A; // +0x102F3A (seteado a 0x31)
  UCHAR Flag_0x103246; // +0x103246 (InterruptThread flag)
  UCHAR Flag_0x103254; // +0x103254 (copiado de sub-struct)
  UCHAR Flag_0xEEA;    // +0xEEA (IsActive final)
  UCHAR Flag_0xADD;    // +0xADD (PnP flag)

  // ── State Array ──
  DWORD StateArray[1]; // +0x81B55C

  // ── Buffer grande ──
  UCHAR LargeBuffer[2000]; // +0x8179D4

  UCHAR Remaining[0x81B690 - 0x81B560]; // hasta el final
} WIFI_ADAPTER, *PWIFI_ADAPTER;

typedef struct _ADAPTER_SUB_CONTEXT_LIST ADAPTER_SUB_CONTEXT_LIST;

typedef struct _ADAPTER_THREAD_CONTEXT ADAPTER_THREAD_CONTEXT;

typedef struct _BATCH_INDICATION_CONTEXT BATCH_INDICATION_CONTEXT;

typedef struct C_SCOPE_TABLE C_SCOPE_TABLE, *PC_SCOPE_TABLE;

struct C_SCOPE_TABLE {
  void *Begin;
  void *End;
  void *Handler;
  void *Target;
};

typedef struct _CHNL_COMM_CONTEXT CHNL_COMM_CONTEXT;

typedef struct CMSPAddress CMSPAddress, *PCMSPAddress;

struct CMSPAddress {};

typedef struct _CONTEXT CONTEXT;

typedef struct CPullPin CPullPin, *PCPullPin;

struct CPullPin {};

typedef struct CUSTOM_DEVICE_LOGGING_CONTEXT CUSTOM_DEVICE_LOGGING_CONTEXT,
    *PCUSTOM_DEVICE_LOGGING_CONTEXT;

struct CUSTOM_DEVICE_LOGGING_CONTEXT {
  uchar Padding1[24];
  PVOID ContextPtr;
  uchar Padding2[9];
  uchar TipoBus;
  uchar Padding3[2];
  ULONG Flags;
};

typedef struct DEVICE_LIST_HEAD DEVICE_LIST_HEAD, *PDEVICE_LIST_HEAD;

struct DEVICE_LIST_HEAD {
  void *Flink;
  void *Blink;
  struct DEVICE_LIST_HEAD *Next;
  void *ContextPtr;
  uchar Pad1[9];
  uchar TipoBus;
  uchar Pad2[2];
  uint Flags;
  uchar Pad3a[4];
  void *UnregisterFn;
  uchar Pad3b[28];
};

typedef struct DEVICE_SUB_COMPONENT DEVICE_SUB_COMPONENT,
    *PDEVICE_SUB_COMPONENT;

struct DEVICE_SUB_COMPONENT {
  ulonglong State;
  void *Name;
  void *Context;
  void *Reserved1;
  ulonglong Flags;
  ulonglong IsActive;
  void *Reserved2;
  void *Reserved3;
};

typedef struct _DOT11D_CONTEXT DOT11D_CONTEXT;

typedef struct _EVENT_DESCRIPTOR EVENT_DESCRIPTOR;

typedef void(KSTART_ROUTINE)(PVOID);

typedef struct NDIS_MINIPORT_DRIVER_CHARACTERISTICS
    NDIS_MINIPORT_DRIVER_CHARACTERISTICS,
    *PNDIS_MINIPORT_DRIVER_CHARACTERISTICS;

struct NDIS_MINIPORT_DRIVER_CHARACTERISTICS {
  struct NDIS_OBJECT_HEADER Header;
  uchar MajorNdisVersion;
  uchar MinorNdisVersion;
  ushort MaxNumberOfInterfaces;
  uchar Reserved[8];
  PVOID SetOptionsHandler;
  PVOID InitializeHandlerEx;
  PVOID HaltHandlerEx;
  PVOID UnloadHandler;
  PVOID MiniportPauseHandler;
  PVOID MiniportRestartHandler;
  PVOID OidRequestHandler;
  PVOID DirectOidRequestHandler;
  PVOID SendNetBufferListsHandler;
  PVOID ReturnNetBufferListsHandler;
  PVOID CancelSendHandler;
  PVOID CheckForHangHandlerEx;
  PVOID ResetHandlerEx;
  PVOID DevicePnPEventNotifyHandler;
  PVOID ShutdownHandlerEx;
  PVOID CancelSendNblHandler;
  PVOID IndicateWolPatternHandler;
};

typedef struct _NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS
    NDIS_MINIPORT_DRIVER_WDI_CHARACTERISTICS;

typedef struct _NET_BUFFER_DATA NET_BUFFER_DATA;

typedef union _NET_BUFFER_DATA_LENGTH NET_BUFFER_DATA_LENGTH;

typedef struct _NET_BUFFER_LIST_DATA NET_BUFFER_LIST_DATA;

typedef struct _ADAPTER_SUB_CONTEXT_LIST *PADAPTER_SUB_CONTEXT_LIST;

typedef struct _CALLBACK_OBJECT *PCALLBACK_OBJECT;

typedef struct _CLIENT_ID *PCLIENT_ID;

typedef struct _EVENT_DATA_DESCRIPTOR *PEVENT_DATA_DESCRIPTOR;

typedef struct _EVENT_FILTER_DESCRIPTOR *PEVENT_FILTER_DESCRIPTOR;

typedef NTSTATUS (*PFN_LOG_DISPATCH)(PVOID, ULONG, PVOID, ULONG, PVOID, ULONG,
                                     PVOID, ULONG, PVOID, ULONG, PVOID);

typedef KSTART_ROUTINE *PKSTART_ROUTINE;

typedef struct _NDIS_CONFIGURATION_PARAMETER *PNDIS_CONFIGURATION_PARAMETER;

typedef struct _NDIS_EVENT *PNDIS_EVENT;

typedef struct _NDIS_STATUS_INDICATION *PNDIS_STATUS_INDICATION;

typedef struct WDF_BIND_INFO WDF_BIND_INFO, *PWDF_BIND_INFO;

typedef struct WDF_VERSION WDF_VERSION, *PWDF_VERSION;

struct WDF_VERSION {
  uint Major;
  uint Minor;
  uint Build;
};

struct WDF_BIND_INFO {
  uint Size;
  char *ComponentName;
  struct WDF_VERSION Version;
  uint FuncCount;
  void *FuncTable;
  void *Out0;
};

typedef struct _WIFI_ADAPTER WIFI_ADAPTER;

typedef WIFI_ADAPTER *PWIFI_ADAPTER;

typedef struct RUNTIME_FUNCTION RUNTIME_FUNCTION, *PRUNTIME_FUNCTION;

struct RUNTIME_FUNCTION {
  void *FunctionStart;
  void *FunctionEnd;
  void *UnwindInfo;
};

typedef struct UNWIND_CODE UNWIND_CODE, *PUNWIND_CODE;

struct UNWIND_CODE {
  char PrologOff;
  uchar UnwindOp : 4;
  uchar OpInfo : 4;
};

typedef struct UNWIND_INFO_HDR UNWIND_INFO_HDR, *PUNWIND_INFO_HDR;

struct UNWIND_INFO_HDR {
  uchar Version : 3;
  uchar Flags : 5;
  uchar PrologSize;
  uchar CntUnwindCodes;
  uchar FrameRegister : 4;
  uchar FrameOffset : 4;
};

typedef struct WDF_DRIVER_CONFIG WDF_DRIVER_CONFIG, *PWDF_DRIVER_CONFIG;

struct WDF_DRIVER_CONFIG {
  uint Size;
  void *EvtDriverUnload;
  uint Flags;
};

typedef struct WDF_DRIVER_GLOBALS WDF_DRIVER_GLOBALS, *PWDF_DRIVER_GLOBALS;

struct WDF_DRIVER_GLOBALS {
  uchar Unknown0[8];
  uint Flags;
  uchar Unknown1[36];
  uchar HookFlag;
};

typedef struct WDI_MESSAGE_HEADER WDI_MESSAGE_HEADER, *PWDI_MESSAGE_HEADER;

struct WDI_MESSAGE_HEADER {
  ushort PortId;
  ushort Reserved;
  uint TransactionId;
  uint Status;
  uint IhvSpecificId;
};
