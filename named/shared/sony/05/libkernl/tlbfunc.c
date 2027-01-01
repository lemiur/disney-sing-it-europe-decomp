#include "sysentry.h"
#include "tlb.h"

#define TLB_CODE ((u_int *)0x80075000)
#define EXEC_ARG_ENTRY 3
#define KERNEL_SLOTS 13
#define TLB_SLOTS 48
#define RAM_32MB 0x02000000
#define INVALID_VPN 0xe0000000
#define PAGE_PAIR 0x2000
enum { EXC_MOD = 1, EXC_TLBL, EXC_TLBS, EXC_TRAP = 13 };

void (*_kTLBRefillHandler)() = 0;
void (*_kDebugHandler[16])() = {0};
void *_kExecArg = 0;

static struct SysEntry SysEntry[] = {
    {ENTRY_COPY, kCopy}, {ENTRY_LOOKUP, TLB_CODE}, {ENTRY_EXIT_TLB, _kExitTLBHandler},
    {ENTRY_PUT_TLB, 0}, {ENTRY_SET_TLB, 0}, {ENTRY_GET_TLB, 0},
    {ENTRY_PROBE_TLB, 0}, {ENTRY_EXPAND_SPAD, 0}
};

/* The 32 MB layout from the three named data tables. Columns are the
   page mask, virtual page pair and the two physical entry words. */
static struct TLBEntry kernelTLB[] = {
    {0x00000000, 0x70000000, 0x80000007, 0x00000007},
    {0x00006000, 0xffff8000, 0x00001e1f, 0x00001f1f},
    {0x00000000, 0x10000000, 0x00400017, 0x00400053},
    {0x00000000, 0x10002000, 0x00400097, 0x004000d7},
    {0x00000000, 0x10004000, 0x00400117, 0x00400157},
    {0x00000000, 0x10006000, 0x00400197, 0x004001d7},
    {0x00000000, 0x10008000, 0x00400217, 0x00400257},
    {0x00000000, 0x1000a000, 0x00400297, 0x004002d7},
    {0x00000000, 0x1000c000, 0x00400313, 0x00400357},
    {0x00000000, 0x1000e000, 0x00400397, 0x004003d7},
    {0x0001e000, 0x11000000, 0x00440017, 0x00440415},
    {0x0001e000, 0x12000000, 0x00480017, 0x00480415},
    {0x01ffe000, 0x1e000000, 0x00780017, 0x007c0017},
};

static struct TLBEntry defaultTLB[] = {
    {0x0007e000, 0x00080000, 0x0000201f, 0x0000301f},
    {0x0007e000, 0x00100000, 0x0000401f, 0x0000501f},
    {0x0007e000, 0x00180000, 0x0000601f, 0x0000701f},
    {0x001fe000, 0x00200000, 0x0000801f, 0x0000c01f},
    {0x001fe000, 0x00400000, 0x0001001f, 0x0001401f},
    {0x001fe000, 0x00600000, 0x0001801f, 0x0001c01f},
    {0x007fe000, 0x00800000, 0x0002001f, 0x0003001f},
    {0x007fe000, 0x01000000, 0x0004001f, 0x0005001f},
    {0x007fe000, 0x01800000, 0x0006001f, 0x0007001f},
    {0x0007e000, 0x20080000, 0x00002017, 0x00003017},
    {0x0007e000, 0x20100000, 0x00004017, 0x00005017},
    {0x0007e000, 0x20180000, 0x00006017, 0x00007017},
    {0x001fe000, 0x20200000, 0x00008017, 0x0000c017},
    {0x001fe000, 0x20400000, 0x00010017, 0x00014017},
    {0x001fe000, 0x20600000, 0x00018017, 0x0001c017},
    {0x007fe000, 0x20800000, 0x00020017, 0x00030017},
    {0x007fe000, 0x21000000, 0x00040017, 0x00050017},
    {0x007fe000, 0x21800000, 0x00060017, 0x00070017},
};

static struct TLBEntry extendTLB[] = {
    {0x0007e000, 0x30100000, 0x0000403f, 0x0000503f},
    {0x0007e000, 0x30180000, 0x0000603f, 0x0000703f},
    {0x001fe000, 0x30200000, 0x0000803f, 0x0000c03f},
    {0x001fe000, 0x30400000, 0x0001003f, 0x0001403f},
    {0x001fe000, 0x30600000, 0x0001803f, 0x0001c03f},
    {0x007fe000, 0x30800000, 0x0002003f, 0x0003003f},
    {0x007fe000, 0x31000000, 0x0004003f, 0x0005003f},
    {0x007fe000, 0x31800000, 0x0006003f, 0x0007003f},
};

struct TLB TLBInfo = {
    ENTRY_COUNT(kernelTLB), ENTRY_COUNT(defaultTLB), ENTRY_COUNT(extendTLB),
    0, kernelTLB, defaultTLB, extendTLB
};

static int InitTLB32MB(void);

/* Route all three translation exceptions to the kernel trampoline. */
void *SetTLBHandler(void (*h)())
{
    _kTLBRefillHandler = h;
    SetVTLBRefillHandler(EXC_MOD, _kTLBException);
    SetVTLBRefillHandler(EXC_TLBL, _kTLBException);
    SetVTLBRefillHandler(EXC_TLBS, _kTLBException);
    return h;
}

/* Replace a debug handler and return its predecessor. */
void *SetDebugHandler(int i, void (*h)())
{
    void *p;
    u_int offset = (u_int)i - EXC_MOD;
    if (offset > EXC_TRAP - EXC_MOD)
        return (void *)-1;
    p = _kDebugHandler[i];
    _kDebugHandler[i] = h;
    if (offset <= EXC_TLBS - EXC_MOD)
        SetVTLBRefillHandler(i, _kDebugException);
    else
        SetVCommonHandler(i, _kDebugException);
    return p;
}

/* Install the TLB services and locate the kernel execution argument block. */
void InitTLBFunctions(void)
{
    int i;
    setup(SysEntry[0].num, SysEntry[0].func);
    Copy(TLB_CODE, tlbsrc, sizeof(tlbsrc));
    FlushCache(WRITEBACK_DCACHE);
    FlushCache(INVALIDATE_ICACHE);
    setup(SysEntry[1].num, SysEntry[1].func);
    setup(SysEntry[2].num, SysEntry[2].func);
    for (i = 3; i < ENTRY_COUNT(SysEntry); i++)
        setup(SysEntry[i].num, GetEntryAddress(SysEntry[i].num));
    _kExecArg = GetEntryAddress(EXEC_ARG_ENTRY);
}

/* Assembly syscall. Install a mapping in a random slot. */
PUBLIC_SYSCALL(PutTLBEntry, ENTRY_PUT_TLB);

/* Assembly syscall. Install a mapping in interrupt context. */
PUBLIC_SYSCALL(iPutTLBEntry, -ENTRY_PUT_TLB);

/* Assembly syscall. Set a slot without checking the user range. */
EE_SYSCALL(_SetTLBEntry, ENTRY_SET_TLB);

/* Allow replacement only outside the reserved kernel mappings. */
int SetTLBEntry(int index, u_int mask, u_int hi, u_int lo0, u_int lo1)
{
    if (index < KERNEL_SLOTS || index >= TLB_SLOTS)
        return -1;
    return _SetTLBEntry(index, mask, hi, lo0, lo1);
}

/* Assembly syscall. Set a slot in interrupt context. */
PUBLIC_SYSCALL(iSetTLBEntry, -ENTRY_SET_TLB);

/* Assembly syscall. Read a slot by index. */
PUBLIC_SYSCALL(GetTLBEntry, ENTRY_GET_TLB);

/* Assembly syscall. Read a slot in interrupt context. */
PUBLIC_SYSCALL(iGetTLBEntry, -ENTRY_GET_TLB);

/* Assembly syscall. Search for the mapping of a virtual address. */
PUBLIC_SYSCALL(ProbeTLBEntry, ENTRY_PROBE_TLB);

/* Assembly syscall. Probe for a mapping in interrupt context. */
PUBLIC_SYSCALL(iProbeTLBEntry, -ENTRY_PROBE_TLB);

/* Assembly syscall. Request additional scratchpad pages. */
PUBLIC_SYSCALL(ExpandScratchPad, ENTRY_EXPAND_SPAD);

/* Select the 32 MB layout only for the standard RAM size. */
int InitTLB(void)
{
    if (GetMemorySize() == RAM_32MB)
        return InitTLB32MB();
    return _InitTLB();
}

/* Use EE assembly to write CP0 Wired around installation of the fixed mappings, then fill
   replaceable entries and invalidate spare slots. */
static int InitTLB32MB(void)
{
    int index, end, i;
    u_int hi;
    struct TLBEntry *tlb;
    int k = TLBInfo.numKernel;
    int d = k + TLBInfo.numFix;
    int e = d + TLBInfo.numUnfix;

    kprintf("# TLB spad=0 kernel=1:%d default=%d:%d extended=%d:%d\n",
            k - 1, k, d - 1, d, e - 1);
    __asm__("mtc0 $0,$6\n\tsync.p" ::: "memory");
    index = 0;
    end = TLBInfo.numKernel;
    if (end > TLB_SLOTS) {
        kprintf("# TLB over flow (1)");
        Exit(1);
    }
    for (tlb = TLBInfo.kernelTLB; index < end; index++, tlb++)
        _SetTLBEntry(index, tlb->pageMask, tlb->entryHi, tlb->entryLo0, tlb->entryLo1);

    end = index + TLBInfo.numFix;
    if (end > TLB_SLOTS) {
        kprintf("# TLB over flow (2)");
        Exit(1);
    }
    for (tlb = TLBInfo.fixTLB; index < end; index++, tlb++)
        _SetTLBEntry(index, tlb->pageMask, tlb->entryHi, tlb->entryLo0, tlb->entryLo1);
    TLBInfo.wired = index;
    __asm__("mtc0 %0,$6\n\tsync.p" :: "r"(index) : "memory");

    if (TLBInfo.numUnfix > 0) {
        end = index + TLBInfo.numUnfix;
        if (end > TLB_SLOTS) {
            kprintf("# TLB over flow (3)");
            Exit(1);
        }
        for (tlb = TLBInfo.unfixTLB; index < end; index++, tlb++)
            _SetTLBEntry(index, tlb->pageMask, tlb->entryHi, tlb->entryLo0, tlb->entryLo1);
    }
    /* The delay slot at 0x21f4bc converts the first spare slot to a
       byte index, even when the table is already full. */
    i = index;
    index *= PAGE_PAIR;
    hi = INVALID_VPN + index;
    while (i < TLB_SLOTS) {
        _SetTLBEntry(i, 0, hi, 0, 0);
        i++;
        hi += PAGE_PAIR;
    }
    return index;
}
