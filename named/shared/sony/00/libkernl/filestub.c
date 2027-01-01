/* EE file service client. Library assignment is a guess from the kernel path. */
#include "fspriv.h"
#include "stddef.h"
#include "stdarg.h"

int _sceFs_q[FS_MAX] = {
    FS_FREE, FS_FREE, FS_FREE, FS_FREE, FS_FREE, FS_FREE, FS_FREE, FS_FREE,
    FS_FREE, FS_FREE, FS_FREE, FS_FREE, FS_FREE, FS_FREE, FS_FREE, FS_FREE,
    FS_FREE, FS_FREE, FS_FREE, FS_FREE, FS_FREE, FS_FREE, FS_FREE, FS_FREE,
    FS_FREE, FS_FREE, FS_FREE, FS_FREE, FS_FREE, FS_FREE, FS_FREE, FS_FREE
};
static u_int ee_retbuf_sel = 0;
static int _fs_init = 0;
static int _fs_rcv_bufdbl = 0;
static int _fs_semid = -1;
static int _fs_iob_semid = -1;
static int _fs_fsq_semid = -1;
static char *_fswildcard = "....";
static u_char _send_data[FS_SEND_SIZE] ALIGNED;
static u_char _rcv_data_rpc[CACHE_LINE] ALIGNED;
static u_char _rcv_data_cmd[2][FS_REPLY_SIZE] ALIGNED;
static _sceFsIob _iob[FS_MAX];
static sceSifClientData _cd ALIGNED;
static char _fsversion[FS_VERSION_SIZE];
static int _sif_FsRcv_Data[CACHE_LINE / sizeof(int)] ALIGNED;
static int _sif_FsPoff_Data[CACHE_LINE / sizeof(int)] ALIGNED;
static void *sceCbPoff_Gp ALIGNED;

/* Create the descriptor and asynchronous queue locks on first use. */
static void _sceFsIobSemaMK(void)
{
    sceSemaParam sema;
    if (_fs_iob_semid == -1) {
        sema.option = 0;
        sema.initCount = 1;
        sema.maxCount = 1;
        _fs_iob_semid = CreateSema(&sema);
        _fs_fsq_semid = CreateSema(&sema);
    }
}

/* Reserve the first free descriptor. */
static _sceFsIob *new_iob(void)
{
    _sceFsIob *io;
    _sceFsIobSemaMK();
    WaitSema(_fs_iob_semid);
    for (io = _iob; io < &_iob[FS_MAX]; io++) {
        if (!io->i_flag) {
            io->i_flag = FS_RESERVED;
            SignalSema(_fs_iob_semid);
            return io;
        }
    }
    SignalSema(_fs_iob_semid);
    return 0;
}

/* Look up a descriptor by its EE index. */
static _sceFsIob *get_iob(int fd)
{
    _sceFsIob *io;
    _sceFsIobSemaMK();
    WaitSema(_fs_iob_semid);
    if (fd < 0 || fd >= FS_MAX) {
        SignalSema(_fs_iob_semid);
        return 0;
    }
    io = &_iob[fd];
    SignalSema(_fs_iob_semid);
    return io;
}

/* The DMA payload is a byte buffer. Copy individual fields without
   assuming word alignment for the incoming header or control arguments. */
#define FS_FIELD(member) (rcv_buf + offsetof(FsReply, member))

/* Receive a completion, repair partial reads and deliver any extra output. */
static void _sceFs_Rcv_Intr(void *pkt, void *data)
{
    int ee_semid;
    u_int ee_retmod, ee_retadr, ee_retsiz;
    u_char *rcv_buf;
    _sceFsReadIntrData *edges;
    u_char *cached, *uncached;
    u_int r_addr, r_size;
    int i;

    ee_retbuf_sel = _fs_rcv_bufdbl ? ((sceSifCmdHdr *)pkt)->opt : 0;
    rcv_buf = UNCACHED(_rcv_data_cmd[ee_retbuf_sel]);
    memcpy(&ee_semid, FS_FIELD(header.ee_semid), sizeof(ee_semid));
    memcpy(&ee_retmod, FS_FIELD(header.ee_retmod), sizeof(ee_retmod));
    memcpy(&ee_retadr, FS_FIELD(header.ee_retadr), sizeof(ee_retadr));
    memcpy(&ee_retsiz, FS_FIELD(header.ee_retsiz), sizeof(ee_retsiz));
    if (ee_semid >= 0)
        memcpy((void *)ee_retadr, FS_FIELD(header.data_top), ee_retsiz);
    switch (ee_retmod) {
    case FS_READ:
        edges = (_sceFsReadIntrData *)FS_FIELD(read.edges);
        if (edges->psize > 0) {
            cached = (u_char *)edges->paddr;
            uncached = UNCACHED(cached);
            for (i = 0; i < edges->psize; i++)
                cached[i] = uncached[i] = edges->pdata[i];
        }
        if (edges->ssize > 0) {
            cached = (u_char *)edges->saddr;
            uncached = UNCACHED(cached);
            for (i = 0; i < edges->ssize; i++)
                cached[i] = uncached[i] = edges->sdata[i];
        }
        break;
    case FS_DREAD:
        if (*(int *)ee_retadr > 0) {
            memcpy(&r_addr, FS_FIELD(dir.ee_dentadr), sizeof(r_addr));
            memcpy((void *)r_addr, FS_FIELD(dir.dent), sizeof(sceIoDirent));
        }
        break;
    case FS_GETSTAT:
        memcpy(&r_addr, FS_FIELD(stat.addr), sizeof(r_addr));
        memcpy((void *)r_addr, FS_FIELD(stat.record), sizeof(sceIoStat));
        break;
    case FS_DEVCTL:
    case FS_READLINK:
    case FS_IOCTL2:
        memcpy(&r_addr, FS_FIELD(ioctl.ret_argadr), sizeof(r_addr));
        memcpy(&r_size, FS_FIELD(ioctl.ret_argsiz), sizeof(r_size));
        if (r_size > FS_ARG)
            r_size = FS_ARG;
        memcpy((void *)r_addr, FS_FIELD(ioctl.arg), r_size);
        break;
    }
    if (ee_semid < 0) {
        ee_semid = -ee_semid;
        for (i = 0; i < FS_MAX; i++) {
            if (_sceFs_q[i] == ee_semid) {
                _sceFs_q[i] = FS_FREE;
                break;
            }
        }
    } else {
        iSignalSema(ee_semid);
    }
}

#undef FS_FIELD

/* Initialize the lock for the common RPC packet. */
static void _sceFsSemInit(void)
{
    sceSemaParam sema;
    if (_fs_semid == -1) {
        sema.option = 0;
        sema.initCount = 1;
        sema.maxCount = 1;
        _fs_semid = CreateSema(&sema);
    }
}

/* Acquire the common packet. */
static int _sceFsWaitS(int command)
{
    _sceFsSemInit();
    WaitSema(_fs_semid);
    return 0;
}

/* Release the common packet. */
static void _sceFsSigSema(void)
{
    SignalSema(_fs_semid);
}

/* Install a power callback and save its EE GP register in assembly. */
int *scePowerOffHandler(scePowerOffHandlerFunc func, void *arg)
{
    _sceFsPoffData *power = (_sceFsPoffData *)_sif_FsPoff_Data;
    int *old;
    int intr;
    _sceFsWaitS(FS_POWEROFF);
    if (!_fs_init)
        sceFsInit();
    intr = DIntr();
    old = (int *)power->sceFsPoffCbfunc;
    power->sceFsPoffCbdata = arg;
    power->sceFsPoffCbfunc = func;
    __asm__("sw $gp,%0" : "=m"(sceCbPoff_Gp) : : "memory");
    if (intr)
        EIntr();
    _sceFsSigSema();
    return old;
}

/* Call the power handler in its own GP context. The EE assembly changes
   GP as a side effect of saving it, then restores GP and enables interrupts. */
static void _sceFs_Poff_Intr(void *pkt, void *data)
{
    _sceFsPoffData *handler = data;
    void *gp;
    if (handler->sceFsPoffCbfunc) {
        __asm__ __volatile__("move %0,$gp\n\tlw $gp,%1" : "=r"(gp) : "m"(sceCbPoff_Gp));
        handler->sceFsPoffCbfunc(handler->sceFsPoffCbdata);
        __asm__("move $gp,%0" : : "r"(gp));
    }
    __asm__("sync\n\tei");
}

/* Bind to the file service and negotiate command reply buffers. */
int sceFsInit(void)
{
    static u_int rcv_adr[2];
    _sceFsPoffData *power = (_sceFsPoffData *)_sif_FsPoff_Data;
    _sceFsIob *io;
    int intr, delay, count;
    sceSifInitRpc(0);
    power->sceFsPoffCbfunc = 0;
    power->sceFsPoffCbdata = 0;
    intr = DIntr();
    sceSifAddCmdHandler(FS_REPLY_CMD, _sceFs_Rcv_Intr, _sif_FsRcv_Data);
    sceSifAddCmdHandler(FS_POWER_CMD, _sceFs_Poff_Intr, power);
    if (intr)
        EIntr();
    for (;;) {
        if (sceSifBindRpc(&_cd, FS_SERVICE, 0) < 0)
            return -1;
        if (_cd.serve)
            break;
        for (delay = SIF_RETRY_DELAY; delay--; )
            ;
    }
    _sceFsIobSemaMK();
    WaitSema(_fs_iob_semid);
    for (io = _iob; io < &_iob[FS_MAX]; io++)
        io->i_flag = 0;
    SignalSema(_fs_iob_semid);
    rcv_adr[0] = (u_int)_rcv_data_cmd[0];
    rcv_adr[1] = (u_int)_rcv_data_cmd[1];
    if (sceSifCallRpc(&_cd, FS_INIT, 0, rcv_adr, sizeof(rcv_adr),
                      _rcv_data_rpc, FS_VERSION_SIZE + sizeof(count), 0, 0) < 0)
        return FS_ERPC;
    memcpy(_fsversion, UNCACHED(_rcv_data_rpc), FS_VERSION_SIZE);
    memcpy(&count, UNCACHED(_rcv_data_rpc + FS_VERSION_SIZE), sizeof(count));
    _fs_rcv_bufdbl = count == 2;
    _fs_init = 1;
    return 0;
}

/* Check that EE and IOP versions agree or either is a wildcard. */
static int _fs_version(void)
{
    char *version = __ps2_klibinfo__ + LIB_VERSION_OFFSET;
    int mismatch = 0;
    if (memcmp(_fsversion, version, FS_VERSION_SIZE) &&
        memcmp(_fsversion, _fswildcard, FS_VERSION_SIZE) &&
        memcmp(version, _fswildcard, FS_VERSION_SIZE))
        mismatch = 1;
    return mismatch;
}

/* Discard the negotiated file service version. */
int sceFsReset(void)
{
    _fs_init = 0;
    memset(_fsversion, 0, sizeof(_fsversion));
    return 0;
}

/* Each call owns a completion semaphore. Only the initial RPC uses the
   shared packet lock. The command interrupt supplies the actual result. */
#define FS_COMPLETION(type)                                             \
    sceSemaParam sema;                                                  \
    type result;                                                        \
    int id, ret

#define FS_PREPARE(req) {                                               \
    sema.maxCount = 1;                                                  \
    sema.initCount = 0;                                                 \
    sema.option = 0;                                                    \
    id = CreateSema(&sema);                                             \
    (req)->ee_semid = id;                                               \
    (req)->ee_retadr = (u_int)&result;                                  \
    (req)->ee_retsiz = sizeof(result);                                  \
}

#define FS_SUBMIT(op, len, error) {                                     \
    if (sceSifCallRpc(&_cd, op, 0, _send_data, len,                     \
                      _rcv_data_rpc, sizeof(int), 0, 0) < 0) {          \
        DeleteSema(id);                                                 \
        _sceFsSigSema();                                                \
        return error;                                                   \
    }                                                                   \
}

#define FS_ACCEPT(error) {                                              \
    ret = *(int *)UNCACHED(_rcv_data_rpc);                              \
    _sceFsSigSema();                                                    \
    if (!ret) {                                                         \
        DeleteSema(id);                                                 \
        return error;                                                   \
    }                                                                   \
}

/* The caller snapshots the descriptor flags before submitting the request.
   A negative semaphore tells the interrupt to remove the queue entry. */
#define FS_QUEUE(req, flags) {                                          \
    int entry;                                                          \
    if (flags & FS_NOWAIT) {                                            \
        WaitSema(_fs_fsq_semid);                                        \
        for (entry = 0; entry < FS_MAX; entry++) {                      \
            if (_sceFs_q[entry] == FS_FREE) {                           \
                _sceFs_q[entry] = (req)->ee_semid;                      \
                (req)->ee_semid = -(req)->ee_semid;                     \
                break;                                                  \
            }                                                           \
        }                                                               \
        SignalSema(_fs_fsq_semid);                                      \
    }                                                                   \
}

/* Open an IOP file and install its descriptor in the EE table. */
int sceOpen(const char *name, int flags, ...)
{
    _sceFsOpenData *req;
    _sceFsIob *io;
    FS_COMPLETION(int);
    va_list ap;
    int i;
    u_int mode;
    req = (_sceFsOpenData *)_send_data;
    _sceFsWaitS(FS_OPEN);
    if (!_fs_init)
        sceFsInit();
    if (_fs_version()) {
        _sceFsSigSema();
        return FS_EVERSION;
    }
    io = new_iob();
    if (!io) {
        _sceFsSigSema();
        return FS_ENODEV;
    }
    va_start(ap, flags);
    mode = va_arg(ap, u_int);
    va_end(ap);
    for (i = 0; i < FS_PATH && (req->name[i] = name[i]); i++)
        ;
    if (i == FS_PATH)
        req->name[FS_PATH - 1] = 0;
    req->flag = flags & FS_IOP_FLAGS;
    req->mode = mode;
    req->ee_fds = io - _iob;
    FS_PREPARE(req);
    FS_SUBMIT(FS_OPEN, sizeof(*req), FS_EAGAIN);
    FS_ACCEPT(FS_EAGAIN);
    WaitSema(id);
    DeleteSema(id);
    if (result < 0) {
        WaitSema(_fs_iob_semid);
        io->i_flag = 0;
        SignalSema(_fs_iob_semid);
        return result;
    } else {
        WaitSema(_fs_iob_semid);
        io->i_fd = result;
        io->i_flag |= flags;
        ret = io - _iob;
        SignalSema(_fs_iob_semid);
    }
    return ret;
}

/* Close the IOP file and release its descriptor. */
int sceClose(int fd)
{
    _sceFsCloseData *req = (_sceFsCloseData *)_send_data;
    _sceFsIob *io = get_iob(fd);
    FS_COMPLETION(int);
    _sceFsWaitS(FS_CLOSE);
    if (!_fs_init) {
        _sceFsSigSema();
        return -1;
    }
    if (!io || !io->i_flag) {
        _sceFsSigSema();
        return FS_EBADF;
    }
    req->fd = io->i_fd;
    req->ee_fds = io - _iob;
    FS_PREPARE(req);
    FS_SUBMIT(FS_CLOSE, sizeof(*req), FS_EAGAIN);
    io->i_flag = 0;
    FS_ACCEPT(FS_EAGAIN);
    WaitSema(id);
    DeleteSema(id);
    if (result < 0)
        return result;
    return 0;
}

/* Seek to a 32-bit file offset. */
int sceLseek(int fd, int offset, int where)
{
    _sceFsLseekData *req = (_sceFsLseekData *)_send_data;
    _sceFsIob *io = get_iob(fd);
    FS_COMPLETION(int);
    u_int flags;
    _sceFsWaitS(FS_LSEEK);
    if (!_fs_init) {
        _sceFsSigSema();
        return -1;
    }
    if (!io || !io->i_flag) {
        _sceFsSigSema();
        return FS_EBADF;
    }
    flags = io->i_flag;
    req->fd = io->i_fd;
    req->offset = offset;
    req->how = where;
    req->ee_fds = io - _iob;
    FS_PREPARE(req);
    FS_QUEUE(req, flags);
    FS_SUBMIT(FS_LSEEK, sizeof(*req), FS_EAGAIN);
    FS_ACCEPT(FS_EAGAIN);
    if (flags & FS_NOWAIT) {
        DeleteSema(id);
        return 0;
    }
    WaitSema(id);
    DeleteSema(id);
    return result;
}

/* Read into an EE buffer, allowing unaligned ends. */
int sceRead(int fd, void *buf, int size)
{
    _sceFsReadData *req = (_sceFsReadData *)_send_data;
    _sceFsIob *io = get_iob(fd);
    FS_COMPLETION(int);
    u_int flags;
    _sceFsWaitS(FS_READ);
    if (!_fs_init) {
        _sceFsSigSema();
        return -1;
    }
    if (!io || !io->i_flag) {
        _sceFsSigSema();
        return FS_EBADF;
    }
    flags = io->i_flag;
    req->fd = io->i_fd;
    req->addr = (u_int)buf;
    req->size = size;
    req->ee_fds = io - _iob;
    FS_PREPARE(req);
    FS_QUEUE(req, flags);
    if (!(flags & FS_NOCACHE))
        sceSifWriteBackDCache(buf, size);
    sceSifWriteBackDCache(req, sizeof(*req));
    FS_SUBMIT(FS_READ, sizeof(*req), FS_EAGAIN);
    FS_ACCEPT(FS_EAGAIN);
    if (flags & FS_NOWAIT) {
        DeleteSema(id);
        return 0;
    }
    WaitSema(id);
    DeleteSema(id);
    return result;
}

/* Send an unaligned prefix in the packet and the rest via DMA. */
int sceWrite(int fd, const void *buf, int size)
{
    _sceFsWriteData *req = (_sceFsWriteData *)_send_data;
    _sceFsIob *io = get_iob(fd);
    FS_COMPLETION(int);
    int i, prefix;
    u_int flags;
    _sceFsWaitS(FS_WRITE);
    if (!_fs_init) {
        _sceFsSigSema();
        return -1;
    }
    if (!io || !io->i_flag) {
        _sceFsSigSema();
        return FS_EBADF;
    }
    flags = io->i_flag;
    req->fd = io->i_fd;
    req->size = size;
    req->addr = (u_int)buf;
    req->ee_fds = io - _iob;
    FS_PREPARE(req);
    FS_QUEUE(req, flags);
    if (((u_int)buf & (DMA_ALIGN - 1)) == 0)
        prefix = 0;
    else
        prefix = ((u_int)buf / DMA_ALIGN) * DMA_ALIGN + DMA_ALIGN - (u_int)buf;
    if (size < prefix)
        prefix = size;
    if (!(flags & FS_NOCACHE))
        sceSifWriteBackDCache((void *)buf, size);
    req->psize = prefix;
    buf = UNCACHED(buf);
    for (i = 0; i < prefix; i++)
        req->pdata[i] = ((const u_char *)buf)[i];
    FS_SUBMIT(FS_WRITE, sizeof(*req), FS_EAGAIN);
    FS_ACCEPT(FS_EAGAIN);
    if (flags & FS_NOWAIT) {
        DeleteSema(id);
        return 0;
    }
    WaitSema(id);
    DeleteSema(id);
    return result;
}

#define FS_RESULT_ADDR(index) \
    UNCACHED(_rcv_data_cmd[index] + offsetof(FsReply, header.data_top))

/* Handle local queue queries or pass a control block to the driver. */
int sceIoctl(int fd, int cmd, void *arg)
{
    _sceFsIoctlData *req = (_sceFsIoctlData *)_send_data;
    _sceFsIob *io = get_iob(fd);
    FS_COMPLETION(int);
    static int *ip0;
    int i;
    _sceFsWaitS(FS_IOCTL);
    ip0 = arg;
    if (!_fs_init)
        sceFsInit();
    if (!io || !io->i_flag) {
        _sceFsSigSema();
        return FS_EBADF;
    }
    req->ret_argadr = 0;
    req->ret_argsiz = 0;
    switch (cmd) {
    case FS_QUEUE_STATUS:
        WaitSema(_fs_fsq_semid);
        for (i = 0; i < FS_MAX; i++)
            if (_sceFs_q[i] != FS_FREE)
                break;
        if (i == FS_MAX)
            *ip0 = 0;
        else
            *ip0 = 1;
        SignalSema(_fs_fsq_semid);
        _sceFsSigSema();
        return 0;
    case FS_RESULT:
        *(int *)arg = *(int *)FS_RESULT_ADDR(ee_retbuf_sel);
        _sceFsSigSema();
        return 0;
    case FS_RESULT64:
        *(long *)arg = *(long *)FS_RESULT_ADDR(ee_retbuf_sel);
        _sceFsSigSema();
        return 0;
    }
    req->fd = io->i_fd;
    req->cmd = cmd;
    if (!arg)
        req->arglen = 0;
    else {
        req->arglen = FS_ARG;
        memcpy(req->arg, arg, FS_ARG);
    }
    FS_PREPARE(req);
    sceSifWriteBackDCache(_send_data, sizeof(*req));
    FS_SUBMIT(FS_IOCTL, sizeof(*req), FS_EAGAIN);
    FS_ACCEPT(FS_EAGAIN);
    WaitSema(id);
    DeleteSema(id);
    return result;
}

/* Issue a descriptor control operation with explicit argument and reply sizes. */
int sceIoctl2(int fd, int cmd, const void *arg, u_int argSize, void *out, u_int outSize)
{
    _sceFsIoctlData *req = (_sceFsIoctlData *)_send_data;
    _sceFsIob *io = get_iob(fd);
    FS_COMPLETION(int);
    _sceFsWaitS(FS_IOCTL2);
    if (!_fs_init)
        sceFsInit();
    if (!io || !io->i_flag) {
        _sceFsSigSema();
        return FS_EBADF;
    }
    if (argSize > FS_ARG || outSize > FS_ARG) {
        _sceFsSigSema();
        return FS_EINVAL;
    }
    /* The command sets arglen again after the optional copy. */
    if (!arg)
        req->arglen = 0;
    else
        memcpy(req->arg, arg, argSize);
    req->fd = io->i_fd;
    req->cmd = cmd;
    req->arglen = argSize;
    FS_PREPARE(req);
    req->ret_argadr = out;
    req->ret_argsiz = outSize;
    sceSifWriteBackDCache(_send_data, sizeof(*req));
    FS_SUBMIT(FS_IOCTL2, sizeof(*req), FS_EAGAIN);
    FS_ACCEPT(FS_EAGAIN);
    WaitSema(id);
    DeleteSema(id);
    return result;
}

/* Send a pathname and its terminator without the unused part of the buffer. */
static int _sceCallCode(const char *name, int command)
{
    _sceFsNameData *req = (_sceFsNameData *)_send_data;
    FS_COMPLETION(int);
    int i;
    _sceFsWaitS(command);
    if (!_fs_init)
        sceFsInit();
    for (i = 0; i < FS_PATH && (req->name[i] = name[i]); i++)
        ;
    if (i == FS_PATH) {
        i--;
        req->name[i] = 0;
    }
    FS_PREPARE(req);
    FS_SUBMIT(command, sizeof(*req) - FS_PATH + i + 1, FS_EAGAIN);
    FS_ACCEPT(FS_EAGAIN);
    WaitSema(id);
    DeleteSema(id);
    return result;
}

/* Remove a file. */
int sceRemove(const char *name)
{
    return _sceCallCode(name, FS_REMOVE);
}

/* Create a directory with the requested mode. */
int sceMkdir(const char *name, int mode)
{
    _sceFsMkdirData *req = (_sceFsMkdirData *)_send_data;
    FS_COMPLETION(int);
    int i;
    _sceFsWaitS(FS_MKDIR);
    if (!_fs_init)
        sceFsInit();
    for (i = 0; i < FS_PATH && (req->name[i] = name[i]); i++)
        ;
    if (i == FS_PATH) {
        i--;
        req->name[i] = 0;
    }
    req->flag = mode;
    FS_PREPARE(req);
    FS_SUBMIT(FS_MKDIR, sizeof(*req) - FS_PATH + i + 1, FS_EAGAIN);
    FS_ACCEPT(FS_EAGAIN);
    WaitSema(id);
    DeleteSema(id);
    return result;
}

/* Remove a directory. */
int sceRmdir(const char *name)
{
    return _sceCallCode(name, FS_RMDIR);
}

/* Format a device, optionally specifying its backing block device. */
int sceFormat(const char *device, const char *block, const void *arg, int argSize)
{
    _sceFsFormatData *req = (_sceFsFormatData *)_send_data;
    FS_COMPLETION(int);
    int i;
    _sceFsWaitS(FS_FORMAT);
    if (!_fs_init)
        sceFsInit();
    for (i = 0; i < FS_PATH && (req->path[i] = device[i]); i++)
        ;
    if (i == FS_PATH)
        req->path[FS_PATH - 1] = 0;
    if (!block)
        req->blkdevname[0] = 0;
    else {
        for (i = 0; i < FS_PATH && (req->blkdevname[i] = block[i]); i++)
            ;
        if (i == FS_PATH)
            req->blkdevname[FS_PATH - 1] = 0;
    }
    if (argSize > FS_ARG) {
        _sceFsSigSema();
        return FS_E2BIG;
    }
    for (i = 0; i < argSize; i++)
        req->arg[i] = ((const u_char *)arg)[i];
    req->arglen = argSize;
    FS_PREPARE(req);
    sceSifWriteBackDCache(_send_data, sizeof(*req));
    FS_SUBMIT(FS_FORMAT, sizeof(*req), FS_EAGAIN);
    FS_ACCEPT(FS_EAGAIN);
    WaitSema(id);
    DeleteSema(id);
    return result;
}

/* Register an IOP driver. */
int sceAddDrv(void *driver)
{
    _sceFsAddrData *req = (_sceFsAddrData *)_send_data;
    FS_COMPLETION(int);
    _sceFsWaitS(FS_ADDDRV);
    if (!_fs_init)
        sceFsInit();
    req->addr = driver;
    FS_PREPARE(req);
    FS_SUBMIT(FS_ADDDRV, sizeof(*req), -1);
    FS_ACCEPT(-1);
    WaitSema(id);
    DeleteSema(id);
    return result;
}

/* Remove a driver by name. */
int sceDelDrv(const char *name)
{
    return _sceCallCode(name, FS_DELDRV);
}

/* Associate the directory handle with a free EE descriptor. */
int sceDopen(const char *name)
{
    int result;
    _sceFsIob *io;
    _sceFsWaitS(FS_DOPEN);
    if (!_fs_init)
        sceFsInit();
    _sceFsSigSema();
    io = new_iob();
    if (!io)
        return FS_ENODEV;
    result = _sceCallCode(name, FS_DOPEN);
    if (result < 0) {
        WaitSema(_fs_iob_semid);
        io->i_flag = 0;
        SignalSema(_fs_iob_semid);
        return result;
    } else {
        WaitSema(_fs_iob_semid);
        io->i_fd = result;
        result = io - _iob;
        SignalSema(_fs_iob_semid);
    }
    return result;
}

/* Close the IOP directory and release its descriptor. */
int sceDclose(int fd)
{
    _sceFsCloseData *req = (_sceFsCloseData *)_send_data;
    _sceFsIob *io = get_iob(fd);
    FS_COMPLETION(int);
    _sceFsWaitS(FS_DCLOSE);
    if (!_fs_init) {
        _sceFsSigSema();
        return -1;
    }
    if (!io || !io->i_flag) {
        _sceFsSigSema();
        return FS_EBADF;
    }
    req->fd = io->i_fd;
    FS_PREPARE(req);
    FS_SUBMIT(FS_DCLOSE, sizeof(*req), FS_EAGAIN);
    io->i_flag = 0;
    FS_ACCEPT(FS_EAGAIN);
    WaitSema(id);
    DeleteSema(id);
    if (result < 0)
        return result;
    return 0;
}

/* Request the next directory entry. */
int sceDread(int fd, sceIoDirent *entry)
{
    _sceFsReadData *req = (_sceFsReadData *)_send_data;
    _sceFsIob *io = get_iob(fd);
    FS_COMPLETION(int);
    _sceFsWaitS(FS_DREAD);
    if (!_fs_init) {
        _sceFsSigSema();
        return -1;
    }
    if (!io || !io->i_flag) {
        _sceFsSigSema();
        return FS_EBADF;
    }
    req->fd = io->i_fd;
    req->addr = (u_int)entry;
    FS_PREPARE(req);
    /* The DREAD error path waits here even if dispatch failed. */
    if (sceSifCallRpc(&_cd, FS_DREAD, 0, _send_data, sizeof(*req),
                      _rcv_data_rpc, sizeof(int), 0, 0) < 0) {
        WaitSema(id);
        _sceFsSigSema();
        return FS_EAGAIN;
    }
    FS_ACCEPT(FS_EAGAIN);
    WaitSema(id);
    DeleteSema(id);
    return result;
}

/* Request the status record for a path. */
int sceGetstat(const char *name, sceIoStat *stat)
{
    _sceFsGStatData *req = (_sceFsGStatData *)_send_data;
    FS_COMPLETION(int);
    int i;
    _sceFsWaitS(FS_GETSTAT);
    if (!_fs_init)
        sceFsInit();
    for (i = 0; i < FS_PATH && (req->name[i] = name[i]); i++)
        ;
    if (i == FS_PATH) {
        i--;
        req->name[i] = 0;
    }
    req->addr = stat;
    FS_PREPARE(req);
    FS_SUBMIT(FS_GETSTAT, sizeof(*req) - FS_PATH + i + 1, FS_EAGAIN);
    FS_ACCEPT(FS_EAGAIN);
    WaitSema(id);
    DeleteSema(id);
    return result;
}

/* Update selected file status fields. */
int sceChstat(const char *name, const sceIoStat *stat, int mask)
{
    _sceFsCStatData *req = (_sceFsCStatData *)_send_data;
    FS_COMPLETION(int);
    int i;
    _sceFsWaitS(FS_CHSTAT);
    if (!_fs_init)
        sceFsInit();
    for (i = 0; i < FS_PATH && (req->name[i] = name[i]); i++)
        ;
    if (i == FS_PATH) {
        i--;
        req->name[i] = 0;
    }
    memcpy(&req->stat, stat, sizeof(*stat));
    req->cbit = mask;
    FS_PREPARE(req);
    sceSifWriteBackDCache(_send_data, sizeof(*req));
    FS_SUBMIT(FS_CHSTAT, sizeof(*req) - FS_PATH + i + 1, FS_EAGAIN);
    FS_ACCEPT(FS_EAGAIN);
    WaitSema(id);
    DeleteSema(id);
    return result;
}

/* Rename a path. */
int sceRename(const char *src, const char *dst)
{
    _sceFsRenameData *req = (_sceFsRenameData *)_send_data;
    FS_COMPLETION(int);
    int i;
    _sceFsWaitS(FS_RENAME);
    if (!_fs_init)
        sceFsInit();
    for (i = 0; i < FS_PATH && (req->oldpath[i] = src[i]); i++)
        ;
    if (i == FS_PATH)
        req->oldpath[FS_PATH - 1] = 0;
    for (i = 0; i < FS_PATH && (req->newpath[i] = dst[i]); i++)
        ;
    if (i == FS_PATH)
        req->newpath[FS_PATH - 1] = 0;
    FS_PREPARE(req);
    sceSifWriteBackDCache(_send_data, sizeof(*req));
    FS_SUBMIT(FS_RENAME, sizeof(*req), FS_EAGAIN);
    FS_ACCEPT(FS_EAGAIN);
    WaitSema(id);
    DeleteSema(id);
    return result;
}

/* Change the working directory. */
int sceChdir(const char *name)
{
    return _sceCallCode(name, FS_CHDIR);
}

/* Synchronize a device with the supplied flags. */
int sceSync(const char *name, int flags)
{
    _sceFsSyncData *req = (_sceFsSyncData *)_send_data;
    FS_COMPLETION(int);
    int i;
    _sceFsWaitS(FS_SYNC);
    if (!_fs_init)
        sceFsInit();
    for (i = 0; i < FS_PATH && (req->path[i] = name[i]); i++)
        ;
    if (i == FS_PATH)
        req->path[FS_PATH - 1] = 0;
    req->flag = flags;
    FS_PREPARE(req);
    FS_SUBMIT(FS_SYNC, sizeof(*req), FS_EAGAIN);
    FS_ACCEPT(FS_EAGAIN);
    WaitSema(id);
    DeleteSema(id);
    return result;
}

/* Mount a block device with an optional argument block. */
int sceMount(const char *device, const char *block, int flags, const void *arg, int argSize)
{
    _sceFsMountData *req = (_sceFsMountData *)_send_data;
    FS_COMPLETION(int);
    int i;
    _sceFsWaitS(FS_MOUNT);
    if (!_fs_init)
        sceFsInit();
    for (i = 0; i < FS_PATH && (req->fsdevname[i] = device[i]); i++)
        ;
    if (i == FS_PATH)
        req->fsdevname[FS_PATH - 1] = 0;
    for (i = 0; i < FS_PATH && (req->blkdevname[i] = block[i]); i++)
        ;
    if (i == FS_PATH)
        req->blkdevname[FS_PATH - 1] = 0;
    if (argSize > FS_ARG) {
        _sceFsSigSema();
        return FS_E2BIG;
    }
    for (i = 0; i < argSize; i++)
        req->arg[i] = ((const u_char *)arg)[i];
    req->arglen = argSize;
    req->flag = flags;
    FS_PREPARE(req);
    sceSifWriteBackDCache(_send_data, sizeof(*req));
    FS_SUBMIT(FS_MOUNT, sizeof(*req), FS_EAGAIN);
    FS_ACCEPT(FS_EAGAIN);
    WaitSema(id);
    DeleteSema(id);
    return result;
}

/* Unmount a device. */
int sceUmount(const char *name)
{
    return _sceCallCode(name, FS_UMOUNT);
}

/* Seek to a 64-bit file offset. */
long sceLseek64(int fd, long offset, int where)
{
    _sceFsLseek64Data *req = (_sceFsLseek64Data *)_send_data;
    _sceFsIob *io = get_iob(fd);
    FS_COMPLETION(long);
    u_int flags;
    _sceFsWaitS(FS_LSEEK64);
    if (!_fs_init) {
        _sceFsSigSema();
        return -1;
    }
    if (!io || !io->i_flag) {
        _sceFsSigSema();
        return FS_EBADF;
    }
    flags = io->i_flag;
    req->fd = io->i_fd;
    req->offset = offset;
    req->how = where;
    req->ee_fds = io - _iob;
    FS_PREPARE(req);
    FS_QUEUE(req, flags);
    FS_SUBMIT(FS_LSEEK64, sizeof(*req), FS_EAGAIN);
    FS_ACCEPT(FS_EAGAIN);
    if (flags & FS_NOWAIT) {
        DeleteSema(id);
        return 0;
    }
    WaitSema(id);
    DeleteSema(id);
    return result;
}

/* Send a control operation to a named device. */
int sceDevctl(const char *name, int cmd, const void *arg, u_int argSize,
              void *out, u_int outSize)
{
    FS_COMPLETION(int);
    _sceFsDevctlData *req;
    int i;
    _sceFsWaitS(FS_DEVCTL);
    req = (_sceFsDevctlData *)_send_data;
    if (!_fs_init)
        sceFsInit();
    for (i = 0; i < FS_PATH && (req->path[i] = name[i]); i++)
        ;
    if (i == FS_PATH)
        req->path[FS_PATH - 1] = 0;
    if (argSize > FS_ARG || outSize > FS_ARG) {
        _sceFsSigSema();
        return FS_EINVAL;
    }
    for (i = 0; i < argSize; i++)
        req->arg_buf[i] = ((const u_char *)arg)[i];
    req->arglen = argSize;
    req->cmd = cmd;
    FS_PREPARE(req);
    req->ret_argadr = out;
    req->ret_arglen = outSize;
    sceSifWriteBackDCache(_send_data, sizeof(*req));
    FS_SUBMIT(FS_DEVCTL, sizeof(*req), FS_EAGAIN);
    FS_ACCEPT(FS_EAGAIN);
    WaitSema(id);
    DeleteSema(id);
    return result;
}

/* Create a symbolic link. */
int sceSymlink(const char *src, const char *dst)
{
    _sceFsSymlinkData *req = (_sceFsSymlinkData *)_send_data;
    FS_COMPLETION(int);
    int i;
    _sceFsWaitS(FS_RENAME);
    if (!_fs_init)
        sceFsInit();
    for (i = 0; i < FS_PATH && (req->existing[i] = src[i]); i++)
        ;
    if (i == FS_PATH)
        req->existing[FS_PATH - 1] = 0;
    for (i = 0; i < FS_PATH && (req->new[i] = dst[i]); i++)
        ;
    if (i == FS_PATH)
        req->new[FS_PATH - 1] = 0;
    FS_PREPARE(req);
    FS_SUBMIT(FS_SYMLINK, sizeof(*req), FS_EAGAIN);
    FS_ACCEPT(FS_EAGAIN);
    WaitSema(id);
    DeleteSema(id);
    return result;
}

/* Read a symbolic link target up to the protocol length limit. */
int sceReadlink(const char *name, char *buf, u_int size)
{
    _sceFsReadlinkData *req = (_sceFsReadlinkData *)_send_data;
    FS_COMPLETION(int);
    int i;
    _sceFsWaitS(FS_RENAME);
    if (!_fs_init)
        sceFsInit();
    for (i = 0; i < FS_PATH && (req->path[i] = name[i]); i++)
        ;
    if (i == FS_PATH)
        req->path[FS_PATH - 1] = 0;
    if (size >= FS_PATH)
        size = FS_PATH - 1;
    req->bufaddr = (u_int)buf;
    req->bufsize = size;
    sceSifWriteBackDCache(buf, size);
    FS_PREPARE(req);
    /* READLINK sends the same length as SYMLINK, including unused space. */
    FS_SUBMIT(FS_READLINK, sizeof(_sceFsSymlinkData), FS_EAGAIN);
    FS_ACCEPT(FS_EAGAIN);
    WaitSema(id);
    DeleteSema(id);
    return result;
}
