#ifndef KERNEL_H
#define KERNEL_H
#include "ee.h"

#define STATUS_IE  1
#define STATUS_EIE 0x10000
/* EE assembly. Read COP0 Status before testing IE or EIE. */
#define READ_STATUS(status) \
    __asm__(".set noreorder\n\tmfc0 %0, $12\n\t.set reorder" \
            : "=r"(status) : : "memory")
/* Read COP0 Status and load the EIE mask while the transfer completes. */
#define READ_EIE(enabled) \
    ({ u_int mask; \
       __asm__("mfc0 %0, $12\n\tli %1, %2" \
               : "=r"(enabled), "=r"(mask) : "i"(STATUS_EIE) : "memory"); \
       (enabled) &= mask; })
#define SYNC() __asm__("sync")

int QueryIntrContext(void);
int DisableIntc(int channel);
int EnableIntc(int channel);
int DisableDmac(int channel);
int EnableDmac(int channel);
int iEnableIntc(int channel);
int iDisableIntc(int channel);
int iEnableDmac(int channel);
int iDisableDmac(int channel);
int DIntr(void);
int EIntr(void);
int _DisableIntc(int channel);
int _EnableIntc(int channel);
int _DisableDmac(int channel);
int _EnableDmac(int channel);
int _iEnableIntc(int channel);
int _iDisableIntc(int channel);
int _iEnableDmac(int channel);
int _iDisableDmac(int channel);

/* Thread and semaphore parameters from the game. */
struct ThreadParam {
    int status;
    void (*entry)();
    void *stack;
    int stackSize;
    void *gpReg;
    int initPriority;
    int currentPriority;
    u_int attr, option;
    int waitType, waitId, wakeupCount;
};

struct SemaParam {
    int currentCount, maxCount, initCount, numWaitThreads;
    u_int attr, option;
};

extern char _gp[];
int CreateSema(struct SemaParam *param);
int DeleteSema(int id);
int SignalSema(int id);
int iSignalSema(int id);
int WaitSema(int id);
int PollSema(int id);
int CreateThread(struct ThreadParam *param);
int StartThread(int id, void *arg);
void ExitDeleteThread(void);
int DeleteThread(int id);
int TerminateThread(int id);
int GetThreadId(void);
int ReferThreadStatus(int id, struct ThreadParam *status);
int ChangeThreadPriority(int id, int priority);
int WakeupThread(int id);
int RotateThreadReadyQueue(int priority);
int SuspendThread(int id);
int iRotateThreadReadyQueue(int priority);
int iSuspendThread(int id);
int iWakeupThread(int id);
int DelayThread(u_int usec);
int kprintf(const char *format, ...);
void scePrintf(const char *format, ...);

extern int __sce_sema_id, __sce_eh_sema_id;

int InitThread(void);
void InitAlarm(void);
void InitTimer(int timer);
void StartTimerSystemTime(void);
void InitExecPS2(void);
void InitTLBFunctions(void);
void sceSifInitRebootNotify(void);

#endif
