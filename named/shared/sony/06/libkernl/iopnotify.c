/* iopnotify.c - IOP reboot notifications. */
#include "kernel.h"
#include "sifnotify.h"

#define SYSTEM_COUNT 32
#define SYSTEM_SLOT 0x80000000U
#define BAD_POSITION 105

void *memset(void *dst, int c, unsigned int len);

static sceSifRebootNotifyData *g_pUserRebootBuf = 0;
static int g_iUserRebootSize = 0;
static sceSifRebootNotifyData g_SysRebootBuf[SYSTEM_COUNT];

/* Forget the user table and clear all system handlers. */
void sceSifInitRebootNotify(void)
{
    g_pUserRebootBuf = 0;
    g_iUserRebootSize = 0;
    memset(g_SysRebootBuf, 0, sizeof(g_SysRebootBuf));
}

/* Install an empty user table and return the previous one. */
sceSifRebootNotifyData *sceSifSetRebootNotifyBuffer(sceSifRebootNotifyData *p, int size)
{
    sceSifRebootNotifyData *old;
    int intr = DIntr();
    old = g_pUserRebootBuf;
    g_pUserRebootBuf = p;
    g_iUserRebootSize = size;
    memset(p, 0, sizeof(*p) * size);
    if (intr)
        EIntr();
    return old;
}

/* Register a handler with its argument and the caller's EE gp register. */
int sceSifAddRebootNotifyHandler(unsigned int pos, sceSifRebootNotifyHandler pFunc,
                                 void *data)
{
    sceSifRebootNotifyData *pBuf;
    int sz;
    int intr;

    if (pos & SYSTEM_SLOT) {
        pBuf = g_SysRebootBuf;
        pos &= ~SYSTEM_SLOT;
        sz = SYSTEM_COUNT;
    } else {
        pBuf = g_pUserRebootBuf;
        sz = g_iUserRebootSize;
    }
    if (pos >= sz)
        return SYSTEM_SLOT | BAD_POSITION;
    intr = DIntr();
    pBuf[pos].func = pFunc;
    pBuf[pos].data = data;
    pBuf[pos].gp = get_gp();
    if (intr)
        EIntr();
    return 0;
}

/* Disable a handler without disturbing its saved argument. */
int sceSifRemoveRebootNotifyHandler(unsigned int pos)
{
    sceSifRebootNotifyData *pBuf;
    int sz;

    if (pos & SYSTEM_SLOT) {
        pBuf = g_SysRebootBuf;
        pos &= ~SYSTEM_SLOT;
        sz = SYSTEM_COUNT;
    } else {
        pBuf = g_pUserRebootBuf;
        sz = g_iUserRebootSize;
    }
    if (pos >= sz)
        return -BAD_POSITION;
    pBuf[pos].func = 0;
    return 0;
}

/* Call each occupied slot with its own gp, restoring the EE register on exit. */
void sceSifExecNotifyHandler(int sys, int mode)
{
    void *oldgp;
    sceSifRebootNotifyData *pBuf;
    int i, sz;

    if (sys) {
        pBuf = g_SysRebootBuf;
        sz = SYSTEM_COUNT;
    } else {
        pBuf = g_pUserRebootBuf;
        sz = g_iUserRebootSize;
    }
    oldgp = get_gp();
    for (i = 0; i < sz; i++) {
        if (pBuf[i].func) {
            set_gp(pBuf[i].gp);
            pBuf[i].func(mode, pBuf[i].data);
        }
    }
    set_gp(oldgp);
}
