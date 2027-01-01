#ifndef STARTUP_H
#define STARTUP_H
#include "kernel.h"

/* Name ours for the anonymous SysEntry element in initsys.c. */
typedef struct {
    int num;
    void *func;
} SystemEntry;

#define SYS_COPY 90
#define SYS_SETUP 116
#define SYS_FIND 131
#define SYSTEM_TIMER 2
#define KERNEL_START ((u_int *)0x80000000)
#define KERNEL_END   ((u_int *)0x80080000)

#endif
