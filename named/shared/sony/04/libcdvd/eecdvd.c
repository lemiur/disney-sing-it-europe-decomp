/* eecdvd.c. Synchronous drive requests on the shared SCMD client. */
#include "libcdvd.h"

/* Query the inserted disc type, returning zero on RPC failure. */
int sceCdGetDiskType(void)
{
    int type;
    if (!_sceCd_scmd_prechk(CD_CHECK_DISK)) return 0;
    if (sceSifCallRpc(&_sceCd_cd_scmd, CD_RPC_DISK, 0, 0, 0,
                      _sceCd_scmdrdata, sizeof(u_int), 0, 0) < 0) {
        SignalSema(_sceCd_scmd_semid);
        return 0;
    }
    type = CD_REPLY(0);
    SignalSema(_sceCd_scmd_semid);
    return type;
}

static int rpc_mmode = CD_RPC_MMODE;
static int outcnt_mmode = sizeof(int);
static int incnt_mmode = sizeof(int);

/* Send the selected media mode and read the uncached response. */
int sceCdMmode(int media)
{
    u_int *send = _sceCd_scmdsdata;
    int result;
    if (!_sceCd_scmd_prechk(CD_RPC_MMODE)) return 0;
    send[0] = media;
    sceSifWriteBackDCache(send, sizeof(int));
    if (sceSifCallRpc(&_sceCd_cd_scmd, rpc_mmode, 0, send, outcnt_mmode,
                      _sceCd_scmdrdata, incnt_mmode, 0, 0) < 0) {
        SignalSema(_sceCd_scmd_semid);
        return 0;
    }
    result = CD_REPLY(0);
    SignalSema(_sceCd_scmd_semid);
    return result;
}

/* Operate or query the tray and optionally return its change count. */
int sceCdTrayReq(int param, u_int *changed)
{
    u_int *send = _sceCd_scmdsdata;
    int result;
    if (!_sceCd_scmd_prechk(CD_CHECK_TRAY)) return -1;
    send[0] = param;
    sceSifWriteBackDCache(send, sizeof(int));
    if (sceSifCallRpc(&_sceCd_cd_scmd, CD_RPC_TRAY, 0, send,
                      sizeof(int), _sceCd_scmdrdata, 2 * sizeof(int), 0, 0) < 0) {
        SignalSema(_sceCd_scmd_semid);
        return -1;
    }
    if (changed) {
        *changed = CD_REPLY(1);
    }
    result = CD_REPLY(0);
    SignalSema(_sceCd_scmd_semid);
    return result;
}
