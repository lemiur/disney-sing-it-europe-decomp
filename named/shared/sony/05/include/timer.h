#ifndef EE_TIMER_H
#define EE_TIMER_H
#include "kernel.h"

#define TIMER_BUSY       0x80000010
#define TIMER_BAD_ARG    0x80000016
#define TIMER_BAD_STATE  0x80008001
#define TIMER_BAD_ID     0x80008002
#define TIMER_NO_FREE    0x80008005
#define TIMER_NO_HANDLER 0x80009021
#define TIMER_RELEASE    ((u_long)-1)

/* Packing a pool address into an ID shifts it left by four. The pointer
   alignment determines how many more low bits the generation key can use. */
#define ID_POINTER_SHIFT 4
#define ID_LIVE_BIT 1

/* TimerCallback is our name for the callback type in the debug records. */
typedef u_long (*TimerCallback)(int id, u_long schedule, u_long actual,
                                void *arg, void *addr);
typedef struct ALARM {
    struct ALARM *pNext;
    int counterid;
    TimerCallback cbHandler;
    void *arg;
} ALARM;

typedef struct COUNTER {
    struct COUNTER *pNext, *pPrev;
    u_int uiKey, uiMode;
    u_long ulBaseTime, ulBaseCount, ulSchedule;
    TimerCallback cbHandler;
    void *gp_value, *arg;
    u_int pad[3];
} COUNTER;

/* Our name for the anonymous g_Timer structure in timer.c. */
typedef struct {
    u_long ulHighCount;
    int hid;
    u_int uniqkey, uiUsedCounters;
    COUNTER *pFree, *pAlarm;
    int cbcounterid;
} TimerState;

int _InitAlarm(void);
u_long iGetTimerSystemTime(void);
int AllocTimerCounter(void);
int iAllocTimerCounter(void);
int FreeTimerCounter(int id);
int iFreeTimerCounter(int id);
int StartTimerCounter(int id);
int iStartTimerCounter(int id);
int SetTimerHandler(int id, u_long ulSchedule, TimerCallback cbHandler, void *arg);
int iSetTimerHandler(int id, u_long ulSchedule, TimerCallback cbHandler, void *arg);
int AddIntcHandler2(int cause, int (*handler)(int, void *, void *), int next, void *arg);
int RemoveIntcHandler(int cause, int hid);
int EnableIntc(int cause);
int DisableIntc(int cause);
void *memset(void *dst, int c, unsigned int size);
#endif
