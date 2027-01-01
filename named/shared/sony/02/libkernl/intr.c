/* intr.c (.mdebug 109). EE interrupt control. */
#include "kernel.h"

/* Read COP0 Status in assembly and test whether IE is clear. */
int QueryIntrContext(void)
{
    int status;
    READ_STATUS(status);
    return !(status & STATUS_IE);
}

/* Disable a controller interrupt using assembly for COP0 Status and SYNC. */
int DisableIntc(int n)
{
    int rv;
    u_int stat;

    READ_EIE(stat);
    if (stat) {
        DIntr();
    }
    rv = _DisableIntc(n);
    SYNC();
    if (stat) {
        EIntr();
    }
    return rv;
}

/* Enable a controller interrupt using assembly for COP0 Status and SYNC. */
int EnableIntc(int n)
{
    int rv;
    u_int stat;

    READ_EIE(stat);
    if (stat) {
        DIntr();
    }
    rv = _EnableIntc(n);
    SYNC();
    if (stat) {
        EIntr();
    }
    return rv;
}

/* Disable a DMA interrupt using assembly for COP0 Status and SYNC. */
int DisableDmac(int n)
{
    int rv;
    u_int stat;

    READ_EIE(stat);
    if (stat) {
        DIntr();
    }
    rv = _DisableDmac(n);
    SYNC();
    if (stat) {
        EIntr();
    }
    return rv;
}

/* Enable a DMA interrupt using assembly for COP0 Status and SYNC. */
int EnableDmac(int n)
{
    int rv;
    u_int stat;

    READ_EIE(stat);
    if (stat) {
        DIntr();
    }
    rv = _EnableDmac(n);
    SYNC();
    if (stat) {
        EIntr();
    }
    return rv;
}

/* Enable a controller interrupt in interrupt context, then issue SYNC in assembly. */
int iEnableIntc(int n)
{
    int rv;
    rv = _iEnableIntc(n);
    SYNC();
    return rv;
}

/* Disable a controller interrupt in interrupt context, then issue SYNC in assembly. */
int iDisableIntc(int n)
{
    int rv;
    rv = _iDisableIntc(n);
    SYNC();
    return rv;
}

/* Enable a DMA interrupt in interrupt context, then issue SYNC in assembly. */
int iEnableDmac(int n)
{
    int rv;
    rv = _iEnableDmac(n);
    SYNC();
    return rv;
}

/* Disable a DMA interrupt in interrupt context, then issue SYNC in assembly. */
int iDisableDmac(int n)
{
    int rv;
    rv = _iDisableDmac(n);
    SYNC();
    return rv;
}
