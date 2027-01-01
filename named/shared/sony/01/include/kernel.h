/* Header name is ours. Kernel interfaces from the game's types.h and library.h. */
#ifndef EE_KERNEL_H
#define EE_KERNEL_H

#include "ee_types.h"

struct ThreadParam {
    int status;
    void (*entry)();
    void *stack;
    int stackSize;
    void *gpReg;
    int initPriority;
    int currentPriority;
    u_int attr;
    u_int option;
    int waitType;
    int waitId;
    int wakeupCount;
};

struct SemaParam {
    int currentCount;
    int maxCount;
    int initCount;
    int numWaitThreads;
    u_int attr;
    u_int option;
};

typedef struct {
    u_int data;
    u_int addr;
    u_int size;
    u_int mode;
} sceSifDmaData;

extern char __ps2_klibinfo__[16];

int AddIntcHandler(int cause, int (*handler)(), int next);
int RemoveIntcHandler(int cause, int id);
int AddDmacHandler(int channel, int (*handler)(), int next);
int RemoveDmacHandler(int channel, int id);

int CreateThread(struct ThreadParam *param);
int DeleteThread(int id);
int StartThread(int id, void *arg);
int TerminateThread(int id);
int ChangeThreadPriority(int id, int priority);
int RotateThreadReadyQueue(int priority);
int GetThreadId(void);
int SleepThread(void);
int WakeupThread(int id);
int SuspendThread(int id);
int ResumeThread(int id);

int CreateSema(struct SemaParam *param);
int DeleteSema(int id);
int SignalSema(int id);
int WaitSema(int id);

void FlushCache(int operation);
int sceSifDmaStat(u_int id);
u_int sceSifSetDma(sceSifDmaData *data, int n);

#endif
