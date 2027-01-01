#ifndef KERNEL_H
#define KERNEL_H
typedef unsigned int u_int;
typedef unsigned long u_long;
typedef unsigned int u_long128 __attribute__((mode(TI)));
typedef unsigned char u_char;

#define UNCACHED(p) ((void *)((u_int)(p) | 0x20000000))
#define CACHE_LINE 64
#define DMA_ALIGN 16
#define LIB_INFO_SIZE 16
#define LIB_VERSION_OFFSET 12
#define SIF_RETRY_DELAY 0x100000
#define WRITEBACK_DCACHE 0
#define ALIGNED __attribute__((aligned(64)))

/* SemaParam from the kernel type records. */
typedef struct SemaParam {
    int currentCount, maxCount, initCount, numWaitThreads;
    u_int attr, option;
} sceSemaParam;

int CreateSema(sceSemaParam *);
int DeleteSema(int);
int WaitSema(int);
int PollSema(int);
int SignalSema(int);
int iSignalSema(int);
int DIntr(void);
int EIntr(void);
int SleepThread(void);
int iWakeupThread(int);
int iSetTimerAlarm(unsigned short, u_long (*)(int, u_long, u_long, void *, void *), void *);
void SyncDCache(void *, void *);
void FlushCache(int);
int scePrintf(const char *, ...);
int memcmp(const void *, const void *, unsigned int);
void *memcpy(void *, const void *, unsigned int);
void *memset(void *, int, unsigned int);
char *strcpy(char *, const char *);
char *strncpy(char *, const char *, unsigned int);
unsigned int strlen(const char *);

/* EE assembly. GP can change between calls, and a swap is a side effect
   even where its return value is discarded. */
static __inline__ void *GetGp(void)
{
    void *gp;
    __asm__ __volatile__("move %0,$gp" : "=r"(gp) : : "memory");
    return gp;
}

/* EE assembly. Swap the small-data base and return its previous value. */
static __inline__ void *SetGp(void *gp)
{
    void *old;
    __asm__ __volatile__("move %0,$gp\n\tmove $gp,%1" : "=&r"(old) : "r"(gp) : "memory");
    return old;
}
#endif
