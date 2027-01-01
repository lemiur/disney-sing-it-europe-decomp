#ifndef LIBMC_H
#define LIBMC_H
#include "sif.h"

/* Public directory entry from the game's types.h. */
typedef struct {
    u_char Resv2, Sec, Min, Hour, Day, Month;
    unsigned short Year;
} sceMcStDateTime;
typedef struct {
    sceMcStDateTime _Create, _Modify;
    u_int FileSizeByte;
    unsigned short AttrFile, Reserve1;
    u_int Reserve2, PdaAplNo;
    u_char EntryName[32];
} sceMcTblGetDir;

enum { MC_RESULT_WORDS = CACHE_LINE / sizeof(int), MC_SEMA_WORD = 15 };
#define MC_SERVICE 0x80000400
#define MC_MIN_MCSERV 0x20a
#define MC_MIN_MCMAN 0x20e
enum { MC_INFO = 1, MC_OPEN, MC_CLOSE, MC_SEEK, MC_READ, MC_WRITE,
       MC_FLUSH = 10, MC_MKDIR, MC_CHDIR, MC_GETDIR, MC_SETINFO, MC_DELETE,
       MC_FORMAT, MC_UNFORMAT, MC_ENTSPACE, MC_RENAME, MC_PRIORITY, MC_SLOTS,
       MC_NEW_CARD = 53, MC_INIT = 254 };
enum { MC_UNBOUND = -100, MC_OLD_SERVER = -120, MC_OLD_MANAGER = -121,
       MC_BUSY = -200, MC_BAD_NAME = -210 };
enum { MC_PATH = 1024, MC_INLINE = 16, MC_CREATE_DIR = 64,
       MC_CHANGE_NAME = 16, MC_INFO_MASK = 7 };

/* Internal types and names are ours (guess). Reads and card info share a reply. */
typedef union {
    struct {
        int headSize, tailSize;
        u_char *headAddr, *tailAddr;
        u_char head[CACHE_LINE], tail[CACHE_LINE];
    } read;
    struct { int type, free, reserved[34], format; } info;
    u_char bytes[3 * CACHE_LINE];
} McExtra;
typedef struct {
    int fd, port, slot, size, offset;
    u_int mode;
    const void *buffer;
    McExtra *extra;
    u_char data[MC_INLINE];
} McRequest;
typedef struct {
    int port, slot;
    u_int mode;
    int maxent;
    void *table;
    char name[MC_PATH];
} McPathRequest;
int sceMcInit(void);
int sceMcEnd(void);
sceSifClientData *_lmcGetClientPtr(int **, int **);
int sceMcChangeThreadPriority(int);
int sceMcGetSlotMax(int);
int sceMcOpen(int, int, const char *, int);
int sceMcMkdir(int, int, const char *);
int sceMcClose(int);
int sceMcSeek(int, int, int);
int sceMcRead(int, void *, int);
int sceMcWrite(int, const void *, int);
int sceMcSync(int, int *, int *);
int sceMcGetInfo(int, int, int *, int *, int *);
int sceMcUdCheckNewCard(void);
int sceMcGetDir(int, int, const char *, u_int, int, sceMcTblGetDir *);
int sceMcChdir(int, int, const char *, char *);
int sceMcFormat(int, int);
int sceMcDelete(int, int, const char *);
int sceMcFlush(int);
int sceMcSetFileInfo(int, int, const char *, const sceMcTblGetDir *, int);
int sceMcRename(int, int, const char *, const char *);
int sceMcUnformat(int, int);
int sceMcGetEntSpace(int, int, const char *);
#endif
