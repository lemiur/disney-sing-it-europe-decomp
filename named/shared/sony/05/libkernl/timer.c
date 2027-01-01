#include "timer.h"

#define T2_COUNT (*(u_int *)0x10001000)
#define T2_MODE  (*(u_int *)0x10001010)
#define KSEG1_T2_COUNT ((u_int *)0xb0001000)
#define KSEG1_T2_MODE  ((u_int *)0xb0001010)
#define KSEG1_T2_COMP  ((u_int *)0xb0001020)
#define INTC_TIM2 11
#define CLKS 0x03
#define CUE  0x80
#define OVFE 0x200
#define EQUF 0x400
#define OVFF 0x800
#define MAX_COUNT 0xffff
#define COUNTER_COUNT 128
#define COUNTER_RUNNING 1
#define COUNTER_ALARM 2
#define COUNTER_ALIGN_BITS 6
#define COUNTER_KEY_BITS (ID_POINTER_SHIFT + COUNTER_ALIGN_BITS)
#define COUNTER_KEY ((1 << COUNTER_KEY_BITS) - 1)
#define GENERATION_BITS (COUNTER_KEY & ~ID_LIVE_BIT)
#define COUNTER_ID(p) (((u_int)(p) << ID_POINTER_SHIFT) | (p)->uiKey)
#define COUNTER_PTR(id) ((COUNTER *)(((u_int)(id) >> COUNTER_KEY_BITS) << COUNTER_ALIGN_BITS))
#define INVALID_ID(id, p) ((id) < 0 || ((id) & COUNTER_KEY) != (p)->uiKey)
#define ALARM_TIME(p) ((p)->ulSchedule + (p)->ulBaseTime - (p)->ulBaseCount)
#define BUS_CLOCK 147456000UL
#define USEC_PER_SEC 1000000UL
#define MIN_COMPARE (BUS_CLOCK / 5000)
#define MIN_INTERVAL (BUS_CLOCK / 10000)

static int cbTimerHandler(int ca, void *arg, void *addr);
static void SetNextComp(u_long ulNowTime);

/* Original privileged EE assembly. Save EIE, wait for DI to take effect,
   then use ERL and ErrorEPC to return after the uncached timer write. */
void SetT2(unsigned int *addr, unsigned int t)
{
    __asm__(
        ".set push\n\t.set noreorder\n\t"
        "mfc0 $3,$12\n\t"
        "lui $2,1\n\t"
        "and $3,$3,$2\n\t"
        "beqz $3,2f\n\t"
        "lui $6,1\n\t"
        ".align 3\n"
        "1:\tdi\n\t"
        "sync.p\n\t"
        "mfc0 $2,$12\n\t"
        "and $2,$2,$6\n\t"
        "nop\n\tnop\n\tnop\n\t"
        "bnez $2,1b\n\tnop\n"
        "2:\tmfc0 $2,$12\n\t"
        "sync.p\n\t"
        "ori $2,$2,6\n\t"       /* set ERL and EXL */
        "xori $2,$2,2\n\t"      /* clear EXL */
        "or $2,$2,$3\n\t"
        "mtc0 $2,$12\n\t"
        "sync.p\n\t"
        "sw %1,0(%0)\n\t"
        "mtc0 $31,$30\n\t"
        "sync.p\n\t"
        "eret\n\t.set pop" :: "r"(addr), "r"(t) : "$2", "$3", "$6", "memory");
}

/* Set timer 2's low count. */
void SetT2_COUNT(unsigned int t)
{
    SetT2(KSEG1_T2_COUNT, t);
}

/* Change the timer mode and acknowledge selected flags. */
void SetT2_MODE(unsigned int t)
{
    SetT2(KSEG1_T2_MODE, t);
}

/* Set the next hardware compare value. */
void SetT2_COMP(unsigned int t)
{
    SetT2(KSEG1_T2_COMP, t);
}

static COUNTER g_CounterBuf[COUNTER_COUNT] __attribute__((aligned(1 << COUNTER_ALIGN_BITS)));
static TimerState g_Timer = {0, -1, 1, 0, 0, 0, -1};

/* Read the EE timer 2 mode in assembly before a read-modify-write operation. */
static __inline__ u_int readT2Mode(void)
{
    u_int mode;
    __asm__("lw %0,0(%1)" : "=r"(mode) : "r"(&T2_MODE), "m"(T2_MODE) : "memory");
    return mode;
}

/* Initialize the pools, install the handler and read timer 2 mode via EE assembly. */
int InitTimer(u_int uiMode)
{
    int hid, intr, i;
    u_int mode;

    if (g_Timer.hid >= 0)
        return TIMER_BAD_STATE;
    g_Timer.ulHighCount = 0;
    g_Timer.uiUsedCounters = 0;
    memset(g_CounterBuf, 0, sizeof(g_CounterBuf));
    g_Timer.pFree = g_CounterBuf;
    for (i = COUNTER_COUNT - 1; i >= 0; i--)
        g_CounterBuf[i].pNext = &g_CounterBuf[i + 1];
    g_CounterBuf[COUNTER_COUNT - 1].pNext = 0;
    _InitAlarm();
    hid = AddIntcHandler2(INTC_TIM2, cbTimerHandler, 0, 0);
    if (hid < 0)
        return TIMER_NO_HANDLER;
    g_Timer.hid = hid;
    intr = DIntr();
    mode = readEEReg(&T2_MODE);
    mode = (mode & ~CLKS) | uiMode;
    mode |= T_MODE_CMPE | OVFE;
    if (!(mode & CUE)) {
        mode |= CUE | EQUF | OVFF;
        SetT2_COUNT(0);
        SetT2_COMP(MAX_COUNT);
    }
    SetT2_MODE(mode);
    EnableIntc(INTC_TIM2);
    if (intr)
        EIntr();
    return 0;
}

/* Shut down the timer when unused. Reset software state even if removal fails. */
int EndTimer(void)
{
    int intr;
    if (g_Timer.hid < 0)
        return TIMER_BAD_STATE;
    if (g_Timer.uiUsedCounters)
        return TIMER_BUSY;
    intr = DIntr();
    if (!RemoveIntcHandler(INTC_TIM2, g_Timer.hid)) {
        DisableIntc(INTC_TIM2);
        SetT2_MODE(EQUF | OVFF);
        SetT2_COUNT(0);
    }
    g_Timer.ulHighCount = 0;
    g_Timer.hid = -1;
    if (intr)
        EIntr();
    return 0;
}

/* Read the clock selection bits from the EE timer mode register in assembly. */
int GetTimerPreScaleFactor(void)
{
    if (g_Timer.hid < 0)
        return TIMER_BAD_STATE;
    return readEEReg(&T2_MODE) & CLKS;
}

/* Read EE mode in assembly, start the clock and rearm the first alarm. */
int StartTimerSystemTime(void)
{
    int intr = DIntr();
    u_int mode = readT2Mode();
    if (mode & CUE) {
        if (intr)
            EIntr();
        return 1;
    }
    SetT2_MODE((mode & ~(EQUF | OVFF)) | CUE);
    SetNextComp(iGetTimerSystemTime());
    if (intr)
        EIntr();
    return 0;
}

/* Read EE mode in assembly to stop counting without clearing pending flags. */
int StopTimerSystemTime(void)
{
    int intr = DIntr();
    u_int mode = readT2Mode();
    if (!(mode & CUE)) {
        if (intr)
            EIntr();
        return 0;
    }
    SetT2_MODE(mode & ~(EQUF | OVFF | CUE));
    if (intr)
        EIntr();
    return 1;
}

/* Convert a bus-clock value into timer 2 ticks for the current prescaler. */
static __inline__ u_int busClockToTimer(u_long ulClock, u_int uiPrescale)
{
    return ulClock >> (uiPrescale * 4);
}

/* Combine adjacent deadlines less than 200 microseconds apart.
   Sample EE timer 2 mode and count registers in assembly to set T2_COMP. */
static void SetNextComp(u_long ulNowTime)
{
    u_long ulDeadline, ulNextDeadline;
    long lDiff;
    u_int uiMode, uiPrescale;
    COUNTER *pCounter = g_Timer.pAlarm;

    if (g_Timer.cbcounterid >= 0)
        return;
    uiMode = readEEReg(&T2_MODE);
    if (!pCounter) {
        SetT2_COMP(0);
        SetT2_MODE(uiMode & ~OVFF);
        return;
    }
    ulDeadline = ALARM_TIME(pCounter);
    for (pCounter = pCounter->pNext; pCounter; pCounter = pCounter->pNext) {
        ulNextDeadline = ALARM_TIME(pCounter);
        if (ulNextDeadline < ulDeadline + MIN_COMPARE)
            ulDeadline = ulNextDeadline;
        else
            break;
    }
    uiPrescale = uiMode & CLKS;
    lDiff = ulDeadline - ulNowTime;
    if (lDiff < (long)MIN_COMPARE) {
        SetT2_COMP(readEEReg(&T2_COUNT) + busClockToTimer(MIN_COMPARE, uiPrescale));
        SetT2_MODE(uiMode & ~OVFF);
        return;
    }
    SetT2_MODE(uiMode & ~OVFF);
    SetT2_COMP(busClockToTimer(ulDeadline, uiPrescale));
}

/* Insert after all alarms with earlier or equal absolute deadlines. */
static void InsertAlarm(COUNTER *pCounter)
{
    COUNTER *pp = 0, *pn = g_Timer.pAlarm;
    u_long ulAbsCompare = ALARM_TIME(pCounter);
    u_long ulTarget;

    while (pn) {
        ulTarget = ALARM_TIME(pn);
        if (ulAbsCompare < ulTarget)
            break;
        pp = pn;
        pn = pn->pNext;
    }
    pCounter->pPrev = pp;
    pCounter->pNext = pn;
    if (pn)
        pn->pPrev = pCounter;
    if (pp)
        pp->pNext = pCounter;
    else
        g_Timer.pAlarm = pCounter;
}

/* Unlink a scheduled counter and return the next one for dispatch. */
static COUNTER *UnlinkAlarm(COUNTER *pCounter)
{
    COUNTER *pNext = pCounter->pNext;
    if (pCounter->pPrev)
        pCounter->pPrev->pNext = pNext;
    else
        g_Timer.pAlarm = pNext;
    if (pNext)
        pNext->pPrev = pCounter->pPrev;
    pCounter->pPrev = 0;
    return pNext;
}

/* Sample timer 2 inside the interrupt handler using EE assembly register loads,
   folding any pending overflow into the high counter and resampling the low word. */
static __inline__ u_long readIrqTime(void)
{
    u_int low = readEEReg(&T2_COUNT);
    u_int mode = readEEReg(&T2_MODE);
    if (mode & OVFF) {
        g_Timer.ulHighCount++;
        SetT2_MODE(mode & ~EQUF);
        low = T2_COUNT;
    }
    return ((g_Timer.ulHighCount << 16) | low) << ((mode & CLKS) * 4);
}

/* Dispatch due alarms, using the saved EE global pointer for each callback.
   The original interrupt epilogue synchronizes stores before EI. */
static int cbTimerHandler(int ca, void *arg, void *addr)
{
    u_long ulAbsTime;
    u_int mode = readEEReg(&T2_MODE);
    COUNTER *pCounter;

    if (mode & EQUF) {
        pCounter = g_Timer.pAlarm;
        while (pCounter) {
            u_long ulTargetCompare = ALARM_TIME(pCounter);
            u_long ulTargetTime, ulNext;
            COUNTER *pNext;

            ulAbsTime = readIrqTime();
            if (ulAbsTime < ulTargetCompare)
                break;
            pNext = UnlinkAlarm(pCounter);
            ulTargetTime = ulAbsTime + pCounter->ulBaseCount - pCounter->ulBaseTime;
            g_Timer.cbcounterid = COUNTER_ID(pCounter);
            /* Restore the callback's saved EE global pointer register. */
            __asm__("lw $gp,%0" :: "m"(pCounter->gp_value));
            ulNext = pCounter->cbHandler(COUNTER_ID(pCounter), pCounter->ulSchedule,
                                         ulTargetTime, pCounter->arg, addr);
            if (!ulNext) {
                pCounter->uiMode &= ~COUNTER_ALARM;
            } else if (ulNext == TIMER_RELEASE) {
                pCounter->pNext = g_Timer.pFree;
                g_Timer.pFree = pCounter;
                pCounter->uiKey = 0;
                pCounter->uiMode = 0;
            } else {
                if (ulNext < MIN_INTERVAL)
                    ulNext = MIN_INTERVAL;
                pCounter->ulSchedule += ulNext;
                InsertAlarm(pCounter);
            }
            pCounter = pNext;
        }
    }
    g_Timer.cbcounterid = -1;
    SetNextComp(readIrqTime());
    /* Check again in case the count wrapped while rearming the comparator. */
    readIrqTime();
    /* Synchronize pending writes before re-enabling interrupts. */
    __asm__("sync.l\n\tei" ::: "memory");
    return 0;
}

/* EE timer assembly sequence. Read COUNT before MODE and sample again on
   overflow. The original uses t0-t2 and movz to convert the prescale bits. */
#define SAMPLE_TIMER(time)                                           \
    __asm__(".set push\n\t.set noreorder\n\t"                         \
            "lwu %0,0(%1)\n\tlw $8,16(%1)\n\tld $10,%2\n\t"           \
            "andi $9,$8,0x800\n\tbeqz $9,1f\n\taddiu $9,$0,2\n\t"     \
            "lwu %0,0(%1)\n\tdaddiu $10,$10,1\n"                     \
            "1:\tandi $8,$8,3\n\tdsll $10,$10,16\n\t"                 \
            "movz $9,$0,$8\n\tor %0,%0,$10\n\t"                       \
            "dsllv $9,$9,$8\n\tdsllv %0,%0,$9\n\t.set pop"           \
            : "=&r"(time) : "r"(&T2_COUNT), "m"(g_Timer.ulHighCount) \
            : "$8", "$9", "$10", "memory")

/* Use the EE timer assembly sequence without changing interrupt state. */
u_long iGetTimerSystemTime(void)
{
    u_long ulSystemTime;
    SAMPLE_TIMER(ulSystemTime);
    return ulSystemTime;
}

/* Use the EE timer assembly sequence with interrupts masked. */
u_long GetTimerSystemTime(void)
{
    int intr = DIntr();
    u_long ulSystemTime;
    SAMPLE_TIMER(ulSystemTime);
    if (intr)
        EIntr();
    return ulSystemTime;
}

/* Pop a free counter and create an ID with a new odd generation key. */
int iAllocTimerCounter(void)
{
    COUNTER *pCounter = g_Timer.pFree;
    if (!pCounter)
        return TIMER_NO_FREE;
    g_Timer.uiUsedCounters++;
    g_Timer.pFree = pCounter->pNext;
    pCounter->cbHandler = 0;
    pCounter->uiMode = 0;
    pCounter->ulBaseCount = 0;
    g_Timer.uniqkey++;
    pCounter->uiKey = ((g_Timer.uniqkey << 1) & GENERATION_BITS) | ID_LIVE_BIT;
    return COUNTER_ID(pCounter);
}

/* Allocate a counter with the free list protected. */
int AllocTimerCounter(void)
{
    int intr = DIntr();
    int id = iAllocTimerCounter();
    if (intr)
        EIntr();
    return id;
}

/* Cancel any outstanding alarm before returning the counter to the pool. */
int iFreeTimerCounter(int id)
{
    COUNTER *pCounter = COUNTER_PTR(id);
    if (INVALID_ID(id, pCounter))
        return TIMER_BAD_ID;
    if (g_Timer.cbcounterid == id)
        return TIMER_BUSY;
    if (pCounter->uiMode & COUNTER_ALARM)
        UnlinkAlarm(pCounter);
    pCounter->uiKey = 0;
    pCounter->uiMode = 0;
    pCounter->pNext = g_Timer.pFree;
    g_Timer.pFree = pCounter;
    g_Timer.uiUsedCounters--;
    return 0;
}

/* Free a counter with interrupts masked. */
int FreeTimerCounter(int id)
{
    int intr = DIntr();
    int res = iFreeTimerCounter(id);
    if (intr)
        EIntr();
    return res;
}

/* Report pool usage to either or both output pointers. */
int iGetTimerUsedUnusedCounters(int *pnUsed, int *pnUnused)
{
    if (g_Timer.hid < 0)
        return TIMER_BAD_STATE;
    if (pnUsed)
        *pnUsed = g_Timer.uiUsedCounters;
    if (pnUnused)
        *pnUnused = COUNTER_COUNT - g_Timer.uiUsedCounters;
    return 0;
}

/* Take a consistent snapshot of pool usage. */
int GetTimerUsedUnusedCounters(int *pnUsed, int *pnUnused)
{
    int intr = DIntr();
    int res = iGetTimerUsedUnusedCounters(pnUsed, pnUnused);
    if (intr)
        EIntr();
    return res;
}

/* Resume a counter and enqueue its alarm if one is set. */
int iStartTimerCounter(int id)
{
    u_long ulNowTime;
    COUNTER *pCounter = COUNTER_PTR(id);
    if (INVALID_ID(id, pCounter))
        return TIMER_BAD_ID;
    if (g_Timer.cbcounterid == id)
        return TIMER_BUSY;
    if (pCounter->uiMode & COUNTER_RUNNING)
        return 1;
    ulNowTime = iGetTimerSystemTime();
    pCounter->ulBaseTime = ulNowTime;
    pCounter->uiMode |= COUNTER_RUNNING;
    if (pCounter->uiMode & COUNTER_ALARM) {
        InsertAlarm(pCounter);
        SetNextComp(ulNowTime);
    }
    return 0;
}

/* Resume a counter with interrupts masked. */
int StartTimerCounter(int id)
{
    int intr = DIntr();
    int res = iStartTimerCounter(id);
    if (intr)
        EIntr();
    return res;
}

/* Save elapsed time and remove the stopped counter from the alarm queue. */
int iStopTimerCounter(int id)
{
    u_long ulNowTime;
    COUNTER *pCounter = COUNTER_PTR(id);
    if (INVALID_ID(id, pCounter))
        return TIMER_BAD_ID;
    if (g_Timer.cbcounterid == id)
        return TIMER_BUSY;
    if (!(pCounter->uiMode & COUNTER_RUNNING))
        return 0;
    ulNowTime = iGetTimerSystemTime();
    pCounter->ulBaseCount += ulNowTime - pCounter->ulBaseTime;
    pCounter->uiMode &= ~COUNTER_RUNNING;
    if (pCounter->uiMode & COUNTER_ALARM) {
        UnlinkAlarm(pCounter);
        SetNextComp(ulNowTime);
    }
    return 1;
}

/* Stop a counter with interrupts masked. */
int StopTimerCounter(int id)
{
    int intr = DIntr();
    int res = iStopTimerCounter(id);
    if (intr)
        EIntr();
    return res;
}

/* Replace the current count and return the previous count. */
u_long SetTimerCount(int id, u_long ulNewCount)
{
    int intr;
    u_long ulOldCount;
    COUNTER *pCounter = COUNTER_PTR(id);

    intr = DIntr();
    if (INVALID_ID(id, pCounter) || g_Timer.cbcounterid == id) {
        if (intr)
            EIntr();
        return -1;
    }
    ulOldCount = pCounter->ulBaseCount;
    if (pCounter->uiMode & COUNTER_RUNNING) {
        u_long ulNowTime = iGetTimerSystemTime();
        pCounter->ulBaseCount = ulNewCount;
        ulOldCount += ulNowTime - pCounter->ulBaseTime;
        pCounter->ulBaseTime = ulNowTime;
    } else {
        pCounter->ulBaseCount = ulNewCount;
    }
    if (intr)
        EIntr();
    return ulOldCount;
}

/* Compute the system time corresponding to count zero on a running timer. */
u_long iGetTimerBaseTime(int id)
{
    COUNTER *pCounter = COUNTER_PTR(id);
    u_long ulBaseTime;
    if (INVALID_ID(id, pCounter))
        return -1;
    if (pCounter->uiMode & COUNTER_RUNNING)
        ulBaseTime = pCounter->ulBaseTime - pCounter->ulBaseCount;
    else
        ulBaseTime = 0;
    return ulBaseTime;
}

/* Read the counter's time origin with interrupts masked. */
u_long GetTimerBaseTime(int id)
{
    int intr = DIntr();
    u_long ulBaseTime = iGetTimerBaseTime(id);
    if (intr)
        EIntr();
    return ulBaseTime;
}

/* Add any running interval to the saved count. */
u_long iGetTimerCount(int id)
{
    COUNTER *pCounter = COUNTER_PTR(id);
    u_long ulCount;
    if (INVALID_ID(id, pCounter))
        return -1;
    ulCount = pCounter->ulBaseCount;
    if (pCounter->uiMode & COUNTER_RUNNING)
        ulCount += iGetTimerSystemTime() - pCounter->ulBaseTime;
    return ulCount;
}

/* Read the count with interrupts masked. */
u_long GetTimerCount(int id)
{
    int intr = DIntr();
    u_long ulCount = iGetTimerCount(id);
    if (intr)
        EIntr();
    return ulCount;
}

/* Replace the alarm and save the caller's gp in assembly for interrupt dispatch. */
int iSetTimerHandler(int id, u_long ulSchedule, TimerCallback cbHandler, void *arg)
{
    COUNTER *pCounter = COUNTER_PTR(id);
    if (INVALID_ID(id, pCounter))
        return TIMER_BAD_ID;
    if (g_Timer.cbcounterid == id)
        return TIMER_BUSY;
    if (pCounter->uiMode & COUNTER_ALARM)
        UnlinkAlarm(pCounter);
    pCounter->cbHandler = cbHandler;
    if (!cbHandler) {
        pCounter->uiMode &= ~COUNTER_ALARM;
    } else {
        pCounter->uiMode |= COUNTER_ALARM;
        pCounter->ulSchedule = ulSchedule;
        __asm__("sw $gp,%0" : "=m"(pCounter->gp_value) :: "memory");
        pCounter->arg = arg;
        if (pCounter->uiMode & COUNTER_RUNNING)
            InsertAlarm(pCounter);
    }
    SetNextComp(iGetTimerSystemTime());
    return 0;
}

/* Change the handler with the alarm queue protected. */
int SetTimerHandler(int id, u_long ulSchedule, TimerCallback cbHandler, void *arg)
{
    int intr = DIntr();
    int res = iSetTimerHandler(id, ulSchedule, cbHandler, arg);
    if (intr)
        EIntr();
    return res;
}

/* Split a bus tick count into seconds and residual microseconds. */
void TimerBusClock2USec(u_long ulClock, u_int *puiSec, u_int *puiUsec)
{
    u_int uiSec = ulClock / BUS_CLOCK;
    if (puiSec)
        *puiSec = uiSec;
    if (puiUsec)
        *puiUsec = (ulClock - uiSec * BUS_CLOCK) * USEC_PER_SEC / BUS_CLOCK;
}

/* Convert seconds and microseconds to bus ticks. */
u_long TimerUSec2BusClock(u_int uiSec, u_int uiUsec)
{
    return uiSec * BUS_CLOCK + uiUsec * BUS_CLOCK / USEC_PER_SEC;
}

/* Convert a period in bus ticks to hertz. */
float TimerBusClock2Freq(u_long ulClock)
{
    return (float)BUS_CLOCK / ulClock;
}

/* Convert hertz to a period in bus ticks. */
u_long TimerFreq2BusClock(float fFreq)
{
    return (float)BUS_CLOCK / fFreq;
}
