#ifndef SIF_H
#define SIF_H
#include "kernel.h"

/* Public layouts from the game's types.h. */
typedef struct {
    u_int psize : 8, dsize : 24;
    u_int daddr, fcode, opt;
} sceSifCmdHdr;
typedef struct {
    sceSifCmdHdr chdr;
    int rno;
    u_int value;
} sceSifCmdSRData;
typedef void (*sceSifCmdHandler)(void *, void *);
typedef struct {
    u_int data, addr, size, mode;
} sceSifDmaData;
typedef struct _sif_rpc_data {
    void *paddr;
    u_int pid;
    int tid;
    u_int mode;
} sceSifRpcData;

typedef void (*sceSifEndFunc)();
typedef void *(*sceSifRpcFunc)();
typedef struct _sif_client_data {
    sceSifRpcData rpcd;
    u_int command;
    void *buff, *gp;
    sceSifEndFunc func;
    void *para;
    struct _sif_serve_data *serve;
} sceSifClientData;
typedef struct _sif_receive_data {
    sceSifRpcData rpcd;
    void *src, *dest;
    int size;
} sceSifReceiveData;
typedef struct _sif_serve_data {
    u_int command;
    sceSifRpcFunc func;
    void *buff;
    int size;
    sceSifRpcFunc cfunc;
    void *cbuff;
    int csize;
    sceSifClientData *client;
    void *paddr;
    u_int fno;
    void *receive;
    int rsize, rmode;
    u_int rid;
    struct _sif_serve_data *link, *next;
    struct _sif_queue_data *base;
} sceSifServeData;
typedef struct _sif_queue_data {
    int key, active;
    struct _sif_serve_data *link, *start, *end;
    struct _sif_queue_data *next;
} sceSifQueueData;

#define SIF_RPC_M_NOWAIT 1
#define SIF_RPC_M_NOWBDC 2
void sceSifInitCmd(void);
void sceSifExitCmd(void);
void sceSifAddCmdHandler(u_int, sceSifCmdHandler, void *);
u_int sceSifGetReg(u_int);
void sceSifSetReg(u_int, u_int);
int sceSifGetSreg(int);
u_int sceSifSendCmd(u_int, void *, int, void *, void *, int);
u_int isceSifSendCmd(u_int, void *, int, void *, void *, int);
u_int sceSifSetDma(sceSifDmaData *, int);
int sceSifDmaStat(u_int);
void sceSifWriteBackDCache(void *, int);
void sceSifInitRpc(u_int);
void sceSifExitRpc(void);
int sceSifBindRpc(sceSifClientData *, u_int, u_int);
int sceSifCallRpc(sceSifClientData *, u_int, u_int, void *, int, void *, int, sceSifEndFunc, void *);
int sceSifCheckStatRpc(sceSifRpcData *);
int sceSifGetOtherData(sceSifReceiveData *, void *, void *, int, u_int);
void sceSifSetRpcQueue(sceSifQueueData *, int);
void sceSifRegisterRpc(sceSifServeData *, u_int, sceSifRpcFunc, void *, sceSifRpcFunc, void *, sceSifQueueData *);
sceSifServeData *sceSifRemoveRpc(sceSifServeData *, sceSifQueueData *);
sceSifQueueData *sceSifRemoveRpcQueue(sceSifQueueData *);
sceSifServeData *sceSifGetNextRequest(sceSifQueueData *);
void sceSifExecRequest(sceSifServeData *);
void sceSifRpcLoop(sceSifQueueData *);
#endif
