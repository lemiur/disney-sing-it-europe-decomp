#ifndef EE_SYSENTRY_H
#define EE_SYSENTRY_H

#include "kernel.h"

struct SysEntry {
    int num;
    void *func;
};

typedef struct {
    u_int Spdif:1, Aspct:2, Video:1, oldLang:1, Compval:8, pad0:3, Language:5;
    int TimeZone:11;
} OsdConfigParam;

/* Embedded images supplied by the kernel library. */
extern u_int srcfile[0x740 / sizeof(u_int)];
extern u_int eenull[0x28 / sizeof(u_int)];
extern u_int tlbsrc[0x330 / sizeof(u_int)];
extern u_int osdsrc[0x7a8 / sizeof(u_int)];

/* Kernel entry numbers shared by the patch installers. */
#define ENTRY_COPY          0x5a
#define ENTRY_LOOKUP        0x5b
#define ENTRY_EXIT_TLB      0x54
#define ENTRY_PUT_TLB       0x55
#define ENTRY_SET_TLB       0x56
#define ENTRY_GET_TLB       0x57
#define ENTRY_PROBE_TLB     0x58
#define ENTRY_EXPAND_SPAD   0x59

/* Each kernel module has its own identical syscall veneers. */
void setup(int n, void *f);
int Copy(u_int *dst, u_int *src, u_int size);
int kCopy(u_int *dst, u_int *src, u_int size);
void *GetEntryAddress(int id);
void GetOsdConfigParam(OsdConfigParam *param);
void SetOsdConfigParam(OsdConfigParam *param);
#define ENTRY_COUNT(table) (sizeof(table) / sizeof((table)[0]))

/* EE assembly syscall veneer. Arguments and the result use the normal ABI.
   A negative service number selects the interrupt-context entry. */
#define EE_SYSCALL(name, number) EE_SYSCALL_BODY(name, number)
#define EE_SYSCALL_BODY(name, number)            \
    __asm__(".text\n\t.align 3\n\t"              \
            ".ent " #name "\n" #name ":\n\t"     \
            "addiu $3,$0," #number "\n\t"        \
            "syscall\n\tjr $31\n\t"              \
            ".end " #name "\n")
#define PUBLIC_SYSCALL(name, number)            \
    __asm__(".globl " #name "\n");               \
    EE_SYSCALL(name, number)

#endif
