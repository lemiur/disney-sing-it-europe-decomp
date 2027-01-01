#include "kernel.h"
#include "stat.h"

#define INTC_STAT (*(u_int *)0x1000f000)
#define INTC_VBLANK_S 4
#define STDIN_FILENO 0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2
#define EE_PID 1

static int ttyinit = 0;

/* Force the next terminal access to initialize the driver again. */
void sceResetttyinit(void)
{
    ttyinit = 0;
}

/* Acknowledge vertical blank with an EE store barrier before restoring IRQs. */
#define CLEAR_VBLANK() {                            \
    int enabled = DIntr();                          \
    __asm__("sw %0,0(%1)\n\tsync.l"                  \
            :: "r"(INTC_VBLANK_S), "r"(&INTC_STAT)   \
            : "memory");                            \
    if (enabled)                                    \
        EIntr();                                    \
}

/* Wait for a fresh vertical blank using EE assembly to poll and acknowledge INTC. */
void VSync(void)
{
    CLEAR_VBLANK();
    while (!(readEEReg(&INTC_STAT) & INTC_VBLANK_S))
        ;
    CLEAR_VBLANK();
}

/* Poll INTC in EE assembly or accept the kernel flag, then return the saved CSR. */
long VSync2(void)
{
    int flag = 0;
    long csr;
    SetVSyncFlag(&flag, &csr);
    CLEAR_VBLANK();
    do {
        if (readEEReg(&INTC_STAT) & INTC_VBLANK_S)
            break;
        /* The interrupt handler can change flag between polls. */
    } while (!flag);
    {
        int enabled = DIntr();
        INTC_STAT = INTC_VBLANK_S;
        __asm__("sync.l" ::: "memory");
        if (enabled)
            EIntr();
    }
    /* Keep the CSR read after the acknowledgement and interrupt restore. */
    return csr;
}

/* Send standard output and diagnostic output to the terminal. */
int write(int fd, char *buf, int nbytes)
{
    if (fd == STDOUT_FILENO || fd == STDERR_FILENO) {
        if (!ttyinit) {
            if (!sceTtyInit())
                return -1;
            ttyinit = 1;
        }
        return sceTtyWrite(buf, nbytes);
    }
    return -1;
}

/* Read standard input from the terminal. */
int read(int fd, char *buf, int nbytes)
{
    if (fd == STDIN_FILENO) {
        if (!ttyinit) {
            if (!sceTtyInit())
                return -1;
            ttyinit = 1;
        }
        return sceTtyRead(buf, nbytes);
    }
    return -1;
}

/* The terminal backend cannot open paths. */
int open(const char *buf, int flags, int mode)
{
    errno = EIO;
    return -1;
}

/* Reject attempts to close a descriptor. */
int close(int fd)
{
    return -1;
}

/* Device controls are unsupported here. */
int ioctl(int fd, int cmd, int arg)
{
    return -1;
}

/* Terminal descriptors are not seekable. */
int lseek(int fd, int offset, int whence)
{
    return -1;
}

/* Use EE CP0 assembly to mask interrupts while adjusting the heap break. */
char *sbrk(int nbytes)
{
    static char *heap_ptr = _end;
    char *base, *ptr;
    u_int oldstat = interrupt_state();

    if (oldstat)
        disable_interrupts();
    ptr = heap_ptr + nbytes;
    if (ptr > EndOfHeap()) {
        errno = ENOMEM;
        if (oldstat)
            enable_interrupts();
        return (char *)-1;
    }
    base = heap_ptr;
    heap_ptr = ptr;
    if (oldstat)
        enable_interrupts();
    return base;
}

/* Report a terminal for every descriptor. */
int isatty(int fd)
{
    return 1;
}

/* Describe an unbuffered character device to newlib. */
int fstat(int fd, struct stat *buf)
{
    buf->st_mode = S_IFCHR;
    buf->st_blksize = 0;
    return 0;
}

/* Return the single process ID. */
int getpid(void)
{
    return EE_PID;
}

/* Terminate the current process on a signal addressed to it. */
int kill(int pid, int sig)
{
    if (pid == EE_PID)
        Exit(sig);
    return 0;
}

/* Path queries fail on the terminal backend. */
int stat(const char *path, struct stat *buf)
{
    errno = EIO;
    return -1;
}

/* Path removal fails on the terminal backend. */
int unlink(char *path)
{
    errno = EIO;
    return -1;
}
