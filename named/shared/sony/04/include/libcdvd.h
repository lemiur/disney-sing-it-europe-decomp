/* S-command RPC declarations. Only the client address crosses this code. */
#ifndef LIBCDVD_H
#define LIBCDVD_H
#include "libkernel.h"
/* Disc mode and SIF RPC types from the game's include/types.h. */
typedef struct {
    u_char trycount;
    u_char spindlctrl;
    u_char datapattern;
    u_char pad;
} sceCdRMode;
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
extern sceSifClientData _sceCd_cd_scmd;
extern int _sceCd_scmd_semid;
extern u_int _sceCd_scmdsdata[258], _sceCd_scmdrdata[264];
int _sceCd_scmd_prechk(int);
int sceSifCallRpc(sceSifClientData *, u_int, u_int, void *, int, void *, int,
                  sceSifEndFunc, void *);
void sceSifWriteBackDCache(void *, int);
#define CD_CHECK_DISK 1
#define CD_CHECK_TRAY 0x1a
#define CD_RPC_DISK 3
#define CD_RPC_TRAY 5
#define CD_RPC_MMODE 0x22
#define EE_UNCACHED 0x20000000
#define CD_REPLY(index) (*(u_int *)((u_int)&_sceCd_scmdrdata[index] | EE_UNCACHED))
#endif
