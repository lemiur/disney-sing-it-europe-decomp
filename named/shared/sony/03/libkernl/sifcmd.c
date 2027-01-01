/* SIF transport and cache maintenance. Original sifcmd.c. */
#include "sif.h"
#include "hw.h"

enum { SYS_COUNT = 32, MAX_PACKET = 112, SEND_INTR = 1, SEND_WBACK = 4 };
static u_long128 _pckt_buffer[8] CACHE_ALIGNED;
static u_long128 _send_buffer[4] CACHE_ALIGNED;
static sceSifCmdCSData _csdata;
static int sif0_handleid;
static sceSifCmdDataTable _data_table;
static sceSifCmdData _sys_buffer[SYS_COUNT];
static u_int soft_reg[SYS_COUNT];
static int _cmd_init_check = 0;
static int _sceSifCmdIntrHdlr(int);

/* Update the software register selected by the IOP. */
static void _set_sreg(void *send, void *local)
{
    sceSifCmdSRData *packet = send;
    sceSifCmdDataTable *table = local;
    table->sreg[packet->rno] = packet->value;
}

/* Record the remote command buffer. */
static void _change_addr(void *send, void *local)
{
    sceSifCmdCSData *packet = send;
    sceSifCmdDataTable *table = local;
    table->obuffer = packet->newaddr;
}

/* Read an EE-side SIF software register. */
u_int sceSifGetSreg(int rno)
{
    return soft_reg[rno];
}

/* Update an EE-side SIF software register and return its new value. */
u_int sceSifSetSreg(int rno, u_int value)
{
    soft_reg[rno] = value;
    return value;
}

/* Return the command table shared by the SIF handlers. */
void *sceSifGetDataTable(void)
{
    return &_data_table;
}

/* Set up SIF0 through the EE DMA registers and exchange command buffer addresses. */
void sceSifInitCmd(void)
{
    int i;
    DIntr();
    if (_cmd_init_check) {
        EIntr();
        return;
    }
    _cmd_init_check = 1;
    _data_table.cpbuffer = UNCACHED(_pckt_buffer);
    _data_table.sbuffer = UNCACHED(_send_buffer);
    _data_table.obuffer = 0;
    _data_table.sysdata = _sys_buffer;
    _data_table.ssize = SYS_COUNT;
    _data_table.userdata = 0;
    _data_table.usize = 0;
    _data_table.sreg = soft_reg;
    for (i = 0; i < SYS_COUNT; i++) {
        _sys_buffer[i].func = 0;
        _sys_buffer[i].data = 0;
    }
    for (i = SYS_COUNT - 1; i >= 0; --i)
        soft_reg[i] = 0;
    _sys_buffer[0].func = _change_addr;
    _sys_buffer[0].data = &_data_table;
    _sys_buffer[1].func = _set_sreg;
    _sys_buffer[1].data = &_data_table;
    EIntr();
    /* D_STAT clears the pending bit on a write of one. Leave the other bits alone. */
    i = 1 << SIF0;
    FlushCache(0);
    if (READ_HW(D_STAT) & i)
        __asm__("sw %0,%1" : : "r"(i), "m"(*D_STAT) : "memory");
    if (!(READ_HW(D5_CHCR) & DMA_STR))
        sceSifSetDChain();
    sif0_handleid = AddDmacHandler(SIF0, _sceSifCmdIntrHdlr, 0);
    EnableDmac(SIF0);
    _data_table.obuffer = (void *)sceSifGetReg(SIF_CMD_ADDR);
    if (_data_table.obuffer) {
        _csdata.newaddr = _pckt_buffer;
        sceSifSendCmd(SIF_CHANGE_ADDR, &_csdata, sizeof(_csdata), 0, 0, 0);
        return;
    }
    while (!(sceSifGetReg(SIF_SMFLAG) & SIF_READY))
        ;
    _data_table.obuffer = (void *)sceSifGetReg(SIF_SUBADDR);
    sceSifSetReg(SIF_CMD_ADDR, (u_int)_data_table.obuffer);
    sceSifSetReg(SIF_CMD_TABLE, (u_int)&_data_table);
    _csdata.newaddr = _pckt_buffer;
    _csdata.chdr.opt = 0;
    sceSifSendCmd(SIF_INIT, &_csdata, sizeof(_csdata), 0, 0, 0);
}

/* Unhook SIF0 and allow another initialization. */
void sceSifExitCmd(void)
{
    DisableDmac(SIF0);
    RemoveDmacHandler(SIF0, sif0_handleid);
    _cmd_init_check = 0;
}

/* Replace the application table and return its previous base. */
sceSifCmdData *sceSifSetCmdBuffer(sceSifCmdData *buffer, int size)
{
    sceSifCmdData *old = _data_table.userdata;
    _data_table.userdata = buffer;
    _data_table.usize = size;
    return old;
}

/* Replace the system table and return its previous base. */
sceSifCmdData *sceSifSetSysCmdBuffer(sceSifCmdData *buffer, int size)
{
    sceSifCmdData *old = _data_table.sysdata;
    _data_table.sysdata = buffer;
    _data_table.ssize = size;
    return old;
}

/* Install the callback with its data and EE global pointer (special register). */
void sceSifAddCmdHandler(u_int command, sceSifCmdHandler handler, void *data)
{
    void *gp;
    if (command & SIF_SYS_CMD) {
        _data_table.sysdata[command & ~SIF_SYS_CMD].func = handler;
        _data_table.sysdata[command & ~SIF_SYS_CMD].data = data;
        __asm__("move %0,$gp" : "=r"(gp) : : "memory");
        _data_table.sysdata[command & ~SIF_SYS_CMD].gp = gp;
    } else {
        _data_table.userdata[command].func = handler;
        _data_table.userdata[command].data = data;
        __asm__("move %0,$gp" : "=r"(gp) : : "memory");
        _data_table.userdata[command].gp = gp;
    }
}

/* Disable a handler without modifying its saved context. */
void sceSifRemoveCmdHandler(u_int command)
{
    if (command & SIF_SYS_CMD)
        _data_table.sysdata[command & ~SIF_SYS_CMD].func = 0;
    else
        _data_table.userdata[command].func = 0;
}

/* Queue the optional payload before the interrupt-generating command. */
static u_int _sceSifSendCmd(u_int command, u_int mode, void *packet, int size,
                           void *from, void *to, int length)
{
    sceSifDmaData dma[2];
    sceSifCmdHdr *hdr = packet;
    int n;
    if (size < (int)sizeof(*hdr) || size > MAX_PACKET)
        return 0;
    n = 0;
    if (length > 0) {
        dma[n].data = (u_int)from;
        dma[n].addr = (u_int)to;
        dma[n].size = length;
        dma[n].mode = 0;
        hdr->dsize = length;
        hdr->daddr = (u_int)to;
        n++;
        if (mode & SEND_WBACK)
            sceSifWriteBackDCache(from, length);
    } else {
        hdr->dsize = 0;
        hdr->daddr = 0;
    }
    dma[n].data = (u_int)packet;
    dma[n].addr = (u_int)_data_table.obuffer;
    dma[n].size = size;
    hdr->psize = size;
    hdr->fcode = command;
    dma[n].mode = SIF_DMA_CMD;
    n++;
    sceSifWriteBackDCache(packet, size);
    if (mode & SEND_INTR)
        return isceSifSetDma(dma, n);
    return sceSifSetDma(dma, n);
}

/* Send a command from a thread. */
u_int sceSifSendCmd(u_int command, void *packet, int size, void *from, void *to, int length)
{
    return _sceSifSendCmd(command, 0, packet, size, from, to, length);
}

/* Send a command from interrupt context. */
u_int isceSifSendCmd(u_int command, void *packet, int size, void *from, void *to, int length)
{
    return _sceSifSendCmd(command, SEND_INTR, packet, size, from, to, length);
}

/* Exchange the EE global pointer around a command callback. The eekernel.h
   scopes in .mdebug each name oldgp. The second exchange leaves it in $2. */
#define CALL_HANDLER(handler, packet, entry) { \
    void *newgp = (entry).gp; \
    void *oldgp; \
    __asm__("move %0,$gp\n\tmove $gp,%1" : "=&r"(oldgp) : "r"(newgp) : "memory"); \
    handler(packet, (entry).data); \
    __asm__("move $2,$gp\n\tmove $gp,%0" : : "r"(oldgp) : "$2", "memory"); \
}

/* SIF0 interrupt. Copy whole quadwords, restart DMA and switch gp around
   the handler. EE sync and ei re-enable interrupts after the callback. */
static int _sceSifCmdIntrHdlr(int chan)
{
    u_long128 *p, buffer[MAX_PACKET / 16];
    sceSifCmdDataTable *pScdt = &_data_table;
    sceSifCmdHdr *pSch = pScdt->cpbuffer;
    sceSifCmdHandler f;
    int i, s;
    s = pSch->psize;
    if (!s)
        return 0;
    s = (s + 15) / 16;
    pSch->psize = 0;
    p = (u_long128 *)pSch;
    for (i = 0; i < s; ++i)
        buffer[i] = *p++;
    isceSifSetDChain();
    pSch = (sceSifCmdHdr *)buffer;
    if (pSch->fcode & SIF_SYS_CMD) {
        i = pSch->fcode & ~SIF_SYS_CMD;
        if (i < pScdt->ssize && (f = pScdt->sysdata[i].func))
            CALL_HANDLER(f, buffer, pScdt->sysdata[i]);
    } else {
        i = pSch->fcode;
        if (i < pScdt->usize && (f = pScdt->userdata[i].func))
            CALL_HANDLER(f, buffer, pScdt->userdata[i]);
    }
    __asm__("sync\n\tei");
    return 0;
}

/* EE assembly. Write back intersecting 64-byte lines, then groups of eight.
   The original has an explicit return before the compiler's epilogue. */
void sceSifWriteBackDCache(void *addr, int size)
{
    __asm__(
        ".set push\n.set noreorder\n"
        "lui    $25,0xffff\n"
        "ori    $25,$25,0xffc0\n"
        "blez   $5,4f\n"
        " addu  $10,$4,$5\n"
        "and    $8,$4,$25\n"
        "addiu  $10,$10,-1\n"
        "and    $9,$10,$25\n"
        "subu   $10,$9,$8\n"
        "srl    $11,$10,6\n"
        "addiu  $11,$11,1\n"
        "andi   $9,$11,7\n"
        "beqz   $9,2f\n"
        " srl   $10,$11,3\n"
        "1: sync\n"
        "cache  0x18,0($8)\n"
        "sync\n"
        "nop\n"
        "addiu  $9,$9,-1\n"
        "bgtz   $9,1b\n"
        " addiu $8,$8,64\n"
        "2: beqz $10,4f\n"
        "3: addiu $10,$10,-1\n"
        "sync\ncache 0x18,0($8)\n"
        "sync\ncache 0x18,64($8)\n"
        "sync\ncache 0x18,128($8)\n"
        "sync\ncache 0x18,192($8)\n"
        "sync\ncache 0x18,256($8)\n"
        "sync\ncache 0x18,320($8)\n"
        "sync\ncache 0x18,384($8)\n"
        "sync\ncache 0x18,448($8)\n"
        "sync\n"
        "bgtz   $10,3b\n"
        " addiu $8,$8,512\n"
        "4: jr  $31\n"
        " nop\n.set pop");
}
