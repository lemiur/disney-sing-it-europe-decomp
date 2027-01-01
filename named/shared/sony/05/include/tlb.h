#ifndef EE_TLB_H
#define EE_TLB_H

#include "kernel.h"

struct TLBEntry {
    u_int pageMask, entryHi, entryLo0, entryLo1;
};

struct TLB {
    int numKernel, numFix, numUnfix, wired;
    struct TLBEntry *kernelTLB, *fixTLB, *unfixTLB;
};

void _kTLBException(void);
void _kDebugException(void);
void _kExitTLBHandler(void);
void SetVTLBRefillHandler(int i, void (*h)(void));
void SetVCommonHandler(int i, void (*h)(void));
int GetMemorySize(void);
int _InitTLB(void);
int kprintf(const char *format, ...);

int PutTLBEntry(u_int mask, u_int hi, u_int lo0, u_int lo1);
int iPutTLBEntry(u_int mask, u_int hi, u_int lo0, u_int lo1);
int _SetTLBEntry(int index, u_int mask, u_int hi, u_int lo0, u_int lo1);
int SetTLBEntry(int index, u_int mask, u_int hi, u_int lo0, u_int lo1);
int iSetTLBEntry(int index, u_int mask, u_int hi, u_int lo0, u_int lo1);
int GetTLBEntry(int index, u_int *mask, u_int *hi, u_int *lo0, u_int *lo1);
int iGetTLBEntry(int index, u_int *mask, u_int *hi, u_int *lo0, u_int *lo1);
int ProbeTLBEntry(u_int hi, u_int *mask, u_int *lo0, u_int *lo1);
int iProbeTLBEntry(u_int hi, u_int *mask, u_int *lo0, u_int *lo1);
int ExpandScratchPad(u_int page);

#endif
