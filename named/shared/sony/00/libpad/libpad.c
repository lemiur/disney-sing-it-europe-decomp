#include "libpad.h"

static char __ps2_libinfo__[LIB_INFO_SIZE] = "PsIIlibpad  2800";
static int isInit = 0;
static int isWarning = 1;
static char *PadStateStr[] = {
    "DISCONNECT", "", "FINDCTP1", "", "", "EXECCMD", "STABLE", "ERROR"
};
static char *ReqStateStr[] = { "COMPLETE", "FAILED", "BUSY" };
static sceSifClientData padsif[2] ALIGNED;
static PadPort PadInfo[PAD_PORTS][PAD_SLOTS];
static PadOutput dma_iop_data[PAD_PORTS][PAD_SLOTS] ALIGNED;
static PadCommand buffer ALIGNED;
static int scePadGetModVersion(void);
static int scePadInit2(int mode);

#define PAD_RPC() sceSifCallRpc(padsif, PAD_RPC_COMMAND, 0, &buffer, sizeof(buffer), \
                                &buffer, sizeof(buffer), 0, 0)

/* Transfer one actuator update to alternating IOP slots. */
static int _send_to_iop(int port, int slot)
{
    sceSifDmaData dma[PAD_DMA_CAPACITY];
    PadOutput *out = PadInfo[port][slot].output;
    PadOutput *dest;
    u_int id = PadInfo[port][slot].dmaId;

    if (id && sceSifDmaStat(id) >= 0) {
        if (isWarning)
            scePrintf("libpad: sceSifSetDma faild\n");
        return 0;
    }
    out->frame++;
    dest = &PadInfo[port][slot].iop[out->frame & 1];
    SyncDCache(out, (u_char *)(out + 1) - 1);
    dma[0].addr = (u_int)dest;
    dma[0].data = (u_int)out;
    dma[0].size = sizeof(*out);
    dma[0].mode = 0;
    id = sceSifSetDma(dma, 1);
    if (!id) {
        if (isWarning)
            scePrintf("libpad: sceSifSetDma faild\n");
        return 0;
    }
    PadInfo[port][slot].dmaId = id;
    return 1;
}

/* Bind both pad services and check the PADMAN protocol version. */
int scePadInit(int mode)
{
    int delay, version;
    isInit = 1;
    for (;;) {
        sceSifBindRpc(&padsif[0], PAD_SERVICE, 0);
        if (padsif[0].serve)
            break;
        for (delay = PAD_BIND_DELAY; delay--; )
            ;
    }
    for (;;) {
        sceSifBindRpc(&padsif[1], PAD_SERVICE + 1, 0);
        if (padsif[1].serve)
            break;
        for (delay = PAD_BIND_DELAY; delay--; )
            ;
    }
    version = scePadGetModVersion();
    if ((version >> 8) != PAD_MAJOR) {
        if (isWarning) {
            scePrintf("libpad: Module version mismatch ");
            scePrintf("[libpad.a = %d.%d, padman.irx = %d.%d]\n",
                      PAD_MAJOR, PAD_MINOR, version >> 8, version & 255);
        }
        return 0;
    }
    return scePadInit2(mode);
}

/* Reset the port records and start the IOP driver. */
static int scePadInit2(int mode)
{
    int slot;
    for (slot = 0; slot < PAD_SLOTS; slot++) {
        PadInfo[0][slot].open = 0;
        PadInfo[0][slot].slot = 0;
        PadInfo[0][slot].port = 0;
        PadInfo[1][slot].open = 0;
        PadInfo[1][slot].slot = 0;
        PadInfo[1][slot].port = 0;
    }
    buffer.request.command = PAD_INIT;
    buffer.request.args.init.reserved = 0;
    if (PAD_RPC() < 0)
        return 0;
    return buffer.request.args.result;
}

/* Stop PADMAN and clear the initialized flag on success. */
int scePadEnd(void)
{
    buffer.request.command = PAD_END;
    if (PAD_RPC() < 0)
        return 0;
    if (buffer.request.args.result == 1)
        isInit = 0;
    return buffer.request.args.result;
}

/* Prepare both DMA frames and open a controller slot. */
int scePadPortOpen(int port, int slot, u_long128 *addr)
{
    int i;
    PadFrame *frame;
    PadOpenCommand *cmd;
    if ((u_int)addr & (CACHE_LINE - 1)) {
        if (isWarning)
            scePrintf("libpad: buffer addr is not 64 byte align. %08x\n", addr);
        return 0;
    }
    if (PadInfo[port][slot].open == 1) {
        if (isWarning)
            scePrintf("libpad: pad port is already open [%d][%d]\n", port, slot);
        return 0;
    }
    frame = (PadFrame *)addr;
    for (i = 0; i < PAD_DMA_COUNT; i++, frame++) {
        frame->frame = 0;
        frame->state = PAD_STATE_EXECCMD;
        frame->reqState = PAD_RSTAT_BUSY;
        frame->buttonReady = 0;
        memset(frame->data, 255, sizeof(frame->data));
        frame->length = 0;
    }
    cmd = &buffer.open;
    cmd->command = PAD_OPEN;
    cmd->port = port;
    cmd->slot = slot;
    cmd->addr = addr;
    if (PAD_RPC() < 0)
        return 0;
    PadInfo[port][slot].open = 1;
    PadInfo[port][slot].input = (PadFrame *)addr;
    PadInfo[port][slot].iop = cmd->iop;
    PadInfo[port][slot].output = &dma_iop_data[port][slot];
    PadInfo[port][slot].output->frame = 0;
    PadInfo[port][slot].dmaId = 0;
    return cmd->result;
}

/* Close an open controller slot. */
int scePadPortClose(int port, int slot)
{
    if (!PadInfo[port][slot].open)
        return 0;
    buffer.request.command = PAD_CLOSE;
    buffer.request.port = port;
    buffer.request.slot = slot;
    buffer.request.args.close.wait = 1;
    if (PAD_RPC() < 0)
        return 0;
    PadInfo[port][slot].open = 0;
    return buffer.request.args.result;
}

/* Synchronize both DMA buffers and select the more recent frame. */
static PadFrame *scePadGetDmaStr(int port, int slot)
{
    PadFrame *p = PadInfo[port][slot].input;
    int index;
    SyncDCache(p, (u_char *)(p + PAD_DMA_COUNT) - 1);
    index = p[0].frame < p[1].frame;
    return &p[index];
}

/* Get the latest frame number of an open pad. */
int scePadGetFrameCount(int port, int slot)
{
    if (!PadInfo[port][slot].open)
        return 0;
    return scePadGetDmaStr(port, slot)->frame;
}

/* Snapshot the input frame while interrupts are disabled. */
int scePadRead(int port, int slot, u_char *data)
{
    PadFrame frame, *p;
    int intr;
    if (!PadInfo[port][slot].open)
        return 0;
    intr = DIntr();
    p = &frame;
    memcpy(p, scePadGetDmaStr(port, slot), sizeof(*p));
    memcpy(data, p->data, p->length);
    if (intr == 1)
        EIntr();
    return p->length;
}

/* Report command execution while a stable pad has a pending request. */
int scePadGetState(int port, int slot)
{
    PadFrame *p;
    if (!PadInfo[port][slot].open)
        return PAD_STATE_CLOSED;
    p = scePadGetDmaStr(port, slot);
    if (p->state == PAD_STATE_STABLE) {
        if (p->reqState == PAD_RSTAT_BUSY)
            return PAD_STATE_EXECCMD;
    }
    return p->state;
}

/* Copy the printable pad state. */
void scePadStateIntToStr(int state, char *str)
{
    if (state >= 0 && state <= PAD_STATE_ERROR)
        strcpy(str, PadStateStr[state]);
    else
        strcpy(str, "");
}

/* Update the latest frame's request flag. */
static int scePadSetReqState(int port, int slot, int state)
{
    if (!PadInfo[port][slot].open)
        return 0;
    scePadGetDmaStr(port, slot)->reqState = state;
    return 1;
}

/* Read the request state of an open slot. */
int scePadGetReqState(int port, int slot)
{
    if (!PadInfo[port][slot].open)
        return 0;
    return scePadGetDmaStr(port, slot)->reqState;
}

/* Copy the request state. Original bound includes 3 despite three strings. */
void scePadReqIntToStr(int state, char *str)
{
    if (state >= 0 && state <= PAD_RSTAT_LIMIT)
        strcpy(str, ReqStateStr[state]);
    else
        strcpy(str, "");
}

/* Query an actuator descriptor or the number of actuators. */
int scePadInfoAct(int port, int slot, int act, int term)
{
    PadFrame *p;
    if (!PadInfo[port][slot].open)
        return 0;
    p = scePadGetDmaStr(port, slot);
    if (p->task != PAD_READY || p->modeState < PAD_MODE_READY)
        return 0;
    if (act >= p->actCount)
        return 0;
    if (act == -1)
        return p->actCount;
    switch (term) {
    case PAD_ACTFUNC: return p->act[act][0];
    case PAD_ACTSUB: return p->act[act][1];
    case PAD_ACTSIZE: return p->act[act][2];
    case PAD_ACTCURR: return p->act[act][3];
    }
    return 0;
}

/* Report the actuator combinations supported by the pad. */
int scePadInfoComb(int port, int slot, int comb, int offs)
{
    PadFrame *p;
    if (!PadInfo[port][slot].open)
        return 0;
    p = scePadGetDmaStr(port, slot);
    if (p->task != PAD_READY || p->modeState < PAD_MODE_READY)
        return 0;
    if (comb == -1)
        return p->combCount;
    if (comb >= p->combCount)
        return 0;
    switch (offs) {
    case -1: return p->comb[comb][0];
    case 0: return p->comb[comb][1];
    case 1: return p->comb[comb][2];
    case 2: return p->comb[comb][3];
    }
    return 0;
}

/* Query the current controller mode or an entry in its mode table. */
int scePadInfoMode(int port, int slot, int term, int offs)
{
    PadFrame *p;
    if (!PadInfo[port][slot].open)
        return 0;
    p = scePadGetDmaStr(port, slot);
    if (p->task != PAD_READY || p->reqState == PAD_RSTAT_BUSY)
        return 0;
    switch (term) {
    case PAD_MODECURID:
        if (p->modeId == PAD_MODE_CONFIG)
            return 0;
        return p->modeId >> 4;
    case PAD_MODECUREXID:
        if (p->modeState == 1)
            return 0;
        return p->modes[p->modeOffset];
    case PAD_MODECUROFFS:
        if (p->modeState == 1)
            return 0;
        return p->modeOffset;
    case PAD_MODETABLE:
        if (p->modeState == 1)
            return 0;
        if (offs == -1)
            return p->modeCount;
        if (offs < p->modeCount)
            return p->modes[offs];
    }
    return 0;
}

/* Select and optionally lock a main mode. */
int scePadSetMainMode(int port, int slot, int offs, int lock)
{
    buffer.request.command = PAD_SET_MODE;
    buffer.request.port = port;
    buffer.request.slot = slot;
    buffer.request.args.mode.offset = offs;
    buffer.request.args.mode.lock = lock;
    if (PAD_RPC() < 0)
        return 0;
    if (buffer.request.args.mode.result == 1)
        scePadSetReqState(port, slot, PAD_RSTAT_BUSY);
    return buffer.request.args.mode.result;
}

/* Send actuator values directly using the output DMA buffer. */
int scePadSetActDirect(int port, int slot, const u_char *data)
{
    PadOutput *out;
    int i;
    if (scePadGetDmaStr(port, slot)->task != PAD_READY)
        return 0;
    out = PadInfo[port][slot].output;
    for (i = 0; i < PAD_ACTUATORS; i++)
        out->direct[i] = data[i];
    out->command = PAD_DIRECT;
    out->size = PAD_ACTUATORS;
    if (_send_to_iop(port, slot) != 1)
        return 0;
    return 1;
}

/* Set the mapping of actuator control bytes. */
int scePadSetActAlign(int port, int slot, const u_char *data)
{
    int i;
    PadRequest *cmd = &buffer.request;
    cmd->command = PAD_ALIGN;
    cmd->port = port;
    cmd->slot = slot;
    for (i = 0; i < PAD_ACTUATORS; i++)
        cmd->args.align.data[i] = data[i];
    if (sceSifCallRpc(padsif, PAD_RPC_COMMAND, 0, cmd, sizeof(*cmd), cmd, sizeof(*cmd), 0, 0) < 0)
        return 0;
    if (cmd->args.align.result == 1)
        scePadSetReqState(port, slot, PAD_RSTAT_BUSY);
    return cmd->args.align.result;
}

/* Assemble the supported button mask from the pad's little-endian bytes. */
static int scePadGetButtonMask(int port, int slot)
{
    PadFrame *p;
    if (!PadInfo[port][slot].open)
        return 0;
    p = scePadGetDmaStr(port, slot);
    if (p->task != PAD_READY)
        return 0;
    if (p->modeState < PAD_MODE_READY || p->model < 2)
        return 0;
    return p->mask[0] + ((u_long)p->mask[1] << 8) +
           ((u_long)p->mask[2] << 16) + ((u_long)p->mask[3] << 24);
}

/* Choose which buttons return pressure readings. */
static int scePadSetButtonInfo(int port, int slot, int mask)
{
    buffer.request.command = PAD_SET_BUTTON;
    buffer.request.port = port;
    buffer.request.slot = slot;
    buffer.request.args.button.mask = mask;
    if (PAD_RPC() < 0)
        return 0;
    if (buffer.request.args.button.result == 1)
        scePadSetReqState(port, slot, PAD_RSTAT_BUSY);
    return buffer.request.args.button.result;
}

/* Test for full pressure support. */
int scePadInfoPressMode(int port, int slot)
{
    if (!PadInfo[port][slot].open)
        return 0;
    return scePadGetButtonMask(port, slot) == PAD_PRESS_MASK;
}

/* Request pressure data for all buttons. */
int scePadEnterPressMode(int port, int slot)
{
    if (!PadInfo[port][slot].open)
        return 0;
    return scePadSetButtonInfo(port, slot, PAD_PRESS_ALL);
}

/* Disable pressure data. */
int scePadExitPressMode(int port, int slot)
{
    if (!PadInfo[port][slot].open)
        return 0;
    return scePadSetButtonInfo(port, slot, 0);
}

/* Send per-button reference values. */
static int scePadSetVrefParam(int port, int slot, const u_char *data)
{
    buffer.request.command = PAD_VREF;
    buffer.request.port = port;
    buffer.request.slot = slot;
    memcpy(buffer.request.args.vref.data, data, PAD_BUTTONS);
    if (PAD_RPC() < 0)
        return 0;
    if (buffer.request.args.vref.result == 1)
        scePadSetReqState(port, slot, PAD_RSTAT_BUSY);
    return buffer.request.args.vref.result;
}

/* Get the port count. */
static int scePadGetPortMax(void)
{
    buffer.request.command = PAD_MAX_PORT;
    if (PAD_RPC() < 0)
        return 0;
    return buffer.request.args.result;
}

/* Get the slot count on one port. */
int scePadGetSlotMax(int port)
{
    buffer.request.command = PAD_MAX_SLOT;
    buffer.request.port = port;
    if (PAD_RPC() < 0)
        return 0;
    return buffer.request.args.result;
}

/* Get the PADMAN module version. */
static int scePadGetModVersion(void)
{
    buffer.request.command = PAD_VERSION;
    if (PAD_RPC() < 0)
        return 0;
    return buffer.request.args.result;
}

/* Set the IOP warning level. */
int scePadSetWarningLevel(int level)
{
    buffer.request.command = PAD_WARNING;
    buffer.request.port = level;
    if (PAD_RPC() < 0)
        return 0;
    return buffer.request.slot;
}
