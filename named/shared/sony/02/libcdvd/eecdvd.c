/* ../eecdvd.c (.mdebug 118). Shared CD/DVD clients, callback state and semaphores.
 * The command buffers and binding flags are common to this whole group. */
#include "cdvd.h"

static char __ps2_libinfo__[16] = "PsIIlibcdvd 2800";

int SCE_CD_debug = 0;
static int cb_thid = 0;
static int scmd_sema_keep_cmd = 0, ncmd_sema_keep_cmd = 0;
static int cb_semid = -1;
static int Init_seq = 0;
int _sceCd_ncmd_semid = -1, _sceCd_scmd_semid = -1, _sceCd_rcmd_semid = -1;
int _sceCd_c_cb_sem = 0, _sceCd_ee_read_mode = 0;
static int _ncmd_bind = -1, _icmd_bind = -1, _sf_bind = -1;
static int _scmd_dr_bind = -1, _scmd_bind = -1, _it_bind = -1;

static CdlCB sceCdCbfunc;
static void *sceCdCb_Gp;
static CdlCB sceCdPoffCbfunc;
static void *sceCdCbPoff_Gp;
static void *sceCdPoffCbdata;
static int sceCdPoffCbfunc_num;
static int my_thid;
static struct ThreadParam my_th_info, cb_tp;
static CdSearchRequest _sf_data __attribute__((aligned(64)));
static int sfrdata[16] __attribute__((aligned(64)));
static sceSifClientData cdrdsf, cdit, cddr;
static int _i_mode __attribute__((aligned(16)));
static int _dr_mode __attribute__((aligned(16)));

int sceCdCbfunc_num = 0, sceCdCbfunc_number = 0;
u_int _sceCd_ncmdrdata[24] __attribute__((aligned(64))) = { 0 };
u_int _sceCd_ncmdsdata[1024] __attribute__((aligned(64))) = { 0 };
CdReadEdges _sceCd_rd_intr_data __attribute__((aligned(64))) = { 0 };
u_int _sceCd_Read_cur_pos[4] __attribute__((aligned(64))) = { 0 };
sceSifClientData _sceCd_cd_ncmd = { 0 };
u_int _sceCd_scmdrdata[264] __attribute__((aligned(64))) = { 0 };
u_int _sceCd_scmdsdata[258] __attribute__((aligned(64))) = { 0 };
u_int _sceCd_rcmdrdata[64] __attribute__((aligned(64))) = { 0 };
sceSifClientData _sceCd_cd_scmd = { 0 };

static int PowerOffCB(void);

/* The callback runs with its owner's global pointer. Both switches write GP. */
#define SAVE_GP(slot) __asm__("sw $28, %0" : "=m"(slot) : : "memory")
#define ENTER_GP(saved, slot) \
    __asm__("move %0, $28\n\tlw $28, %1" : "=&r"(saved) : "m"(slot) : "$28", "memory")
#define LEAVE_GP(saved) __asm__("move $28, %0" : : "r"(saved) : "$28", "memory")

/* Exchange the completion callback while idle. Assembly saves the caller GP. */
void *sceCdCallback(CdlCB function)
{
    int enabled;
    CdlCB previous;

    if (sceCdSync(CD_POLL)) {
        return NULL;
    }
    enabled = DIntr();
    previous = sceCdCbfunc;
    sceCdCbfunc = function;
    SAVE_GP(sceCdCb_Gp);
    if (enabled) {
        EIntr();
    }
    return previous;
}

/* Release the normal command and notify the callback worker if present. */
void _sceCd_cd_callback(int *command)
{
    sceCdCbfunc_num = *command;
    sceCdCbfunc_number = sceCdCbfunc_num;
    if (sceCdCbfunc_num == CD_CB_NO_SIGNAL) {
        sceCdCbfunc_num = 0;
        _sceCd_c_cb_sem = 0;
        return;
    }
    iSignalSema(_sceCd_ncmd_semid);
    if (cb_thid && sceCdCbfunc) {
        iSignalSema(cb_semid);
    } else {
        _sceCd_c_cb_sem = 0;
    }
    sceCdCbfunc_num = 0;
}

/* Dispatch completions on the EE thread, switching GP in assembly. */
void _Cdvd_cbLoop(void)
{
    void *saved;
    for (;;) {
        WaitSema(cb_semid);
        if (sceCdCbfunc_num == CD_CB_EXIT) {
            _sceCd_c_cb_sem = 0;
            sceCdCbfunc_num = 0;
            cb_thid = 0;
            sceCdPoffCbfunc_num = 0;
            ExitDeleteThread();
        }
        if (SCE_CD_debug > 0) {
            scePrintf("sceCdCbfunc= %d sceCdCbfunc_num= %d\n", sceCdCbfunc, sceCdCbfunc_number);
        }
        if (sceCdCbfunc && sceCdCbfunc_number) {
            CdlCB callback = sceCdCbfunc;
            ENTER_GP(saved, sceCdCb_Gp);
            callback(sceCdCbfunc_number);
            LEAVE_GP(saved);
        }
        _sceCd_c_cb_sem = 0;
    }
}

/* Start the callback thread or change the priority of the existing one. */
int sceCdInitEeCB(int priority, void *stack, int size)
{
    int created = 1;
    if (!cb_thid) {
        my_thid = GetThreadId();
        ReferThreadStatus(my_thid, &my_th_info);
        cb_tp.stackSize = size;
        cb_tp.entry = _Cdvd_cbLoop;
        cb_tp.stack = stack;
        cb_tp.initPriority = priority;
        cb_tp.gpReg = NULL;
        cb_thid = CreateThread(&cb_tp);
        StartThread(cb_thid, NULL);
    } else {
        ChangeThreadPriority(cb_thid, priority);
        created = 0;
    }
    return created;
}

/* Repair both aliases of the partial cache lines around a DMA read. */
void _sceCd_cd_read_intr(CdReadEdges *edges)
{
    CdReadEdges *data = UNCACHED(edges);
    u_char *dest, *uncached;
    int i;

    if (data->headSize > 0) {
        uncached = UNCACHED(data->headDest);
        dest = data->headDest;
        for (i = 0; i < data->headSize; i++) {
            dest[i] = uncached[i] = data->head[i];
        }
    }
    if (data->tailSize > 0) {
        uncached = UNCACHED(data->tailDest);
        dest = data->tailDest;
        for (i = 0; i < data->tailSize; i++) {
            dest[i] = uncached[i] = data->tail[i];
        }
    }
    _sceCd_cd_callback(&sceCdCbfunc_num);
}

/* Create the command locks and the initially empty callback semaphore. */
static void cmd_sem_init(void)
{
    struct SemaParam param;
    if (_sceCd_ncmd_semid == -1 || _sceCd_scmd_semid == -1 || _sceCd_rcmd_semid == -1) {
        param.option = 0;
        param.initCount = 1;
        param.maxCount = 1;
        _sceCd_ncmd_semid = CreateSema(&param);
        _sceCd_scmd_semid = CreateSema(&param);
        _sceCd_rcmd_semid = CreateSema(&param);
        param.initCount = 0;
        cb_semid = CreateSema(&param);
        _sceCd_c_cb_sem = 0;
    }
}

/* Stop the worker, release semaphores and remove the power-off handler. */
static void cdvd_exit(void)
{
    int enabled;
    if (cb_thid) {
        sceCdCbfunc_num = CD_CB_EXIT;
        SignalSema(cb_semid);
    }
    DeleteSema(_sceCd_ncmd_semid);
    DeleteSema(_sceCd_scmd_semid);
    DeleteSema(_sceCd_rcmd_semid);
    DeleteSema(cb_semid);
    enabled = DIntr();
    sceSifRemoveCmdHandler(CD_POWER_OFF);
    if (enabled) {
        EIntr();
    }
}

/* Install a power-off callback and argument, saving GP in assembly. */
void *sceCdPOffCallback(CdlCB function, void *arg)
{
    int enabled;
    CdlCB previous;

    if (_icmd_bind < 0) {
        PowerOffCB();
    }
    enabled = DIntr();
    previous = sceCdPoffCbfunc;
    sceCdPoffCbdata = arg;
    sceCdPoffCbfunc = function;
    SAVE_GP(sceCdCbPoff_Gp);
    if (enabled) {
        EIntr();
    }
    return previous;
}

/* Invoke the power-off callback outside initialization, switching GP in assembly. */
static void _sceCd_Poff_Intr(void)
{
    void *saved;
    if (sceCdPoffCbfunc && !Init_seq) {
        CdlCB callback = sceCdPoffCbfunc;
        ENTER_GP(saved, sceCdCbPoff_Gp);
        callback(sceCdPoffCbdata);
        LEAVE_GP(saved);
    }
}

/* Bind the SIF power notification handler (local callee between the targets). */
static int PowerOffCB(void)
{
    int enabled;
    Init_seq = 1;
    enabled = DIntr();
    sceSifAddCmdHandler(CD_POWER_OFF, _sceCd_Poff_Intr, NULL);
    if (enabled) {
        EIntr();
    }
    Init_seq = 0;
    _icmd_bind = 1;
    return 1;
}

/* Pause between bind attempts while the IOP starts its RPC servers.
 * Helper name ours. The EE compiler inlines the countdown. */
static __inline__ void bind_delay(void)
{
    int ticks = CD_BIND_WAIT;
    while (ticks--) {
    }
}

/* Locate a file on one layer and collect its metadata through the uncached alias. */
int sceCdLayerSearchFile(sceCdlFILE *file, const char *name, int layer)
{
    int i, result;

    cmd_sem_init();
    result = PollSema(_sceCd_ncmd_semid);
    if (_sceCd_ncmd_semid != result) {
        return 0;
    }
    ncmd_sema_keep_cmd = CD_SEARCH;
    ReferThreadStatus(my_thid, &my_th_info);
    if (sceCdSync(CD_POLL)) {
        SignalSema(_sceCd_ncmd_semid);
        return 0;
    }
    sceSifInitRpc(0);
    if (_sf_bind < 0) {
        for (;;) {
            if (sceSifBindRpc(&cdrdsf, CD_SERVER_SEARCH, 0) < 0) {
                if (SCE_CD_debug > 0) {
                    scePrintf("Libcdvd bind err CdSearchFile\n");
                }
                bind_delay();
                continue;
            }
            if (cdrdsf.serve) {
                break;
            }
            bind_delay();
        }
        _sf_bind = 0;
    }
    for (i = 0; i < CD_SEARCH_PATH_SIZE; i++) {
        if (!(_sf_data.path[i] = name[i])) {
            break;
        }
    }
    if (i == CD_SEARCH_PATH_SIZE) {
        _sf_data.path[i - 1] = 0;
    }
    if (SCE_CD_debug > 0) {
        scePrintf("ee call cmd search %s\n", _sf_data.path);
    }
    _sf_data.layer = layer;
    _sf_data.dest = &_sf_data.file;
    sceSifWriteBackDCache(&_sf_data, sizeof(_sf_data));
    if (sceSifCallRpc(&cdrdsf, 0, 0, &_sf_data, sizeof(_sf_data),
                      sfrdata, sizeof(int), NULL, NULL) < 0) {
        SignalSema(_sceCd_ncmd_semid);
        return 0;
    }
    memcpy(file, UNCACHED(&_sf_data.file), sizeof(*file));
    if (SCE_CD_debug > 0) {
        scePrintf("search name %s\n", file->name);
    }
    if (SCE_CD_debug > 0) {
        scePrintf("search size %d\n", file->size);
    }
    if (SCE_CD_debug > 0) {
        scePrintf("search loc lbn %d\n", file->lsn);
    }
    result = *(int *)UNCACHED(sfrdata);
    SignalSema(_sceCd_ncmd_semid);
    return result;
}

/* Search layer zero. */
int sceCdSearchFile(sceCdlFILE *file, const char *name)
{
    return sceCdLayerSearchFile(file, name, 0);
}

/* Take the N command semaphore and bind the client on first use. */
int _sceCd_ncmd_prechk(int command)
{
    int polled;

    cmd_sem_init();
    polled = PollSema(_sceCd_ncmd_semid);
    if (_sceCd_ncmd_semid != polled) {
        if (SCE_CD_debug > 0) {
            scePrintf("Ncmd fail sema cur_cmd:%d keep_cmd:%d\n", command, ncmd_sema_keep_cmd);
        }
        return 0;
    }
    ncmd_sema_keep_cmd = command;
    ReferThreadStatus(my_thid, &my_th_info);
    if (sceCdSync(CD_POLL)) {
        SignalSema(_sceCd_ncmd_semid);
        return 0;
    }
    sceSifInitRpc(0);
    if (_ncmd_bind < 0) {
        for (;;) {
            if (sceSifBindRpc(&_sceCd_cd_ncmd, CD_SERVER_N, 0) < 0) {
                if (SCE_CD_debug > 0) {
                    scePrintf("Libcdvd bind err N CMD\n");
                }
                bind_delay();
                continue;
            }
            if (_sceCd_cd_ncmd.serve) {
                break;
            }
            bind_delay();
        }
        _ncmd_bind = 0;
    }
    return 1;
}

/* Ask the normal command server whether a read can proceed. */
int sceCdNcmdDiskReady(void)
{
    int result;
    if (!_sceCd_ncmd_prechk(CD_READY)) {
        return 0;
    }
    if (sceSifCallRpc(&_sceCd_cd_ncmd, CD_READY_RPC, 0, NULL, 0,
                      _sceCd_ncmdrdata, sizeof(int), NULL, NULL) < 0) {
        SignalSema(_sceCd_ncmd_semid);
        return 0;
    }
    result = *(int *)UNCACHED(_sceCd_ncmdrdata);
    SignalSema(_sceCd_ncmd_semid);
    return result;
}

/* Poll or wait for both the normal RPC and its callback to finish. */
int sceCdSync(int mode)
{
    if (mode == 0) {
        if (SCE_CD_debug > 0) {
            scePrintf("N cmd wait\n");
        }
        while (_sceCd_c_cb_sem || sceSifCheckStatRpc(&_sceCd_cd_ncmd)) {
            DelayThread(CD_RETRY_US);
        }
        return 0;
    }
    if (_sceCd_c_cb_sem || sceSifCheckStatRpc(&_sceCd_cd_ncmd)) {
        return 1;
    }
    return 0;
}

/* Poll or wait for the S command client. */
int sceCdSyncS(int mode)
{
    if (mode == 0) {
        if (SCE_CD_debug > 0) {
            scePrintf("S cmd wait\n");
        }
        while (sceSifCheckStatRpc(&_sceCd_cd_scmd)) {
            DelayThread(CD_RETRY_US);
        }
        return 0;
    }
    return sceSifCheckStatRpc(&_sceCd_cd_scmd);
}

/* Take the S command semaphore and bind the client on first use. */
int _sceCd_scmd_prechk(int command)
{
    int polled;

    cmd_sem_init();
    polled = PollSema(_sceCd_scmd_semid);
    if (_sceCd_scmd_semid != polled) {
        if (SCE_CD_debug > 0) {
            scePrintf("Scmd fail sema cur_cmd:%d keep_cmd:%d\n", command, scmd_sema_keep_cmd);
        }
        return 0;
    }
    scmd_sema_keep_cmd = command;
    ReferThreadStatus(my_thid, &my_th_info);
    if (sceCdSyncS(CD_POLL)) {
        SignalSema(_sceCd_scmd_semid);
        return 0;
    }
    sceSifInitRpc(0);
    if (_scmd_bind < 0) {
        for (;;) {
            if (sceSifBindRpc(&_sceCd_cd_scmd, CD_SERVER_S, 0) < 0) {
                if (SCE_CD_debug > 0) {
                    scePrintf("Libcdvd bind err S cmd\n");
                }
                bind_delay();
                continue;
            }
            if (_sceCd_cd_scmd.serve) {
                break;
            }
            bind_delay();
        }
        _scmd_bind = 0;
    }
    return 1;
}

/* Export a semaphore ID, send/receive buffer or client by selector. */
int _sceCdSC(int selector, u_int *value)
{
    *value = selector == CD_N_SEMA ? _sceCd_ncmd_semid :
             selector == CD_N_RECV ? (u_int)_sceCd_ncmdrdata :
             selector == CD_N_SEND ? (u_int)_sceCd_ncmdsdata :
             selector == CD_N_CLIENT ? (u_int)&_sceCd_cd_ncmd :
             selector == CD_S_SEMA ? _sceCd_scmd_semid :
             selector == CD_S_RECV ? (u_int)_sceCd_scmdrdata :
             selector == CD_S_SEND ? (u_int)_sceCd_scmdsdata :
             selector == CD_S_CLIENT ? (u_int)&_sceCd_cd_scmd : 0;
    return 1;
}

/* Bind the initialization server, check its reply and start or stop EE services. */
int sceCdInit(int mode)
{
    static int c_cnt = 0;
    int result, version1, version2, status;
    CdInitReply *reply;

    if (sceCdSyncS(CD_POLL)) {
        return 0;
    }
    sceSifInitRpc(0);
    my_thid = GetThreadId();
    Init_seq = 1;
    _icmd_bind = -1;
    _sf_bind = -1;
    _ncmd_bind = -1;
    _scmd_bind = -1;
    _scmd_dr_bind = -1;
    _sceCd_ee_read_mode = 0;
    c_cnt++;
    _it_bind = -1;
    for (;;) {
        result = sceSifBindRpc(&cdit, CD_SERVER_INIT, 0);
        if (result < 0) {
            if (SCE_CD_debug > 0) {
                scePrintf("Libcdvd bind err %d CD_Init %d\n", result, c_cnt);
            }
            bind_delay();
            continue;
        }
        if (cdit.serve) {
            _i_mode = mode;
            _it_bind = 0;
            sceSifWriteBackDCache(&_i_mode, sizeof(_i_mode));
            if (sceSifCallRpc(&cdit, 0, 0, &_i_mode, sizeof(_i_mode),
                              _sceCd_scmdrdata, sizeof(CdInitReply), NULL, NULL) < 0) {
                Init_seq = 0;
                return 0;
            }
            break;
        }
        bind_delay();
    }

    /* guess - the two middle words are fixed-point version numbers. */
    reply = (CdInitReply *)_sceCd_scmdrdata;
    status = *(int *)UNCACHED(&reply->status);
    version1 = *(int *)UNCACHED(&reply->version1);
    version2 = *(int *)UNCACHED(&reply->version2);
    result = 1;
    if (status != CD_INIT_OK) {
        if (status == CD_INIT_DEBUG) {
            SCE_CD_debug = 1;
        } else if (version1 / CD_VERSION_UNIT < CD_MIN_VERSION ||
                   version2 / CD_VERSION_UNIT < CD_MIN_VERSION) {
            result = CD_INIT_OLD_VERSION;
        }
    }
    Init_seq = 0;
    switch (mode) {
    case CD_EXIT:
        if (SCE_CD_debug > 0) {
            scePrintf("Libcdvd Exit\n");
        }
        cdvd_exit();
        _sceCd_ncmd_semid = -1;
        _sceCd_scmd_semid = -1;
        cb_semid = -1;
        break;
    case CD_INIT_NORMAL:
    case CD_INIT_NO_DISC:
    default:
        cmd_sem_init();
        PowerOffCB();
        break;
    }
    return result;
}

/* Query the older disk-ready service under the S command lock. */
int sceCdDiskReady_old(int mode)
{
    int polled, result;

    if (SCE_CD_debug > 0) {
        scePrintf("OLD DiskReady Call\n");
    }
    cmd_sem_init();
    polled = PollSema(_sceCd_scmd_semid);
    if (_sceCd_scmd_semid != polled) {
        return CD_NOT_READY;
    }
    if (sceCdSyncS(CD_POLL)) {
        SignalSema(_sceCd_scmd_semid);
        return mode == CD_READY_QUERY ? -1 : CD_NOT_READY;
    }
    sceSifInitRpc(0);
    if (_scmd_dr_bind < 0) {
        for (;;) {
            if (sceSifBindRpc(&cddr, CD_SERVER_READY_OLD, 0) < 0) {
                if (SCE_CD_debug > 0) {
                    scePrintf("Libcdvd bind err CdDiskReady\n");
                }
                bind_delay();
                continue;
            }
            if (cddr.serve) {
                break;
            }
            bind_delay();
        }
        _scmd_dr_bind = 0;
    }
    _dr_mode = mode;
    sceSifWriteBackDCache(&_dr_mode, sizeof(_dr_mode));
    if (sceSifCallRpc(&cddr, 0, 0, &_dr_mode, sizeof(_dr_mode),
                      _sceCd_scmdrdata, sizeof(int), NULL, NULL) < 0) {
        SignalSema(_sceCd_scmd_semid);
        return mode == CD_READY_QUERY ? -1 : CD_NOT_READY;
    }
    if (SCE_CD_debug > 0) {
        scePrintf("DiskReady ended\n");
    }
    result = *(int *)UNCACHED(_sceCd_scmdrdata);
    SignalSema(_sceCd_scmd_semid);
    return result;
}

/* Try the dedicated ready service, falling back if no server appears. */
int sceCdDiskReady(int mode)
{
    int polled, result;
    int retries;

    if (SCE_CD_debug > 0) {
        scePrintf("NEW DiskReady Call\n");
    }
    cmd_sem_init();
    polled = PollSema(_sceCd_rcmd_semid);
    if (_sceCd_rcmd_semid != polled) {
        return mode == CD_READY_QUERY ? -1 : CD_NOT_READY;
    }
    sceSifInitRpc(0);
    retries = 0;
    if (_scmd_dr_bind < 0) {
        for (;;) {
            if (sceSifBindRpc(&cddr, CD_SERVER_READY, 0) < 0) {
                if (SCE_CD_debug > 0) {
                    scePrintf("Libcdvd bind err CdDiskReady\n");
                }
                bind_delay();
                continue;
            }
            if (cddr.serve) {
                break;
            }
            /* Only a successful bind with no server counts toward fallback. */
            if (retries > CD_READY_RETRIES) {
                SignalSema(_sceCd_rcmd_semid);
                return sceCdDiskReady_old(mode);
            }
            bind_delay();
            retries++;
        }
        _scmd_dr_bind = 0;
    }
    _dr_mode = mode;
    sceSifWriteBackDCache(&_dr_mode, sizeof(_dr_mode));
    if (sceSifCallRpc(&cddr, 0, 0, &_dr_mode, sizeof(_dr_mode),
                      _sceCd_rcmdrdata, sizeof(int), NULL, NULL) < 0) {
        SignalSema(_sceCd_rcmd_semid);
        return mode == CD_READY_QUERY ? -1 : CD_NOT_READY;
    }
    if (SCE_CD_debug > 0) {
        scePrintf("DiskReady ended\n");
    }
    result = *(int *)UNCACHED(_sceCd_rcmdrdata);
    SignalSema(_sceCd_rcmd_semid);
    return result;
}
