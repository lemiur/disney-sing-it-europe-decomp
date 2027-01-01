/* Header name ours. Public layouts from the game's types.h. */
#ifndef SIF_H
#define SIF_H
#include "ee.h"
struct _sif_rpc_data {
    void *paddr;
    unsigned int pid;
    int tid;
    unsigned int mode;
};
typedef struct _sif_rpc_data sceSifRpcData;
typedef void (*sceSifEndFunc)();
struct _sif_client_data {
    struct _sif_rpc_data rpcd;
    unsigned int command;
    void *buff;
    void *gp;
    sceSifEndFunc func;
    void *para;
    struct _sif_serve_data *serve;
};
typedef struct _sif_client_data sceSifClientData;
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
    void *gp;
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
enum { SIF_RESET_ARG_SIZE = 80 };
typedef struct {
    sceSifCmdHdr chdr;
    int size;
    int flag;
    char arg[SIF_RESET_ARG_SIZE];
} sceSifCmdResetData;
typedef struct {
    unsigned int data;
    unsigned int addr;
    unsigned int size;
    unsigned int mode;
} sceSifDmaData;

/* Recovered from the sifcmd.c type records. */
typedef struct {
    void *cpbuffer, *sbuffer, *obuffer;
    sceSifCmdData *sysdata;
    int ssize;
    sceSifCmdData *userdata;
    int usize;
    u_int *sreg;
    int evflag;
} sceSifCmdDataTable;

enum { SIF0 = 5, SIF_DMA_CMD = 0x44, SIF_SUBADDR = 2, SIF_SMFLAG = 4,
       SIF_ALIVE = 0x10000, SIF_READY = 0x20000, SIF_REBOOT = 0x40000,
       SIF_SYS_CMD = 0x80000000, SIF_CMD_ADDR = 0x80000000,
       SIF_CMD_TABLE = 0x80000001, SIF_RPC_ADDR = 0x80000002,
       SIF_CHANGE_ADDR = 0x80000000, SIF_INIT = 0x80000002, SIF_RESET = 0x80000003 };

u_int sceSifGetSreg(int);
u_int sceSifSetSreg(int, u_int);
void *sceSifGetDataTable(void);
u_int sceSifGetReg(u_int);
int sceSifSetReg(u_int, u_int);
u_int sceSifSetDma(sceSifDmaData *, int);
u_int isceSifSetDma(sceSifDmaData *, int);
void sceSifSetDChain(void);
void isceSifSetDChain(void);
void sceSifWriteBackDCache(void *, int);
u_int sceSifSendCmd(u_int, void *, int, void *, void *, int);
int sceSifBindRpc(sceSifClientData *, u_int, u_int);
int sceSifCallRpc(sceSifClientData *, u_int, u_int, void *, int, void *, int, sceSifEndFunc, void *);
void sceSifInitRpc(u_int);
void sceSifExitRpc(void);
void sceSifExecNotifyHandler(int, int);
void sceSifStopDma(void);
void sceResetttyinit(void);
int sceSifResetIop(const char *, int);
/* Names and layouts from iopheap.c. */
enum { BIND_DELAY = 0x100000, HEAP_PATH = 252, HEAP_WORDS = 16 };
typedef struct { void *load_addr; char name[HEAP_PATH]; } _sceLoadIHData;
typedef struct { u_int heap_size; } _sceAllocIHData;
typedef struct { void *heap_addr; } _sceFreeIHData;
typedef struct { u_int heap_size; int alloc_type; void *addr; } _sceAllocSMData;
#endif
