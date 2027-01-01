/* IOP reset and ROM loader. Original iopreset.c. */
#include "sif.h"

static sceSifCmdResetData rdata CACHE_ALIGNED;

/* Notify clients, stop DMA, then submit the reset packet and clear bindings. */
int sceSifResetIop(const char *arg, int flag)
{
    sceSifDmaData dma;
    u_int dest;
    int i;
    sceSifExecNotifyHandler(0, 0);
    sceSifExecNotifyHandler(1, 0);
    sceSifStopDma();
    dest = sceSifGetReg(SIF_CMD_ADDR);
    rdata.flag = flag;
    for (i = 0; arg[i]; i++)
        rdata.arg[i] = arg[i];
    rdata.size = i;
    rdata.chdr.daddr = 0;
    rdata.chdr.dsize = 0;
    rdata.chdr.fcode = SIF_RESET;
    rdata.chdr.psize = sizeof(rdata);
    dma.data = (u_int)&rdata;
    dma.addr = dest;
    dma.size = sizeof(rdata);
    dma.mode = SIF_DMA_CMD;
    sceSifWriteBackDCache(&rdata, sizeof(rdata));
    sceSifSetReg(SIF_SMFLAG, SIF_REBOOT);
    if (sceSifSetDma(&dma, 1)) {
        sceSifSetReg(SIF_SMFLAG, SIF_ALIVE);
        sceSifSetReg(SIF_SMFLAG, SIF_READY);
        sceSifSetReg(SIF_RPC_ADDR, 0);
        sceSifSetReg(SIF_CMD_ADDR, 0);
        return 1;
    }
    return 0;
}

/* Test the IOP alive flag. */
int sceSifIsAliveIop(void)
{
    if (sceSifGetReg(SIF_SMFLAG) & SIF_ALIVE)
        return 1;
    return 0;
}

/* Run the post-reset notifications once reboot has completed. */
int sceSifSyncIop(void)
{
    if (sceSifGetReg(SIF_SMFLAG) & SIF_REBOOT) {
        sceResetttyinit();
        sceSifExecNotifyHandler(1, 1);
        sceSifExecNotifyHandler(0, 1);
        return 1;
    }
    return 0;
}

#define LOADER "rom0:UDNL "

/* Prepend the loader name, checking that the command fits a reset packet. */
int sceSifRebootIop(const char *image)
{
    char arg[SIF_RESET_ARG_SIZE];
    const char *loader = LOADER;
    const char *p;
    char *out;
    for (p = image; *p; ++p)
        ;
    if ((p - image) + sizeof(LOADER) > sizeof(arg)) {
        scePrintf("too long parameter '%s'\n", image);
        return 0;
    }
    sceSifInitRpc(0);
    sceSifExitRpc();
    out = arg;
    while (*loader)
        *out++ = *loader++;
    while (*image)
        *out++ = *image++;
    *out = 0;
    return sceSifResetIop(arg, 0);
}
