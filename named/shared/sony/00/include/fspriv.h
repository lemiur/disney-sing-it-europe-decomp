#ifndef FSPRIV_H
#define FSPRIV_H
#include "libfile.h"
/* The constant names are ours. The operation selects the wire layout. */
enum {
    FS_OPEN, FS_CLOSE, FS_READ, FS_WRITE, FS_LSEEK, FS_IOCTL, FS_REMOVE,
    FS_MKDIR, FS_RMDIR, FS_DOPEN, FS_DCLOSE, FS_DREAD, FS_GETSTAT, FS_CHSTAT,
    FS_FORMAT, FS_ADDDRV, FS_DELDRV, FS_RENAME, FS_CHDIR, FS_SYNC, FS_MOUNT,
    FS_UMOUNT, FS_LSEEK64, FS_DEVCTL, FS_SYMLINK, FS_READLINK, FS_IOCTL2,
    FS_POWEROFF, FS_INIT = 255
};
enum { FS_QUEUE_STATUS = 1, FS_RESULT, FS_RESULT64 };
enum { FS_EBADF = -9, FS_EAGAIN = -11, FS_ENODEV = -19, FS_EINVAL = -22,
       FS_E2BIG = -7, FS_ERPC = -0x10001, FS_EVERSION = -0x10004 };
#define FS_SERVICE 0x80000001
#define FS_REPLY_CMD 0x80000011
#define FS_POWER_CMD 0x80000013
#define FS_RESERVED 0x10000000
#define FS_NOWAIT 0x8000
#define FS_NOCACHE 0x20000000
#define FS_IOP_FLAGS 0x7fffffff
enum { FS_FREE = -1, FS_PATH = 1024, FS_ARG = 1024, FS_VERSION_SIZE = 4 };

enum {
    FS_SEND_SIZE = 49 * CACHE_LINE, FS_REPLY_SIZE = 17 * CACHE_LINE
};

/* Request fields and names from the filestub.c type records. */
typedef struct {
    int i_fd;
    u_int i_flag;
    int i_errno;
    void *i_private;
} _sceFsIob;

typedef struct {
    scePowerOffHandlerFunc sceFsPoffCbfunc;
    void *sceFsPoffCbdata;
} _sceFsPoffData;

typedef struct {
    int ee_semid;
    u_int ee_retadr, ee_retsiz;
    int flag;
    u_int mode;
    char name[FS_PATH];
    int ee_fds;
} _sceFsOpenData;

typedef struct {
    int ee_semid;
    u_int ee_retadr, ee_retsiz;
    int fd, ee_fds;
} _sceFsCloseData;

typedef struct {
    int ee_semid;
    u_int ee_retadr, ee_retsiz;
    int fd, offset, how, ee_fds;
} _sceFsLseekData;

typedef struct {
    int ee_semid;
    u_int ee_retadr, ee_retsiz;
    int fd;
    long offset;
    int how, ee_fds;
} _sceFsLseek64Data;

typedef struct {
    int ee_semid;
    u_int ee_retadr, ee_retsiz;
    int fd;
    u_int addr;
    int size;
    u_int intr_addr;
    int ee_fds;
} _sceFsReadData;

typedef struct {
    int ee_semid;
    u_int ee_retadr, ee_retsiz;
    int fd;
    u_int addr;
    int size, psize;
    u_char pdata[DMA_ALIGN];
    int ee_fds;
} _sceFsWriteData;

typedef struct {
    int ee_semid;
    u_int ee_retadr, ee_retsiz;
    int fd, cmd;
    u_char arg[FS_ARG];
    void *ret_argadr;
    int ret_argsiz, arglen;
} _sceFsIoctlData;

typedef struct {
    int ee_semid;
    u_int ee_retadr, ee_retsiz;
    char name[FS_PATH];
} _sceFsNameData;

typedef struct {
    int ee_semid;
    u_int ee_retadr, ee_retsiz;
    int flag;
    char name[FS_PATH];
} _sceFsMkdirData;

typedef struct {
    int ee_semid;
    u_int ee_retadr, ee_retsiz;
    char path[FS_PATH], blkdevname[FS_PATH];
    u_char arg[FS_ARG];
    int arglen;
} _sceFsFormatData;

typedef struct {
    int ee_semid;
    u_int ee_retadr, ee_retsiz;
    void *addr;
} _sceFsAddrData;

typedef struct {
    int ee_semid;
    u_int ee_retadr, ee_retsiz;
    void *addr;
    u_char name[FS_PATH];
} _sceFsGStatData;

typedef struct {
    int ee_semid;
    u_int ee_retadr, ee_retsiz, cbit;
    struct sce_stat stat;
    u_char name[FS_PATH];
} _sceFsCStatData;

typedef struct {
    int ee_semid;
    u_int ee_retadr, ee_retsiz;
    char oldpath[FS_PATH], newpath[FS_PATH];
} _sceFsRenameData;

typedef struct {
    int ee_semid;
    u_int ee_retadr, ee_retsiz;
    int fd, flag;
    char path[FS_PATH];
} _sceFsSyncData;

typedef struct {
    int ee_semid;
    u_int ee_retadr, ee_retsiz;
    char fsdevname[FS_PATH], blkdevname[FS_PATH];
    u_char arg[FS_ARG];
    int flag, arglen;
} _sceFsMountData;

typedef struct {
    int ee_semid;
    u_int ee_retadr, ee_retsiz;
    char path[FS_PATH];
    u_char arg_buf[FS_ARG];
    int cmd, arglen;
    void *ret_argadr;
    int ret_arglen;
} _sceFsDevctlData;

typedef struct {
    int ee_semid;
    u_int ee_retadr, ee_retsiz;
    char existing[FS_PATH], new[FS_PATH];
} _sceFsSymlinkData;

typedef struct {
    int ee_semid;
    u_int ee_retadr, ee_retsiz, bufsize, bufaddr;
    char path[FS_PATH];
} _sceFsReadlinkData;

typedef struct {
    int psize, ssize;
    u_int paddr, saddr;
    u_char pdata[CACHE_LINE], sdata[CACHE_LINE];
} _sceFsReadIntrData;

typedef struct {
    int ee_semid;
    u_int ee_retmod, ee_retadr, ee_retsiz;
    int data_top[4];
} _sceFsIntrRcvData;

typedef struct {
    int ee_semid;
    u_int ee_retmod, ee_retadr, ee_retsiz;
    int ee_ret;
    u_int ee_dentadr;
    struct sce_dirent dent;
} _sceFsIntrRcvDirData;

typedef struct {
    int ee_semid;
    u_int ee_retmod, ee_retadr, ee_retsiz;
    int ee_ret;
    u_int ee_readladr, ee_readlsiz;
    char linkname[FS_PATH];
} _sceFsIntrRcvReadLData;

typedef struct {
    int ee_semid;
    u_int ee_retmod, ee_retadr, ee_retsiz;
    int ee_ret;
    u_int ret_argadr, ret_argsiz;
    u_char arg[FS_ARG];
} _sceFsIntrRcvIoctlData;

typedef struct {
    int ee_semid;
    u_int ee_retmod, ee_retadr, ee_retsiz;
    int ee_ret;
    u_int ret_argadr, ret_argsiz;
    u_char arg[FS_ARG];
} _sceFsIntrRcvDevctlData;

/* FsReply is our view of one command buffer (guess). The three control replies share a layout. */
typedef union {
    _sceFsIntrRcvData header;
    _sceFsIntrRcvDirData dir;
    _sceFsIntrRcvReadLData link;
    _sceFsIntrRcvIoctlData ioctl;
    _sceFsIntrRcvDevctlData devctl;
    struct {
        int ee_semid;
        u_int ee_retmod, ee_retadr, ee_retsiz;
        int ee_ret;
        u_int addr;
        struct sce_stat record;
    } stat;
    struct {
        int ee_semid;
        u_int ee_retmod, ee_retadr, ee_retsiz;
        int ee_ret;
        _sceFsReadIntrData edges;
    } read;
    u_char bytes[FS_REPLY_SIZE];
} FsReply;
#endif
