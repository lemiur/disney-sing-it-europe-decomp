#include "libmc.h"

static char __ps2_libinfo__[LIB_INFO_SIZE] = "PsIIlibmc   2810";
static int mcRunCmdNo = 0;
static int semaidRegFunc = -1;
static int semaid_timerfunc = -1;
static sceSifClientData mcClientID ALIGNED;
static int *typeAddr, *freeAddr, *formAddr;
static sceMcTblGetDir buffFileInfo ALIGNED;
static McRequest sifParamOrd ALIGNED;
static McPathRequest sifParamFname;
static McExtra sifParamNext ALIGNED;
/* The next symbol is 4 KiB later. Only the first path is transferred. */
static char currentDir[4 * MC_PATH] ALIGNED;
static int retval[MC_RESULT_WORDS] ALIGNED;

/* Bind the card server, then check both IOP module versions. */
int sceMcInit(void)
{
    int delay, result;
    sceSemaParam sema;
    if (semaidRegFunc < 0) {
        sema.option = 0;
        sema.initCount = 1;
        sema.maxCount = 1;
        semaidRegFunc = CreateSema(&sema);
        sema.initCount = 0;
        sema.maxCount = 1;
        sema.option = 0;
        semaid_timerfunc = CreateSema(&sema);
    }
    sceMcSync(0, 0, 0);
    WaitSema(semaidRegFunc);
    sceSifInitRpc(0);
    for (;;) {
        if (sceSifBindRpc(&mcClientID, MC_SERVICE, 0) < 0) {
            scePrintf("bind error libmc \n");
            for (;;)
                ;
        }
        if (mcClientID.serve)
            break;
        for (delay = SIF_RETRY_DELAY; delay; delay--)
            ;
    }
    result = sceSifCallRpc(&mcClientID, MC_INIT, 0, &sifParamOrd,
                           sizeof(sifParamOrd), retval, 3 * sizeof(int), 0, 0);
    SignalSema(semaidRegFunc);
    if (result < 0) {
        mcClientID.serve = 0;
        return result + MC_UNBOUND;
    }
    if (retval[1] < MC_MIN_MCSERV) {
        scePrintf("libmc: too old release of mcserv.irx\n");
        mcClientID.serve = 0;
        return MC_OLD_SERVER;
    }
    if (retval[2] < MC_MIN_MCMAN) {
        scePrintf("libmc: too old release of mcman.irx\n");
        mcClientID.serve = 0;
        return MC_OLD_MANAGER;
    }
    return retval[0];
}

/* Release both card semaphores. */
int sceMcEnd(void)
{
    if (semaidRegFunc >= 0) {
        DeleteSema(semaidRegFunc);
        semaidRegFunc = -1;
        DeleteSema(semaid_timerfunc);
    }
    return 1;
}

/* Expose the shared result, running command, and client to other card routines. */
sceSifClientData *_lmcGetClientPtr(int **result, int **command)
{
    *result = retval;
    *command = &mcRunCmdNo;
    retval[MC_SEMA_WORD] = semaidRegFunc;
    return &mcClientID;
}

/* Signal the completion of an ordinary asynchronous call. */
static void mceSifRpcEndFunc(void *arg)
{
    iSignalSema(semaid_timerfunc);
}

/* Change the card server thread priority. */
int sceMcChangeThreadPriority(int priority)
{
    int result;
    if (!mcClientID.serve)
        return MC_UNBOUND;
    if (PollSema(semaidRegFunc) < 0)
        return MC_BUSY;
    sifParamOrd.mode = priority;
    result = sceSifCallRpc(&mcClientID, MC_PRIORITY, SIF_RPC_M_NOWAIT, &sifParamOrd,
                           sizeof(sifParamOrd), retval, sizeof(int), mceSifRpcEndFunc, 0);
    if (!result)
        mcRunCmdNo = MC_PRIORITY;
    else
        SignalSema(semaidRegFunc);
    return result;
}

/* Query the maximum slot count synchronously. */
int sceMcGetSlotMax(int port)
{
    int result;
    if (!mcClientID.serve)
        return MC_UNBOUND;
    if (PollSema(semaidRegFunc) < 0)
        return MC_BUSY;
    sifParamOrd.port = port;
    result = sceSifCallRpc(&mcClientID, MC_SLOTS, 0, &sifParamOrd,
                           sizeof(sifParamOrd), retval, sizeof(int), 0, 0);
    if (result) {
        SignalSema(semaidRegFunc);
        return result;
    }
    SignalSema(semaidRegFunc);
    return retval[0];
}

/* Open a file by path. */
int sceMcOpen(int port, int slot, const char *name, int mode)
{
    int result;
    if (!mcClientID.serve)
        return MC_UNBOUND;
    if (PollSema(semaidRegFunc) < 0)
        return MC_BUSY;
    if (!name || !*name) {
        SignalSema(semaidRegFunc);
        return MC_BAD_NAME;
    }
    strncpy(sifParamFname.name, name, MC_PATH - 1);
    sifParamFname.name[MC_PATH - 1] = 0;
    sifParamFname.port = port;
    sifParamFname.mode = mode;
    sifParamFname.slot = slot;
    result = sceSifCallRpc(&mcClientID, MC_OPEN, SIF_RPC_M_NOWAIT, &sifParamFname,
                           sizeof(sifParamFname), retval, sizeof(int), mceSifRpcEndFunc, 0);
    if (!result)
        mcRunCmdNo = MC_OPEN;
    else
        SignalSema(semaidRegFunc);
    return result;
}

/* Request directory creation through open and report it as mkdir. */
int sceMcMkdir(int port, int slot, const char *name)
{
    int result = sceMcOpen(port, slot, name, MC_CREATE_DIR);
    if (!result)
        mcRunCmdNo = MC_MKDIR;
    return result;
}

/* Close a file descriptor. */
int sceMcClose(int fd)
{
    int result;
    if (!mcClientID.serve)
        return MC_UNBOUND;
    if (PollSema(semaidRegFunc) < 0)
        return MC_BUSY;
    sifParamOrd.fd = fd;
    result = sceSifCallRpc(&mcClientID, MC_CLOSE, SIF_RPC_M_NOWAIT, &sifParamOrd,
                           sizeof(sifParamOrd), retval, sizeof(int), mceSifRpcEndFunc, 0);
    if (!result)
        mcRunCmdNo = MC_CLOSE;
    else
        SignalSema(semaidRegFunc);
    return result;
}

/* Reposition the file cursor. */
int sceMcSeek(int fd, int offset, int origin)
{
    int result;
    if (!mcClientID.serve)
        return MC_UNBOUND;
    if (PollSema(semaidRegFunc) < 0)
        return MC_BUSY;
    sifParamOrd.fd = fd;
    sifParamOrd.offset = offset;
    sifParamOrd.mode = origin;
    result = sceSifCallRpc(&mcClientID, MC_SEEK, SIF_RPC_M_NOWAIT, &sifParamOrd,
                           sizeof(sifParamOrd), retval, sizeof(int), mceSifRpcEndFunc, 0);
    if (!result)
        mcRunCmdNo = MC_SEEK;
    else
        SignalSema(semaidRegFunc);
    return result;
}

/* Copy the two partial cache lines left out of the read DMA. */
static void mceIntrReadFixAlign(McExtra *extra)
{
    McExtra *p = UNCACHED(extra);
    u_char *dest;
    int i;
    if (p->read.headSize) {
        dest = p->read.headAddr;
        for (i = 0; i < p->read.headSize; i++)
            *dest++ = p->read.head[i];
    }
    if (p->read.tailSize) {
        dest = p->read.tailAddr;
        for (i = 0; i < p->read.tailSize; i++)
            *dest++ = p->read.tail[i];
    }
    iSignalSema(semaid_timerfunc);
}

/* Set up a read and the unaligned data callback. */
int sceMcRead(int fd, void *buf, int size)
{
    int result;
    if (!mcClientID.serve)
        return MC_UNBOUND;
    if (PollSema(semaidRegFunc) < 0)
        return MC_BUSY;
    sifParamOrd.fd = fd;
    sifParamOrd.extra = &sifParamNext;
    sifParamOrd.buffer = buf;
    sifParamOrd.size = size;
    sceSifWriteBackDCache(buf, size);
    sceSifWriteBackDCache(&sifParamNext, sizeof(sifParamNext));
    result = sceSifCallRpc(&mcClientID, MC_READ, SIF_RPC_M_NOWAIT, &sifParamOrd,
                           sizeof(sifParamOrd), retval, sizeof(int), mceIntrReadFixAlign, &sifParamNext);
    if (!result)
        mcRunCmdNo = MC_READ;
    else
        SignalSema(semaidRegFunc);
    return result;
}

/* Send the leading bytes inline and the aligned remainder by DMA. */
int sceMcWrite(int fd, const void *buf, int size)
{
    int result;
    u_int i;
    if (!mcClientID.serve)
        return MC_UNBOUND;
    if (PollSema(semaidRegFunc) < 0)
        return MC_BUSY;
    sifParamOrd.fd = fd;
    if (size <= MC_INLINE) {
        sifParamOrd.mode = size;
        sifParamOrd.size = 0;
        sifParamOrd.buffer = 0;
    } else {
        sifParamOrd.mode = (((u_int)buf - 1) & ~(MC_INLINE - 1)) + MC_INLINE - (u_int)buf;
        sifParamOrd.size = size - sifParamOrd.mode;
        sifParamOrd.buffer = (const u_char *)buf + sifParamOrd.mode;
    }
    for (i = 0; i < sifParamOrd.mode; i++)
        sifParamOrd.data[i] = ((const u_char *)buf)[i];
    FlushCache(WRITEBACK_DCACHE);
    result = sceSifCallRpc(&mcClientID, MC_WRITE, SIF_RPC_M_NOWAIT, &sifParamOrd,
                           sizeof(sifParamOrd), retval, sizeof(int), mceSifRpcEndFunc, 0);
    if (!result)
        mcRunCmdNo = MC_WRITE;
    else
        SignalSema(semaidRegFunc);
    return result;
}

/* Poll or wait for completion and release command ownership once finished. */
int sceMcSync(int mode, int *cmd, int *result)
{
    int status;
    if (!mcRunCmdNo)
        return -1;
    if (PollSema(semaid_timerfunc) >= 0)
        status = 0;
    else
        status = 1;
    if (!mode && status) {
        WaitSema(semaid_timerfunc);
        status = 0;
    }
    /* Change the busy indication into the completion result. */
    status = !status;
    if (cmd)
        *cmd = mcRunCmdNo;
    if (status) {
        mcRunCmdNo = 0;
        if (result)
            *result = retval[0];
        SignalSema(semaidRegFunc);
    }
    return status;
}

/* Deliver requested card properties from the uncached reply. */
static void mceGetInfoApdx(McExtra *extra)
{
    McExtra *p = UNCACHED(extra);
    if (typeAddr)
        *typeAddr = p->info.type;
    if (freeAddr)
        *freeAddr = p->info.free;
    if (formAddr)
        *formAddr = p->info.format;
    iSignalSema(semaid_timerfunc);
}

/* Select the card properties to query and save their destinations. */
int sceMcGetInfo(int port, int slot, int *type, int *free, int *format)
{
    int result;
    if (!mcClientID.serve)
        return MC_UNBOUND;
    if (PollSema(semaidRegFunc) < 0)
        return MC_BUSY;
    sifParamOrd.port = port;
    sifParamOrd.slot = slot;
    sifParamOrd.extra = &sifParamNext;
    if (type)
        sifParamOrd.mode = 1;
    else
        sifParamOrd.mode = 0;
    if (free)
        sifParamOrd.offset = 1;
    else
        sifParamOrd.offset = 0;
    if (format)
        sifParamOrd.size = 1;
    else
        sifParamOrd.size = 0;
    typeAddr = type;
    freeAddr = free;
    formAddr = format;
    sceSifWriteBackDCache(&sifParamNext, sizeof(sifParamNext));
    result = sceSifCallRpc(&mcClientID, MC_INFO, SIF_RPC_M_NOWAIT, &sifParamOrd,
                           sizeof(sifParamOrd), retval, sizeof(int), mceGetInfoApdx, &sifParamNext);
    if (!result)
        mcRunCmdNo = MC_INFO;
    else
        SignalSema(semaidRegFunc);
    return result;
}

/* Check for a new card using the synchronous server command. */
int sceMcUdCheckNewCard(void)
{
    if (sceSifCallRpc(&mcClientID, MC_NEW_CARD, 0, &sifParamOrd,
                      sizeof(sifParamOrd), retval, sizeof(int), mceSifRpcEndFunc, 0)) {
        scePrintf("sceMcUdCheckNewCard RPC faild\n");
        return -1;
    }
    return retval[0];
}

/* Fetch matching directory entries. */
int sceMcGetDir(int port, int slot, const char *name, u_int mode, int maxent,
                sceMcTblGetDir *table)
{
    int result;
    if (!mcClientID.serve)
        return MC_UNBOUND;
    if (PollSema(semaidRegFunc) < 0)
        return MC_BUSY;
    if (!name || !*name) {
        SignalSema(semaidRegFunc);
        return MC_BAD_NAME;
    }
    sifParamFname.port = port;
    sifParamFname.slot = slot;
    sifParamFname.mode = mode;
    sifParamFname.maxent = maxent;
    sifParamFname.table = table;
    strncpy(sifParamFname.name, name, MC_PATH - 1);
    sifParamFname.name[MC_PATH - 1] = 0;
    if (maxent >= 0)
        sceSifWriteBackDCache(table, maxent * sizeof(*table));
    result = sceSifCallRpc(&mcClientID, MC_GETDIR, SIF_RPC_M_NOWAIT, &sifParamFname,
                           sizeof(sifParamFname), retval, sizeof(int), mceSifRpcEndFunc, 0);
    if (!result)
        mcRunCmdNo = MC_GETDIR;
    else
        SignalSema(semaidRegFunc);
    return result;
}

/* Copy out a bounded, terminated working directory after DMA. */
static void mceStorePwd(char *pwd)
{
    int len;
    if (pwd) {
        len = strlen(UNCACHED(currentDir)) < MC_PATH
            ? strlen(UNCACHED(currentDir)) : MC_PATH - 1;
        memcpy(pwd, UNCACHED(currentDir), len);
        pwd[len] = 0;
    }
    iSignalSema(semaid_timerfunc);
}

/* Change directory and request the current path. */
int sceMcChdir(int port, int slot, const char *name, char *pwd)
{
    int result;
    if (!mcClientID.serve)
        return MC_UNBOUND;
    if (PollSema(semaidRegFunc) < 0)
        return MC_BUSY;
    if (!name || !*name) {
        SignalSema(semaidRegFunc);
        return MC_BAD_NAME;
    }
    sifParamFname.port = port;
    sifParamFname.slot = slot;
    sifParamFname.table = currentDir;
    strncpy(sifParamFname.name, name, MC_PATH - 1);
    sifParamFname.name[MC_PATH - 1] = 0;
    sceSifWriteBackDCache(currentDir, MC_PATH);
    result = sceSifCallRpc(&mcClientID, MC_CHDIR, SIF_RPC_M_NOWAIT, &sifParamFname,
                           sizeof(sifParamFname), retval, sizeof(int), mceStorePwd, pwd);
    if (!result)
        mcRunCmdNo = MC_CHDIR;
    else
        SignalSema(semaidRegFunc);
    return result;
}

/* Request card formatting. */
int sceMcFormat(int port, int slot)
{
    int result;
    if (!mcClientID.serve)
        return MC_UNBOUND;
    if (PollSema(semaidRegFunc) < 0)
        return MC_BUSY;
    sifParamOrd.port = port;
    sifParamOrd.slot = slot;
    result = sceSifCallRpc(&mcClientID, MC_FORMAT, SIF_RPC_M_NOWAIT, &sifParamOrd,
                           sizeof(sifParamOrd), retval, sizeof(int), mceSifRpcEndFunc, 0);
    if (!result)
        mcRunCmdNo = MC_FORMAT;
    else
        SignalSema(semaidRegFunc);
    return result;
}

/* Remove a file or directory. */
int sceMcDelete(int port, int slot, const char *name)
{
    int result;
    if (!mcClientID.serve)
        return MC_UNBOUND;
    if (PollSema(semaidRegFunc) < 0)
        return MC_BUSY;
    if (!name || !*name) {
        SignalSema(semaidRegFunc);
        return MC_BAD_NAME;
    }
    strncpy(sifParamFname.name, name, MC_PATH - 1);
    sifParamFname.name[MC_PATH - 1] = 0;
    sifParamFname.port = port;
    sifParamFname.slot = slot;
    sifParamFname.mode = 0;
    result = sceSifCallRpc(&mcClientID, MC_DELETE, SIF_RPC_M_NOWAIT, &sifParamFname,
                           sizeof(sifParamFname), retval, sizeof(int), mceSifRpcEndFunc, 0);
    if (!result)
        mcRunCmdNo = MC_DELETE;
    else
        SignalSema(semaidRegFunc);
    return result;
}

/* Flush a file descriptor. */
int sceMcFlush(int fd)
{
    int result;
    if (!mcClientID.serve)
        return MC_UNBOUND;
    if (PollSema(semaidRegFunc) < 0)
        return MC_BUSY;
    sifParamOrd.fd = fd;
    result = sceSifCallRpc(&mcClientID, MC_FLUSH, SIF_RPC_M_NOWAIT, &sifParamOrd,
                           sizeof(sifParamOrd), retval, sizeof(int), mceSifRpcEndFunc, 0);
    if (!result)
        mcRunCmdNo = MC_FLUSH;
    else
        SignalSema(semaidRegFunc);
    return result;
}

/* Update the selected fields of a directory entry. */
int sceMcSetFileInfo(int port, int slot, const char *name,
                     const sceMcTblGetDir *info, int flags)
{
    int result;
    if (!mcClientID.serve)
        return MC_UNBOUND;
    if (PollSema(semaidRegFunc) < 0)
        return MC_BUSY;
    if (!name || !*name) {
        SignalSema(semaidRegFunc);
        return MC_BAD_NAME;
    }
    sifParamFname.port = port;
    sifParamFname.slot = slot;
    flags &= MC_INFO_MASK;
    sifParamFname.mode = flags;
    memcpy(&buffFileInfo, info, sizeof(buffFileInfo));
    sifParamFname.table = &buffFileInfo;
    strncpy(sifParamFname.name, name, MC_PATH - 1);
    sifParamFname.name[MC_PATH - 1] = 0;
    FlushCache(WRITEBACK_DCACHE);
    result = sceSifCallRpc(&mcClientID, MC_SETINFO, SIF_RPC_M_NOWAIT, &sifParamFname,
                           sizeof(sifParamFname), retval, sizeof(int), mceSifRpcEndFunc, 0);
    if (!result)
        mcRunCmdNo = MC_SETINFO;
    else
        SignalSema(semaidRegFunc);
    return result;
}

/* Rename a file using the name field of a directory entry. */
int sceMcRename(int port, int slot, const char *name, const char *newName)
{
    int result;
    if (!mcClientID.serve)
        return MC_UNBOUND;
    if (PollSema(semaidRegFunc) < 0)
        return MC_BUSY;
    if (!name || !*name || !newName) {
        SignalSema(semaidRegFunc);
        return MC_BAD_NAME;
    }
    sifParamFname.port = port;
    sifParamFname.slot = slot;
    sifParamFname.mode = MC_CHANGE_NAME;
    strncpy(sifParamFname.name, name, MC_PATH - 1);
    sifParamFname.name[MC_PATH - 1] = 0;
    strncpy((char *)buffFileInfo.EntryName, newName, sizeof(buffFileInfo.EntryName));
    buffFileInfo.EntryName[sizeof(buffFileInfo.EntryName) - 1] = 0;
    sifParamFname.table = &buffFileInfo;
    FlushCache(WRITEBACK_DCACHE);
    result = sceSifCallRpc(&mcClientID, MC_SETINFO, SIF_RPC_M_NOWAIT, &sifParamFname,
                           sizeof(sifParamFname), retval, sizeof(int), mceSifRpcEndFunc, 0);
    if (!result)
        mcRunCmdNo = MC_RENAME;
    else
        SignalSema(semaidRegFunc);
    return result;
}

/* Request removal of the card format. */
int sceMcUnformat(int port, int slot)
{
    int result;
    if (!mcClientID.serve)
        return MC_UNBOUND;
    if (PollSema(semaidRegFunc) < 0)
        return MC_BUSY;
    sifParamOrd.port = port;
    sifParamOrd.slot = slot;
    result = sceSifCallRpc(&mcClientID, MC_UNFORMAT, SIF_RPC_M_NOWAIT, &sifParamOrd,
                           sizeof(sifParamOrd), retval, sizeof(int), mceSifRpcEndFunc, 0);
    if (!result)
        mcRunCmdNo = MC_UNFORMAT;
    else
        SignalSema(semaidRegFunc);
    return result;
}

/* Query the number of available directory entries. */
int sceMcGetEntSpace(int port, int slot, const char *name)
{
    int result;
    if (!mcClientID.serve)
        return MC_UNBOUND;
    if (PollSema(semaidRegFunc) < 0)
        return MC_BUSY;
    if (!name || !*name) {
        SignalSema(semaidRegFunc);
        return MC_BAD_NAME;
    }
    sifParamFname.port = port;
    sifParamFname.slot = slot;
    strncpy(sifParamFname.name, name, MC_PATH - 1);
    sifParamFname.name[MC_PATH - 1] = 0;
    result = sceSifCallRpc(&mcClientID, MC_ENTSPACE, SIF_RPC_M_NOWAIT, &sifParamFname,
                           sizeof(sifParamFname), retval, sizeof(int), mceSifRpcEndFunc, 0);
    if (!result)
        mcRunCmdNo = MC_ENTSPACE;
    else
        SignalSema(semaidRegFunc);
    return result;
}
