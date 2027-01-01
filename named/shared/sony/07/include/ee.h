#ifndef EE_H
#define EE_H

/* Public types from the game's include/types.h. */
typedef unsigned int size_t;
typedef unsigned char u_char;
typedef unsigned short u_short;
typedef unsigned int u_int;
typedef unsigned long u_long;
typedef int long128 __attribute__((mode(TI)));
typedef unsigned int u_long128 __attribute__((mode(TI)));

struct ThreadParam {
    int status;
    void *entry;
    void *stack;
    int stackSize;
    void *gpReg;
    int initPriority;
    int currentPriority;
    u_int attr;
    u_int option;
    int waitType;
    int waitId;
    int wakeupCount;
};

struct SemaParam {
    int currentCount;
    int maxCount;
    int initCount;
    int numWaitThreads;
    u_int attr;
    u_int option;
};

typedef struct {
    struct {
        unsigned char Resv2;
        unsigned char Sec;
        unsigned char Min;
        unsigned char Hour;
        unsigned char Day;
        unsigned char Month;
        unsigned short Year;
    } _Create;
    struct {
        unsigned char Resv2;
        unsigned char Sec;
        unsigned char Min;
        unsigned char Hour;
        unsigned char Day;
        unsigned char Month;
        unsigned short Year;
    } _Modify;
    unsigned int FileSizeByte;
    unsigned short AttrFile;
    unsigned short Reserve1;
    unsigned int Reserve2;
    unsigned int PdaAplNo;
    unsigned char EntryName[32];
} __attribute__((aligned(64))) sceMcTblGetDir;
typedef void (*CdlCB)();

typedef struct {
    u_char trycount;
    u_char spindlctrl;
    u_char datapattern;
    u_char pad;
} sceCdRMode;

typedef struct {
    u_char minute;
    u_char second;
    u_char sector;
    u_char track;
} sceCdlLOCCD;

typedef struct {
    u_int lsn;
    u_int size;
    char name[16];
    u_char date[8];
} sceCdlFILE;

typedef struct {
    unsigned int psize : 8;
    unsigned int dsize : 24;
    unsigned int daddr;
    unsigned int fcode;
    unsigned int opt;
} sceSifCmdHdr;
typedef void (*sceSifCmdHandler)();

typedef struct {
    sceSifCmdHandler func;
    void *data;
} sceSifCmdData;

typedef struct {
    sceSifCmdHdr chdr;
    void *newaddr;
} sceSifCmdCSData;

typedef struct {
    sceSifCmdHdr chdr;
    int rno;
    unsigned int value;
} sceSifCmdSRData;

typedef struct {
    sceSifCmdHdr chdr;
    int size;
    int flag;
    char arg[80];
} sceSifCmdResetData;

typedef struct {
    unsigned int data;
    unsigned int addr;
    unsigned int size;
    unsigned int mode;
} sceSifDmaData;

typedef int sceVu0IVECTOR[4] __attribute__((aligned(16)));
typedef float sceVu0FVECTOR[4] __attribute__((aligned(16)));
typedef float sceVu0FMATRIX[4][4] __attribute__((aligned(16)));

/* The game's types.h puts the server pointer at 0x24 in the RPC client. */
struct _sif_rpc_data {
    void *paddr;
    u_int pid;
    int tid;
    u_int mode;
};
typedef struct _sif_rpc_data sceSifRpcData;
typedef void (*sceSifEndFunc)();

struct _sif_client_data {
    struct _sif_rpc_data rpcd;
    u_int command;
    void *buff;
    void *cbuff;
    sceSifEndFunc func;
    void *para;
    struct _sif_serve_data *serve;
};
typedef struct _sif_client_data sceSifClientData;

/* Our type name for the two partial cache lines returned by DMA reads. */
typedef struct {
    int firstSize, lastSize;
    u_char *firstDst, *lastDst;
    u_char first[64], last[64];
} SifReadEdges;

enum {
    SIF_RPC_NOWAIT = 1, WRITEBACK_DCACHE = 0, EE_DMA_LINE = 64,
    EE_QWORD_SHIFT = 4, EE_QWORD = 1 << EE_QWORD_SHIFT,
    SIF_BIND_DELAY = 0x100000
};
#define UNCACHED(p) ((void *)((u_int)(p) | 0x20000000))
#define DMA_ALIGN __attribute__((aligned(64)))

void sceSifInitRpc(u_int mode);
int sceSifBindRpc(sceSifClientData *client, u_int id, int mode);
int sceSifCallRpc(sceSifClientData *client, u_int func, int mode,
                  void *send, int ssize, void *recv, int rsize,
                  sceSifEndFunc end, void *param);
int sceSifCheckStatRpc(sceSifClientData *client);
void sceSifWriteBackDCache(const void *addr, int size);
u_int sceSifSetDma(sceSifDmaData *data, int count);
int sceSifDmaStat(u_int id);
void FlushCache(int operation);
int CreateSema(struct SemaParam *param);
int WaitSema(int id);
int SignalSema(int id);
int PollSema(int id);
int iSignalSema(int id);
int GetThreadId(void);
int ReferThreadStatus(int id, struct ThreadParam *param);
int CreateThread(struct ThreadParam *param);
int ChangeThreadPriority(int id, int priority);
int StartThread(int id, void *arg);
void ExitThread(void);
extern int _gp;

/* Our type name for the heap load request. */
enum { IOP_HEAP_PATH = 252 };
typedef struct {
    void *addr;
    char name[IOP_HEAP_PATH];
} IopHeapLoad;

int sceSifInitIopHeap(void);
void *sceSifAllocIopHeap(u_int size);
int sceSifFreeIopHeap(void *addr);
int sceSifLoadIopHeap(const char *name, void *addr);
int printf(const char *format, ...);
size_t strlen(const char *s);
char *strcpy(char *dst, const char *src);
char *strncpy(char *dst, const char *src, size_t n);
void *memcpy(void *dst, const void *src, size_t n);
void *memset(void *dst, int c, size_t n);

/* EE integer varargs occupy consecutive 64-bit slots. For these two
   interfaces __builtin_args_info(2) counts the fixed GPR arguments. */
typedef unsigned long *va_list;
#define EE_ARG_REGS 8
#define va_start(ap, last) \
    ((ap) = (va_list)__builtin_next_arg(last) - (EE_ARG_REGS - __builtin_args_info(2)))
#define va_arg(ap, type) ((ap)++, *(type *)((ap) - 1))
#define va_end(ap) ((void)0)

/* EE interrupt assembly. Retry DI until bit 16 (EIE) in COP0 Status clears.
   The mask load separates the COP0 read from its first use. */
static __inline__ void DI(void)
{
    u_int status, eie;

    do {
        __asm__("di");
        __asm__("sync.p");
        __asm__("mfc0 %0,$12" : "=r"(status) : : "memory");
        __asm__("lui %0,1" : "=r"(eie) : : "memory");
    } while (status & eie);
}

/* Enable EE interrupts. Assembly. */
#define EI() __asm__("ei" : : : "memory")

#endif
