#ifndef LIBFILE_H
#define LIBFILE_H
#include "sif.h"

/* Filesystem records from filestub.c. The typedef names are ours. */
typedef struct sce_stat {
    u_int st_mode, st_attr, st_size;
    u_char st_ctime[8], st_atime[8], st_mtime[8];
    u_int st_hisize, st_private[6];
} sceIoStat;
typedef struct sce_dirent {
    sceIoStat d_stat;
    char d_name[256];
    void *d_private;
} sceIoDirent;
typedef void (*scePowerOffHandlerFunc)(void *);

int sceFsInit(void);
int sceFsReset(void);
int *scePowerOffHandler(scePowerOffHandlerFunc, void *);
int sceOpen(const char *, int, ...);
int sceClose(int);
int sceLseek(int, int, int);
int sceRead(int, void *, int);
int sceWrite(int, const void *, int);
int sceIoctl(int, int, void *);
int sceIoctl2(int, int, const void *, u_int, void *, u_int);
int sceRemove(const char *);
int sceMkdir(const char *, int);
int sceRmdir(const char *);
int sceFormat(const char *, const char *, const void *, int);
int sceAddDrv(void *);
int sceDelDrv(const char *);
int sceDopen(const char *);
int sceDclose(int);
int sceDread(int, sceIoDirent *);
int sceGetstat(const char *, sceIoStat *);
int sceChstat(const char *, const sceIoStat *, int);
int sceRename(const char *, const char *);
int sceChdir(const char *);
int sceSync(const char *, int);
int sceMount(const char *, const char *, int, const void *, int);
int sceUmount(const char *);
long sceLseek64(int, long, int);
int sceDevctl(const char *, int, const void *, u_int, void *, u_int);
int sceSymlink(const char *, const char *);
int sceReadlink(const char *, char *, u_int);

/* The descriptor and asynchronous queue capacities agree. Name ours. */
enum { FS_MAX = 32 };
extern int _sceFs_q[FS_MAX];
extern char __ps2_klibinfo__[LIB_INFO_SIZE];
#endif
