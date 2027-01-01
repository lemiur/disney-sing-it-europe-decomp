#include "sysentry.h"

#define ALARM_CODE ((u_int *)0x80076000)
#define EE_NULL_CODE ((u_int *)0x82000)

/* The interrupt veneers negate the entry number when issuing syscall. */
enum {
    ALARM_SET = 0xfc, ALARM_RELEASE, ALARM_ISET, ALARM_IRELEASE,
    ALARM_AUX = 0x12c, RFU008 = 8
};

static struct SysEntry SysEntry[] = {
    {ENTRY_COPY, kCopy}, {ENTRY_LOOKUP, ALARM_CODE},
    {ALARM_SET, 0}, {ALARM_ISET, 0}, {ALARM_RELEASE, 0}, {ALARM_IRELEASE, 0},
    {ALARM_AUX, 0}, {RFU008, 0}
};

/* Resolve an entry through the original assembly syscall. */
EE_SYSCALL(GetEntryAddress, ENTRY_LOOKUP);

/* Read EE timer 3 mode in assembly before installing alarm services. */
void InitAlarm(void)
{
    int i;
    u_int mode = readEEReg(&T3_MODE);
    if (!(mode & T_MODE_CMPE)) {
        setup(SysEntry[0].num, SysEntry[0].func);
        Copy(ALARM_CODE, srcfile, sizeof(srcfile));
        Copy(EE_NULL_CODE, eenull, sizeof(eenull));
        FlushCache(WRITEBACK_DCACHE);
        FlushCache(INVALIDATE_ICACHE);
        setup(SysEntry[1].num, SysEntry[1].func);
        for (i = 2; i < ENTRY_COUNT(SysEntry); i++)
            setup(SysEntry[i].num, GetEntryAddress(SysEntry[i].num));
    }
}
