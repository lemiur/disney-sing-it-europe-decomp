/* sifcmd.c (.mdebug 121). Command handlers and software registers. */
#include "sif.h"

static sceSifCmdDataTable _data_table;
static u_int soft_reg[SIF_SREG_COUNT];

/* Apply a software-register update sent by the IOP. */
static void _set_sreg(void *send, void *local)
{
    sceSifCmdSRData *packet = send;
    sceSifCmdDataTable *table = local;
    table->sreg[packet->rno] = packet->value;
}

/* Change the destination of subsequent commands. */
static void _change_addr(void *send, void *local)
{
    sceSifCmdCSData *packet = send;
    sceSifCmdDataTable *table = local;
    table->obuffer = packet->newaddr;
}

/* Read one of the local SIF registers. */
u_int sceSifGetSreg(int rno)
{
    return soft_reg[rno];
}

/* Write a register and return its new value. */
u_int sceSifSetSreg(int rno, u_int value)
{
    return soft_reg[rno] = value;
}

/* Return the shared command state. */
void *sceSifGetDataTable(void)
{
    return &_data_table;
}
