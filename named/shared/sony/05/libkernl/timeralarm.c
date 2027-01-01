#include "timer.h"

#define ALARM_COUNT 64
#define ALARM_ALIGN_BITS 4
#define ALARM_KEY_BITS (ID_POINTER_SHIFT + ALARM_ALIGN_BITS)
#define ALARM_KEY_MASK ((1 << ALARM_KEY_BITS) - 1)
#define ALARM_GENERATION (ALARM_KEY_MASK & ~ID_LIVE_BIT)
/* Bits 1..7 come from the counter generation. Bit 0 marks a live ID. */
#define ALARM_ID(p, id) (((u_int)(p) << ID_POINTER_SHIFT) | ((id) & ALARM_GENERATION) | ID_LIVE_BIT)
#define ALARM_PTR(id) ((ALARM *)(((u_int)(id) >> ALARM_KEY_BITS) << ALARM_ALIGN_BITS))
#define BAD_ALARM(id, p) ((id) < 0 || (((id) ^ (p)->counterid) & ALARM_KEY_MASK))

static ALARM g_AlarmBuf[ALARM_COUNT] __attribute__((aligned(1 << ALARM_ALIGN_BITS)));
static ALARM *g_pFreeAlarm;

/* Chain the alarm records into a free list. */
int _InitAlarm(void)
{
    int i;
    g_pFreeAlarm = g_AlarmBuf;
    for (i = ALARM_COUNT - 1; i >= 0; i--)
        g_AlarmBuf[i].pNext = &g_AlarmBuf[i + 1];
    g_AlarmBuf[ALARM_COUNT - 1].pNext = 0;
    return 0;
}

/* Recycle a completed or unallocated alarm. */
static __inline__ void recycle(ALARM *pAlarm)
{
    ALARM *pNext = g_pFreeAlarm;
    g_pFreeAlarm = pAlarm;
    pAlarm->pNext = pNext;
    pAlarm->counterid = 0;
}

/* Take the first free alarm record, if any. */
static __inline__ ALARM *takeAlarm(void)
{
    ALARM *pAlarm = g_pFreeAlarm;
    if (pAlarm)
        g_pFreeAlarm = pAlarm->pNext;
    return pAlarm;
}

/* Forward a timer event with an alarm ID. Zero requests release of both records. */
static u_long AlarmHandler(int counterid, u_long ulSchedule, u_long ulActual,
                           void *arg, void *addr)
{
    ALARM *pAlarm = arg;
    u_long ulNext = pAlarm->cbHandler(ALARM_ID(pAlarm, counterid), ulSchedule,
                                     ulActual, pAlarm->arg, addr);
    if (ulNext)
        return ulNext;
    recycle(pAlarm);
    return TIMER_RELEASE;
}

/* Allocate and start an alarm with interrupts masked. */
int SetTimerAlarm(u_long ulClock, TimerCallback cbHandler, void *arg)
{
    int intr;
    int counterid;
    ALARM *pAlarm;

    if (!cbHandler)
        return TIMER_BAD_ARG;
    intr = DIntr();
    pAlarm = takeAlarm();
    if (!pAlarm) {
        if (intr)
            EIntr();
        return TIMER_NO_FREE;
    }
    counterid = AllocTimerCounter();
    if (counterid < 0) {
        recycle(pAlarm);
        if (intr)
            EIntr();
        return counterid;
    }
    pAlarm->cbHandler = cbHandler;
    pAlarm->arg = arg;
    pAlarm->counterid = counterid;
    SetTimerHandler(counterid, ulClock, AlarmHandler, pAlarm);
    StartTimerCounter(counterid);
    if (intr)
        EIntr();
    return ALARM_ID(pAlarm, counterid);
}

/* Allocate and start an alarm from interrupt context. */
int iSetTimerAlarm(u_long ulClock, TimerCallback cbHandler, void *arg)
{
    int counterid;
    ALARM *pAlarm;

    if (!cbHandler)
        return TIMER_BAD_ARG;
    pAlarm = takeAlarm();
    if (!pAlarm)
        return TIMER_NO_FREE;
    counterid = iAllocTimerCounter();
    if (counterid < 0) {
        recycle(pAlarm);
        return counterid;
    }
    pAlarm->cbHandler = cbHandler;
    pAlarm->arg = arg;
    pAlarm->counterid = counterid;
    iSetTimerHandler(counterid, ulClock, AlarmHandler, pAlarm);
    iStartTimerCounter(counterid);
    return ALARM_ID(pAlarm, counterid);
}

/* Cancel the counter and return its alarm record to the free list. */
int ReleaseTimerAlarm(int id)
{
    ALARM *pAlarm = ALARM_PTR(id);
    int intr = DIntr();

    if (BAD_ALARM(id, pAlarm)) {
        if (intr)
            EIntr();
        return TIMER_BAD_ID;
    }
    FreeTimerCounter(pAlarm->counterid);
    recycle(pAlarm);
    if (intr)
        EIntr();
    return 0;
}

/* From interrupt context recycle the alarm only if the counter was released. */
int iReleaseTimerAlarm(int id)
{
    ALARM *pAlarm = ALARM_PTR(id);
    int res;

    if (BAD_ALARM(id, pAlarm))
        return TIMER_BAD_ID;
    res = iFreeTimerCounter(pAlarm->counterid);
    if (!res)
        recycle(pAlarm);
    return res;
}
