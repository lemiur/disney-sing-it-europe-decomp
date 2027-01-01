#ifndef SIFNOTIFY_H
#define SIFNOTIFY_H

/* sceSifRebootNotifyData from include/types.h and iopnotify.c STABS. */
typedef void (*sceSifRebootNotifyHandler)();
typedef struct {
    sceSifRebootNotifyHandler func;
    void *data;
    void *gp;
    void *reserve;
} sceSifRebootNotifyData;
#endif
