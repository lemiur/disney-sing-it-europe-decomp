#include "sysentry.h"

#define EXEC_PS2_PATCH (-0x3bfe)
#define OSD_CODE ((u_int *)0x80074000)

struct SysEntry SysExecPS2Entry[] = {
    {ENTRY_COPY, kCopy}, {ENTRY_LOOKUP, OSD_CODE}, {EXEC_PS2_PATCH, 0}
};

/* Test whether the reserved OSD bits survive a round trip, then restore the settings. */
static int PatchIsNeeded(void)
{
    OsdConfigParam p, back;
    GetOsdConfigParam(&back);
    p = back;
    p.pad0 = 1;
    SetOsdConfigParam(&p);
    GetOsdConfigParam(&p);
    SetOsdConfigParam(&back);
    return p.pad0 == 0;
}

/* Install the ExecPS2 kernel patch on systems that need it. */
void InitExecPS2(void)
{
    int i;
    if (PatchIsNeeded()) {
        setup(SysExecPS2Entry[0].num, SysExecPS2Entry[0].func);
        Copy(OSD_CODE, osdsrc, sizeof(osdsrc));
        FlushCache(WRITEBACK_DCACHE);
        FlushCache(INVALIDATE_ICACHE);
        setup(SysExecPS2Entry[1].num, SysExecPS2Entry[1].func);
        for (i = 2; i < ENTRY_COUNT(SysExecPS2Entry); i++)
            setup(SysExecPS2Entry[i].num, GetEntryAddress(SysExecPS2Entry[i].num));
    }
}
