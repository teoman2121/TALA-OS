/* TALA-OS icin gereken UEFI tanimlari (32 ve 64 bit mimariler) */
typedef __UINT64_TYPE__ u64;
typedef __UINT32_TYPE__ u32;
typedef __UINT16_TYPE__ u16;
typedef __UINT8_TYPE__ u8;
typedef __INT64_TYPE__ i64;
typedef __INT32_TYPE__ i32;
typedef __INT16_TYPE__ i16;
typedef __INT8_TYPE__ i8;
typedef __UINTPTR_TYPE__ UINTN; /* UEFI'de isaretci genisliginde */
typedef UINTN STATUS;
typedef void *HANDLE;
typedef u16 CH;
#define NULL ((void *)0)
#define EFI_ERR(n) (((UINTN)1 << (sizeof(UINTN) * 8 - 1)) | (n))
#define ERR(s) ((UINTN)(s) >> (sizeof(UINTN) * 8 - 1))

typedef struct { u32 a; u16 b, c; u8 d[8]; } GUID;
typedef struct { u64 sig; u32 rev, size, crc, res; } HDR;
typedef struct { u16 year; u8 month, day, hour, minute, second, p1; u32 ns; i16 tz; u8 dl, p2; } TIME;

typedef struct { u16 scan; CH uni; } KEY;
typedef struct { KEY key; u32 shift; u8 toggle; } KEYDATA;
typedef struct TIEX TIEX;
struct TIEX {
    void *Reset;
    STATUS (*ReadKey)(TIEX *, KEYDATA *);
};
typedef struct CONIN CONIN;
struct CONIN { void *Reset; STATUS (*ReadKey)(CONIN *, KEY *); void *WaitForKey; };

typedef struct {
    HDR h;
    UINTN (*RaiseTPL)(UINTN);
    void (*RestoreTPL)(UINTN);
    void *AllocatePages, *FreePages;
    STATUS (*GetMemoryMap)(UINTN *, void *, UINTN *, UINTN *, u32 *);
    STATUS (*AllocatePool)(u32, UINTN, void **);
    STATUS (*FreePool)(void *);
    STATUS (*CreateEvent)(u32, UINTN, void *, void *, void **);
    STATUS (*SetTimer)(void *, u32, u64);
    STATUS (*WaitForEvent)(UINTN, void **, UINTN *);
    STATUS (*SignalEvent)(void *);
    void *CloseEvent, *CheckEvent;
    STATUS (*InstallPI)(HANDLE *, GUID *, u32, void *);
    void *ReinstallPI, *UninstallPI;
    STATUS (*HandleProtocol)(HANDLE, GUID *, void **);
    void *Reserved, *RegisterPN, *LocateHandle, *LocateDevicePath, *InstallCT;
    STATUS (*LoadImage)(u8, HANDLE, void *, void *, UINTN, HANDLE *);
    STATUS (*StartImage)(HANDLE, UINTN *, CH **);
    void *Exit, *UnloadImage, *ExitBootServices, *GetNMC;
    STATUS (*Stall)(UINTN);
    STATUS (*SetWatchdogTimer)(UINTN, u64, UINTN, CH *);
    STATUS (*ConnectController)(HANDLE, HANDLE *, void *, u8);
    void *DisconnectController, *OpenProtocol, *CloseProtocol, *OPI, *PPH;
    STATUS (*LocateHandleBuffer)(u32, GUID *, void *, UINTN *, HANDLE **);
    STATUS (*LocateProtocol)(GUID *, void *, void **);
} BOOT;

typedef struct {
    HDR h;
    STATUS (*GetTime)(TIME *, void *);
    void *SetTime, *GetWT, *SetWT, *SetVAM, *ConvertPointer;
    STATUS (*GetVariable)(CH *, GUID *, u32 *, UINTN *, void *);
    void *GetNVN;
    STATUS (*SetVariable)(CH *, GUID *, u32, UINTN, void *);
    void *GetNHMC;
    void (*ResetSystem)(u32, STATUS, UINTN, void *);
} RUNTIME;

typedef struct {
    HDR h;
    CH *vendor;
    u32 revision;
    HANDLE inh;
    CONIN *in;
    HANDLE outh;
    void *out;
    HANDLE errh;
    void *err;
    RUNTIME *rt;
    BOOT *bs;
    UINTN ntables;
    void *tables;
} SYSTAB;

typedef struct { u32 version, w, h, format, rm, gm, bm, xm, ppsl; } GOPINFO;
typedef struct { u32 max, mode; GOPINFO *info; UINTN infosize; u64 fb; UINTN fbsize; } GOPMODE;
typedef struct GOP GOP;
struct GOP {
    STATUS (*QueryMode)(GOP *, u32, UINTN *, GOPINFO **);
    STATUS (*SetMode)(GOP *, u32);
    STATUS (*Blt)(GOP *, u32 *, u32, UINTN, UINTN, UINTN, UINTN, UINTN, UINTN, UINTN);
    GOPMODE *mode;
};

typedef struct { i32 x, y, z; u8 left, right; } SPSTATE;
typedef struct { u64 rx, ry, rz; u8 left, right; } SPMODE;
typedef struct SPTR SPTR;
struct SPTR { STATUS (*Reset)(SPTR *, u8); STATUS (*GetState)(SPTR *, SPSTATE *); void *wait; SPMODE *mode; };
typedef struct { u64 x, y, z; u32 buttons; } APSTATE;
typedef struct { u64 minx, miny, minz, maxx, maxy, maxz; u32 attr; } APMODE;
typedef struct APTR APTR;
struct APTR { STATUS (*Reset)(APTR *, u8); STATUS (*GetState)(APTR *, APSTATE *); void *wait; APMODE *mode; };

typedef struct FILEP FILEP;
struct FILEP {
    u64 rev;
    STATUS (*Open)(FILEP *, FILEP **, CH *, u64, u64);
    STATUS (*Close)(FILEP *);
    STATUS (*Delete)(FILEP *);
    STATUS (*Read)(FILEP *, UINTN *, void *);
    STATUS (*Write)(FILEP *, UINTN *, void *);
    void *GetPosition;
    STATUS (*SetPosition)(FILEP *, u64);
    STATUS (*GetInfo)(FILEP *, GUID *, UINTN *, void *);
    STATUS (*SetInfo)(FILEP *, GUID *, UINTN, void *);
    STATUS (*Flush)(FILEP *);
};
typedef struct SFS SFS;
struct SFS { u64 rev; STATUS (*OpenVolume)(SFS *, FILEP **); };
typedef struct { u32 rev; HANDLE parent; SYSTAB *st; HANDLE device; void *path, *reserved; u32 optsize; void *opts; void *base; u64 size; } LOADED;
typedef struct { u64 size, fsize, psize; TIME c, a, m; u64 attr; CH name[1]; } FINFO;
typedef struct { u64 size; u8 ro; u64 vsize, free; u32 bsize; CH label[1]; } FSINFO;

/* USB */
typedef struct { u8 len, type, num, alt, neps, cls, sub, proto, str; } IFDESC;
typedef struct { u8 len, type, addr, attr, mps_lo, mps_hi, interval; } EPDESC;
typedef struct { u8 len, type, bcd_lo, bcd_hi, cls, sub, proto, mps0, vid_lo, vid_hi, pid_lo, pid_hi, rest[6]; } DEVDESC;
typedef struct { u8 reqtype, request; u16 value, index, length; } USBREQ;
typedef STATUS (*USBCB)(void *, UINTN, void *, u32);
typedef struct USBIO USBIO;
struct USBIO {
    STATUS (*Control)(USBIO *, USBREQ *, u32, u32, void *, UINTN, u32 *);
    void *Bulk;
    STATUS (*AsyncInt)(USBIO *, u8, u8, UINTN, UINTN, USBCB, void *);
    void *SyncInt, *Iso, *AsyncIso;
    STATUS (*GetDevice)(USBIO *, DEVDESC *);
    void *GetConfig;
    STATUS (*GetInterface)(USBIO *, IFDESC *);
    STATUS (*GetEndpoint)(USBIO *, u8, EPDESC *);
};

typedef struct PCIIO PCIIO;
struct PCIIO {
    void *PollMem, *PollIo;
    STATUS (*MemRead)(PCIIO *, u32, u8, u64, UINTN, void *);
    STATUS (*MemWrite)(PCIIO *, u32, u8, u64, UINTN, void *);
    STATUS (*IoRead)(PCIIO *, u32, u8, u64, UINTN, void *);
    STATUS (*IoWrite)(PCIIO *, u32, u8, u64, UINTN, void *);
    STATUS (*CfgRead)(PCIIO *, u32, u32, UINTN, void *);
};

/* Ag bagdastirici bilgisi (salt okunur) */
typedef struct { u8 a[32]; } MACADDR;
typedef struct {
    u32 state, hwsize, hdrsize, maxpacket, nvsize, nvaccess, filtermask, filterset, maxmc, mccount;
    MACADDR mc[16];
    MACADDR current, broadcast, permanent;
    u8 iftype, changeable, multitx, mediasup, media;
} SNPMODE;
typedef struct {
    u64 rev;
    void *Start, *Stop, *Initialize, *Reset, *Shutdown, *ReceiveFilters, *StationAddress, *Statistics, *MCastIpToMac;
    void *NvData, *GetStatus, *Transmit, *Receive, *WaitForPacket;
    SNPMODE *mode;
} SNP;

static GUID G_GOP = {0x9042a9de, 0x23dc, 0x4a38, {0x96, 0xfb, 0x7a, 0xde, 0xd0, 0x80, 0x51, 0x6a}};
static GUID G_TIEX = {0xdd9e7534, 0x7762, 0x4698, {0x8c, 0x14, 0xf5, 0x85, 0x17, 0xa6, 0x25, 0xaa}};
static GUID G_SPTR = {0x31878c87, 0x0b75, 0x11d5, {0x9a, 0x4f, 0x00, 0x90, 0x27, 0x3f, 0xc1, 0x4d}};
static GUID G_APTR = {0x8d59d32b, 0xc655, 0x4ae9, {0x9b, 0x15, 0xf2, 0x59, 0x04, 0x99, 0x2a, 0x43}};
static GUID G_DEVPATH = {0x09576e91, 0x6d3f, 0x11d2, {0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b}};
static GUID G_ACPI = {0x8868e871, 0xe4f1, 0x11d3, {0xbc, 0x22, 0x00, 0x80, 0xc7, 0x3c, 0x88, 0x81}};
typedef struct { GUID guid; void *table; } CONFTAB;
static GUID G_SFS = {0x964e5b22, 0x6459, 0x11d2, {0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b}};
static GUID G_LOADED = {0x5b1b31a1, 0x9562, 0x11d2, {0x8e, 0x3f, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b}};
static GUID G_FILEINFO = {0x09576e92, 0x6d3f, 0x11d2, {0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b}};
static GUID G_FSINFO = {0x09576e93, 0x6d3f, 0x11d2, {0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b}};
static GUID G_USBIO = {0x2b2f68d6, 0x0cd2, 0x44cf, {0x8e, 0x8b, 0xbb, 0xa2, 0x0b, 0x1b, 0x5b, 0x75}};
static GUID G_PCIIO = {0x4cf5b200, 0x68b8, 0x4ca5, {0x9e, 0xec, 0xb2, 0x3e, 0x3f, 0x50, 0x02, 0x9a}};
static GUID G_SNP = {0xa19832b9, 0xac25, 0x11d3, {0x9a, 0x2d, 0x00, 0x90, 0x27, 0x3f, 0xc1, 0x4d}};
static GUID G_GLOBAL = {0x8be4df61, 0x93ca, 0x11d2, {0xaa, 0x0d, 0x00, 0xe0, 0x98, 0x03, 0x2b, 0x8c}};
/* CPU mimari protokolu: hata (istisna) yakalamak icin (yalnizca ARM64'te kullanilir) */
typedef void (*EXCEPTION_FN)(UINTN, u64 *);
typedef struct { void *flush, *enable, *disable, *getstate, *init; STATUS (*Register)(void *, UINTN, EXCEPTION_FN); } CPUARCH;
/* Zamanlayici mimari protokolu: sistem tikini kisaltarak girdi gecikmesini azaltir */
typedef struct { void *reg; STATUS (*set)(void *, u64); STATUS (*get)(void *, u64 *); void *softint; } TIMERARCH;
static GUID G_TIMER = {0x26baccb3, 0x6f42, 0x11d4, {0xbc, 0xe7, 0x00, 0x80, 0xc7, 0x3c, 0x88, 0x81}};
static GUID G_CPU = {0x26baccb1, 0x6f42, 0x11d4, {0xbc, 0xe7, 0x00, 0x80, 0xc7, 0x3c, 0x88, 0x81}};
