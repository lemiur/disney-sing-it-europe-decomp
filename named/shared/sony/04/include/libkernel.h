/* Kernel entry points used in this range. */
#ifndef LIBKERNEL_H
#define LIBKERNEL_H
#include "ee_types.h"
void scePrintf(const char *format, ...);
void kprintf(const char *format, ...);
void kputs(const char *);
/* The syscall stub leaves v0 intact. Its integer return is a guess. */
int GsPutIMR(int);
int DisableIntc(int);
int RemoveIntcHandler(int, int);
void SetGsCrt(int, int, int);
int SignalSema(int);
#endif
