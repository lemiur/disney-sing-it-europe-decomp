#ifndef EE_STAT_H
#define EE_STAT_H

/* Newlib layout recorded in glue.c's debug types. */
struct stat {
    short st_dev;
    unsigned short st_ino;
    unsigned int st_mode;
    unsigned short st_nlink, st_uid, st_gid;
    short st_rdev;
    long st_size;
    long st_atime, st_spare1;
    long st_mtime, st_spare2;
    long st_ctime, st_spare3;
    long st_blksize, st_blocks, st_spare4[2];
};

#define S_IFCHR 0020000
#define EIO 5
#define ENOMEM 12
int *__errno(void);
#define errno (*__errno())

#endif
