/* initsys.c (.mdebug 110). EE startup and system call table initialization. */
#include "startup.h"

static int *_SyscallEntry = NULL;
int __sce_sema_id = 0;
int __sce_eh_sema_id = 0;

/* Create binary semaphores for the runtime and exception handler. */
static void supplement_crt0(void)
{
    struct SemaParam libc_sema;
    struct SemaParam eh_sema;

    libc_sema.initCount = libc_sema.maxCount = 1;
    eh_sema.initCount = eh_sema.maxCount = 1;
    __sce_sema_id = CreateSema(&libc_sema);
    __sce_eh_sema_id = CreateSema(&eh_sema);
}

/* Get the exception handler semaphore. */
int __sceKernlGetEhSemaId(void)
{
    return __sce_eh_sema_id;
}

/* These three private calls use the EE syscall assembly convention. */
#define PRIVATE_CALL(name, number) PRIVATE_STUB(name, number)
#define PRIVATE_STUB(name, number) \
    __asm__(".text\n\t.align 3\n\t.ent " #name "\n" #name ":\n\t" \
            "li $3, " #number "\n\tsyscall\n\tjr $31\n\t.end " #name "\n")

/* Assembly. Request a kernel word copy. */
int Copy(u_int *dst, u_int *src, u_int size);
PRIVATE_CALL(Copy, SYS_COPY);

/* Copy the complete words in a buffer. */
static int kCopy(u_int *dst, u_int *src, u_int size)
{
    int i;
    for (i = 0; i < size / sizeof(*dst); i++) {
        *dst++ = *src++;
    }
    return 0;
}

/* Scan for a handler address up to the specified limit. */
static void *kFindAddress(u_int *start, u_int *end, int value)
{
    while (*start != value && start < end) {
        start++;
    }
    return start < end ? start : NULL;
}

/* Assembly. Run the address search in kernel context. */
void *FindAddress(u_int *start, u_int *end, int value);
PRIVATE_CALL(FindAddress, SYS_FIND);

/* Read one handler from the kernel call table. */
void *GetSystemCallEntry(int no)
{
    u_int addr;
    Copy(&addr, (u_int *)&_SyscallEntry[no], sizeof(addr));
    return (void *)addr;
}

static SystemEntry SysEntry[] = {
    { SYS_FIND, kFindAddress },
    { SYS_COPY, kCopy }
};

void setup(int n, void (*f)());

/* Find the table for which both installed handlers occur at their indices. */
static void InitSystemCallTableAddress(void)
{
    int *addr0, *addr1;

    setup(SysEntry[0].num, SysEntry[0].func);
    setup(SysEntry[1].num, SysEntry[1].func);
    addr0 = FindAddress(KERNEL_START, KERNEL_END, (int)kFindAddress);
    addr1 = FindAddress(KERNEL_START, KERNEL_END, (int)kCopy);
    while (addr0 - SYS_FIND != addr1 - SYS_COPY) {
        if (addr0 - SYS_FIND < addr1 - SYS_COPY) {
            addr0 = FindAddress((u_int *)(addr0 + 1), KERNEL_END, (int)kFindAddress);
        } else {
            addr1 = FindAddress((u_int *)(addr1 + 1), KERNEL_END, (int)kCopy);
        }
    }
    _SyscallEntry = addr0 - SYS_FIND;
}

/* Assembly. Install a kernel call handler. */
PRIVATE_CALL(setup, SYS_SETUP);

/* Bootstrap the kernel services used by the runtime. */
void _InitSys(void)
{
    supplement_crt0();
    InitSystemCallTableAddress();
    InitAlarm();
    InitTimer(SYSTEM_TIMER);
    StartTimerSystemTime();
    InitThread();
    InitExecPS2();
    InitTLBFunctions();
    sceSifInitRebootNotify();
}
