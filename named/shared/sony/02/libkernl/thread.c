/* thread.c (.mdebug 119). Deferred thread operations and timer waits. */
#include "thread.h"

static int topId = 0;
static int topSema;
static struct rqueue topArg;

/* Run queued thread operations at priority zero. */
static void topThread(void *arg)
{
    struct rqueue *r = arg;
    int idx;

    for (;;) {
        WaitSema(topSema);
        r->top &= TOP_CAPACITY - 1;
        idx = r->top++;
        switch (r->que[idx].type) {
        case TOP_WAKE:
            WakeupThread(r->que[idx].id);
            break;
        case TOP_ROTATE:
            RotateThreadReadyQueue(r->que[idx].id);
            break;
        case TOP_SUSPEND:
            SuspendThread(r->que[idx].id);
            break;
        default:
            kprintf("## internel error in libkernl.a!\n");
            break;
        }
    }
}

/* Launch the worker and place the calling thread at priority one. */
int InitThread(void)
{
    static char stack[TOP_STACK_SIZE] __attribute__((aligned(16)));
    struct ThreadParam tp;
    struct SemaParam sp;
    if (topId > 0) {
        return -1;
    }
    sp.initCount = 0;
    sp.maxCount = THREAD_LIMIT - 1;
    if ((topSema = CreateSema(&sp)) < 0) {
        return -1;
    }
    tp.entry = topThread;
    tp.stack = stack;
    tp.stackSize = sizeof(stack);
    tp.gpReg = _gp;
    tp.initPriority = 0;
    if ((topId = CreateThread(&tp)) < 0) {
        DeleteSema(topSema);
        return -1;
    }
    topArg.top = topArg.btm = 0;
    StartThread(topId, &topArg);
    ChangeThreadPriority(GetThreadId(), 1);
    return topId;
}

/* Wake a thread, deferring the interrupted thread via the ID syscall in assembly. */
int iWakeupThread(int tid)
{
    int idx;
    int val;
    CURRENT_ID(val);
    if (val != tid) {
        return _iWakeupThread(tid);
    }
    if ((u_int)tid >= THREAD_LIMIT || !topId) {
        return -1;
    }
    topArg.btm &= TOP_CAPACITY - 1;
    idx = topArg.btm++;
    topArg.que[idx].type = TOP_WAKE;
    topArg.que[idx].id = tid;
    iSignalSema(topSema);
    return tid;
}

/* Queue a rotation of the ready list for a priority. */
int iRotateThreadReadyQueue(int prio)
{
    int idx;
    if ((u_int)prio >= PRIORITY_LIMIT || !topId) {
        return -1;
    }
    topArg.btm &= TOP_CAPACITY - 1;
    idx = topArg.btm++;
    topArg.que[idx].type = TOP_ROTATE;
    topArg.que[idx].id = prio;
    iSignalSema(topSema);
    return prio;
}

/* Suspend a thread, deferring the interrupted thread via the ID syscall in assembly. */
int iSuspendThread(int tid)
{
    int idx;
    int val;
    CURRENT_ID(val);
    if (val != tid) {
        return _iSuspendThread(tid);
    }
    if ((u_int)tid >= THREAD_LIMIT || !topId) {
        return -1;
    }
    topArg.btm &= TOP_CAPACITY - 1;
    idx = topArg.btm++;
    topArg.que[idx].type = TOP_SUSPEND;
    topArg.que[idx].id = tid;
    iSignalSema(topSema);
    return tid;
}

static u_long _DelayThreadHandler(int id, u_long ulSchedule, u_long ulActual,
                                  void *arg, void *addr);

/* Read COP0 Status in assembly, then sleep on a semaphore until the alarm. */
int DelayThread(u_int uiUsec)
{
    struct SemaParam sp;
    int status, mask, sid, aid;

    /* COP0 assembly. Use a scratch register for the 17-bit EIE mask. */
    __asm__("mfc0 %0, $12\n\tli %1, %2\n\tand %0, %0, %1"
            : "=&r"(status), "=r"(mask) : "i"(STATUS_EIE) : "memory");
    if (!status) {
        return DELAY_NO_INTERRUPTS;
    }
    sp.maxCount = 1;
    sp.initCount = 0;
    sp.option = (u_int)"DelayThread";
    sid = CreateSema(&sp);
    if (sid < 0) {
        return DELAY_NO_SEMAPHORE;
    }
    aid = SetTimerAlarm(TimerUSec2BusClock(0, uiUsec), _DelayThreadHandler, (void *)sid);
    if (aid < 0) {
        DeleteSema(sid);
        return aid;
    }
    WaitSema(sid);
    DeleteSema(sid);
    return 0;
}

/* Alarm interrupt handler. Signal the waiter and re-enable interrupts in assembly. */
static u_long _DelayThreadHandler(int id, u_long ulSchedule, u_long ulActual,
                                  void *arg, void *addr)
{
    iSignalSema((int)arg);
    __asm__("sync\n\tei");
    return 0;
}
