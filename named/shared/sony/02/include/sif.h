#ifndef SIF_H
#define SIF_H
#include "ee.h"

/* Packet layouts from types.h. */
typedef struct {
    u_int psize : 8;
    u_int dsize : 24;
    u_int daddr, fcode, opt;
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
    u_int value;
} sceSifCmdSRData;

/* Command table layout and register count recorded in sifcmd.c. */
#define SIF_SREG_COUNT 32
typedef struct {
    void *cpbuffer, *sbuffer, *obuffer;
    sceSifCmdData *sysdata;
    int ssize;
    sceSifCmdData *userdata;
    int usize;
    u_int *sreg;
    int evflag;
} sceSifCmdDataTable;

/* RPC declarations and field order from types.h and library.h. */
struct _sif_rpc_data {
    void *paddr;
    u_int pid;
    int tid;
    u_int mode;
};
typedef struct _sif_rpc_data sceSifRpcData;
typedef void (*sceSifEndFunc)();

struct _sif_client_data {
    sceSifRpcData rpcd;
    u_int command;
    void *buff;
    void *gp;
    sceSifEndFunc func;
    void *para;
    struct _sif_serve_data *serve;
};
typedef struct _sif_client_data sceSifClientData;

#define SIF_RPC_M_NOWAIT 1
int sceSifCallRpc(sceSifClientData *client, u_int function, u_int mode,
                  void *send, int ssize, void *receive, int rsize,
                  sceSifEndFunc end, void *end_param);
int sceSifBindRpc(sceSifClientData *client, u_int id, u_int mode);
int sceSifCheckStatRpc(sceSifClientData *client);
void sceSifWriteBackDCache(void *data, int size);
void sceSifInitRpc(u_int mode);
void sceSifAddCmdHandler(u_int command, sceSifCmdHandler handler, void *data);

void sceSifRemoveCmdHandler(u_int command);
u_int sceSifGetSreg(int rno);
u_int sceSifSetSreg(int rno, u_int value);
void *sceSifGetDataTable(void);

#endif
