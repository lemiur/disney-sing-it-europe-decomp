#ifndef CDVD_H
#define CDVD_H
#include "sif.h"
#include "kernel.h"

/* Public types from the game. */
typedef void (*CdlCB)();
typedef struct {
    u_char trycount, spindlctrl, datapattern, pad;
} sceCdRMode;

typedef struct {
    u_int lsn, size;
    char name[16];
    u_char date[8];
    u_int flag;
} sceCdlFILE;

typedef struct {
    u_int bufmax, bankmax, iop_bufaddr;
} sceCdStmInit;

/* Packet names ours. The stream RPC consumes five words. */
typedef struct {
    u_int lbn, sectors, buffer, command;
    sceCdRMode mode;
} CdStreamRequest;

enum {
    ST_START = 1, ST_READ, ST_STOP, ST_SEEK, ST_INIT,
    ST_STAT, ST_PAUSE, ST_RESUME, ST_SEEKF
};
#define ST_COUNT_MASK 0xffff
#define ST_ERROR_SHIFT 16
#define CD_SECTOR_2328 2328
#define CD_SECTOR_2340 2340
enum { SCECdSecS2048, SCECdSecS2328, SCECdSecS2340 };
/* Mode names ours. The no-disc interpretation of mode 1 is a guess. */
enum { CD_INIT_NORMAL = 0, CD_INIT_NO_DISC = 1 };
enum { CD_INIT_OK = 0xff, CD_INIT_DEBUG = 0xfe, CD_VERSION_UNIT = 256, CD_MIN_VERSION = 2 };
/* Guess based on the two version comparisons in sceCdInit. */
#define CD_INIT_OLD_VERSION 2
#define CD_SECTOR_SIZE 2048
#define CD_STREAM_RETRY_US 600
#define CD_STREAM_COMMAND 15
#define CD_STREAM_RPC 9

/* Private request/reply names ours. DMA returns at most one cache line
 * at each unaligned end of a read. */
typedef struct {
    int headSize, tailSize;
    u_char *headDest, *tailDest;
    u_char head[64], tail[64];
} CdReadEdges;

typedef struct {
    u_int lbn, sectors;
    void *buffer;
    sceCdRMode mode;
    CdReadEdges *edges;
    u_int *position;
} CdReadRequest;

#define CD_SEARCH_PATH_SIZE 256
/* Name ours. The search RPC takes a file record and a bounded path. */
typedef struct {
    sceCdlFILE file;
    char path[CD_SEARCH_PATH_SIZE];
    sceCdlFILE *dest;
    int layer;
} CdSearchRequest;

/* Name ours. The first word is not consumed here. Field meanings are a guess. */
typedef struct {
    int result, version1, version2, status;
} CdInitReply;

enum {
    CD_SEARCH = 1, CD_READY = 2, CD_READ = 4,
    CD_NOT_READY = 6, CD_READY_QUERY = 8, CD_EXIT = 5
};
enum {
    CD_CB_READ = 1, CD_CB_NO_SIGNAL = 11, CD_CB_EXIT = -1,
    CD_NO_READY_CHECK = 1, CD_NO_BUFFER_FLUSH = 2,
    CD_POLL = 1, CD_RETRY_US = 4000, CD_BIND_WAIT = 0x100000,
    CD_READY_RETRIES = 16, CD_READY_RPC = 14, CD_READ_RPC = 1
};
enum {
    CD_SERVER_INIT = 0x80000592, CD_SERVER_S = 0x80000593,
    CD_SERVER_N = 0x80000595, CD_SERVER_SEARCH = 0x80000597,
    CD_SERVER_READY_OLD = 0x8000059a, CD_SERVER_READY = 0x8000059c,
    CD_POWER_OFF = 0x80000012
};
enum {
    CD_N_SEMA = 0x8001, CD_N_SEND, CD_N_RECV, CD_N_CLIENT,
    CD_S_SEMA = 0x8011, CD_S_SEND, CD_S_RECV, CD_S_CLIENT
};

extern int SCE_CD_debug;
extern int _sceCd_ncmd_semid;
extern sceSifClientData _sceCd_cd_ncmd;
extern u_int _sceCd_ncmdsdata[1024];
extern u_int _sceCd_ncmdrdata[24];
extern int _sceCd_scmd_semid, _sceCd_rcmd_semid;
extern int _sceCd_c_cb_sem, _sceCd_ee_read_mode;
extern int sceCdCbfunc_num, sceCdCbfunc_number;
extern u_int _sceCd_scmdsdata[258], _sceCd_scmdrdata[264], _sceCd_rcmdrdata[64];
extern sceSifClientData _sceCd_cd_scmd;
extern CdReadEdges _sceCd_rd_intr_data;
extern u_int _sceCd_Read_cur_pos[4];

int _sceCd_ncmd_prechk(int command);
int sceCdStream(u_int lbn, u_int sectors, u_int buffer, u_int command, sceCdRMode *mode);
int sceCdSync(int mode);
int sceCdSyncS(int mode);
int sceCdNcmdDiskReady(void);
void _sceCd_cd_read_intr(CdReadEdges *edges);

int sceCdInit(int mode);
int sceCdInitEeCB(int priority, void *stack, int size);
void *sceCdCallback(CdlCB function);
void *sceCdPOffCallback(CdlCB function, void *arg);
int sceCdDiskReady(int mode);
int sceCdDiskReady_old(int mode);
int sceCdRead(u_int lbn, u_int sectors, void *buf, sceCdRMode *mode);
int sceCdLayerSearchFile(sceCdlFILE *file, const char *name, int layer);
int sceCdSearchFile(sceCdlFILE *file, const char *name);
int sceCdStInit(u_int bufmax, u_int bankmax, u_int iop_bufaddr);
int sceCdStStart(u_int lbn, sceCdRMode *mode);
int sceCdStSeekF(u_int lbn);
int sceCdStSeek(u_int lbn);
int sceCdStStop(void);
int sceCdStRead(u_int sectors, u_int *buf, u_int mode, u_int *err);
int sceCdStPause(void);
int sceCdStResume(void);
int sceCdStStat(void);

#endif
