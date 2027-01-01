#include "kernel.h"

#define LINE_BYTES 64
#define WAY_BYTES 4096
#define LINE_ADDR(p) ((u_int)(p) & ~(LINE_BYTES - 1))
#define TAG_MASK 0xfffff000

/* EE cache instruction selectors. */
#define INDEX_LOAD_TAG "0x10"
#define INDEX_WRITEBACK_INVALIDATE "0x14"
#define INDEX_INVALIDATE "0x16"

/* Index load tag and CP0 TagLo read are EE assembly in the original.
   The low bit selects the way. In the debug names, t is the masked tag,
   i the cache offset and z the line address tested against [x, y]. */
#define CHECK_LINE(way, op) {                                        \
    __asm__(".set push\n\t.set noreorder\n\t"                        \
            "sync.l\n\tcache " INDEX_LOAD_TAG "," #way "(%1)\n\t"    \
            "sync.l\n\tmfc0 %0,$28\n\tand %0,%0,%2\n\t.set pop"        \
            : "=&r"(t) : "r"(i), "r"(TAG_MASK) : "memory");           \
    z = t + i;                                                       \
    if (z >= x && z <= y)                                            \
        __asm__("sync.l\n\tcache " op "," #way "(%0)\n\tsync.l"     \
                :: "r"(i) : "memory");                               \
}

/* Use EE cache and TagLo assembly to write back and invalidate both ways. */
void _sceSDC(u_int x, u_int y)
{
    u_int z, t;
    int i;
    for (i = 0; i < WAY_BYTES; i += LINE_BYTES) {
        CHECK_LINE(0, INDEX_WRITEBACK_INVALIDATE);
        CHECK_LINE(1, INDEX_WRITEBACK_INVALIDATE);
        __asm__("sync.l" ::: "memory");
    }
}

/* Synchronize a range using CP0 assembly to preserve interrupt state. */
void SyncDCache(void *p, void *q)
{
    u_int stat = interrupt_state();
    if (stat)
        DIntr();
    _sceSDC(LINE_ADDR(p), LINE_ADDR(q));
    if (stat)
        EIntr();
}

/* Synchronize from interrupt context. */
void iSyncDCache(void *p, void *q)
{
    _sceSDC(LINE_ADDR(p), LINE_ADDR(q));
}

/* Invalidate both ways without writeback using EE cache and TagLo assembly. */
void _sceIDC(u_int x, u_int y)
{
    u_int z, t;
    int i;
    for (i = 0; i < WAY_BYTES; i += LINE_BYTES) {
        CHECK_LINE(0, INDEX_INVALIDATE);
        CHECK_LINE(1, INDEX_INVALIDATE);
        __asm__("sync.l" ::: "memory");
    }
}

/* Invalidate a range using CP0 assembly to preserve interrupt state. */
void InvalidDCache(void *p, void *q)
{
    u_int stat = interrupt_state();
    if (stat)
        DIntr();
    _sceIDC(LINE_ADDR(p), LINE_ADDR(q));
    if (stat)
        EIntr();
}

/* Invalidate from interrupt context. */
void iInvalidDCache(void *p, void *q)
{
    _sceIDC(LINE_ADDR(p), LINE_ADDR(q));
}
