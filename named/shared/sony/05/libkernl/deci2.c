#include "kernel.h"

enum {
    DECI_OPEN = 1, DECI_CLOSE, DECI_REQ_SEND, DECI_POLL,
    DECI_GRP_OPEN = 0x20, DECI_GRP_CLOSE,
    DECI_EX_RECV = -5, DECI_EX_SEND = -6, DECI_EX_REQ_SEND = -7,
    DECI_EX_LOCK = -8, DECI_EX_UNLOCK = -9, DECI_KPUTS = 0x10
};

static char userarea[36];

/* Register a protocol and pass the kernel an uncached work area. */
int sceDeci2Open(unsigned short protocol, void *opt, void (*handler)())
{
    u_int args[4];
    args[0] = protocol;
    args[1] = (u_int)opt;
    args[2] = (u_int)handler;
    args[3] = (u_int)userarea | UNCACHED_SEG;
    return Deci2Call(DECI_OPEN, args);
}

/* Close a protocol socket. */
int sceDeci2Close(int s)
{
    u_int args[1];
    args[0] = s;
    return Deci2Call(DECI_CLOSE, args);
}

/* Request transmission to a debug station. */
int sceDeci2ReqSend(int s, char dest)
{
    u_int args[2];
    args[0] = s;
    args[1] = dest;
    return Deci2Call(DECI_REQ_SEND, args);
}

/* Service pending socket events. */
void sceDeci2Poll(int s)
{
    u_int args[1];
    args[0] = s;
    Deci2Call(DECI_POLL, args);
}

/* Register a handler for a protocol group. */
int sceDeci2GrpOpen(unsigned char grp, void *opt, int (*handler)())
{
    u_int args[5];  /* Debug bounds are 0..4, only three words are set. */
    args[0] = grp;
    args[1] = (u_int)opt;
    args[2] = (u_int)handler;
    return Deci2Call(DECI_GRP_OPEN, args);
}

/* Unregister the group. */
int sceDeci2GrpClose(int g)
{
    u_int args[1];
    args[0] = g;
    return Deci2Call(DECI_GRP_CLOSE, args);
}

/* Read pending packet data in a handler. */
int sceDeci2ExRecv(int s, void *buf, u_short len)
{
    u_int args[3];
    args[0] = s;
    args[1] = (u_int)buf;
    args[2] = len;
    return Deci2Call(DECI_EX_RECV, args);
}

/* Supply packet data from a handler. */
int sceDeci2ExSend(int s, void *buf, u_short len)
{
    u_int args[3];
    args[0] = s;
    args[1] = (u_int)buf;
    args[2] = len;
    return Deci2Call(DECI_EX_SEND, args);
}

/* Request another transmission from a handler. */
int sceDeci2ExReqSend(int s, char dest)
{
    u_int args[2];
    args[0] = s;
    args[1] = dest;
    return Deci2Call(DECI_EX_REQ_SEND, args);
}

/* Lock the socket in a handler. */
int sceDeci2ExLock(int s)
{
    u_int args[1];
    args[0] = s;
    return Deci2Call(DECI_EX_LOCK, args);
}

/* Release the handler's socket lock. */
int sceDeci2ExUnLock(int s)
{
    u_int args[1];
    args[0] = s;
    return Deci2Call(DECI_EX_UNLOCK, args);
}

/* Print through the kernel debug channel. */
int kputs(char *str)
{
    u_int args[1];
    args[0] = (u_int)str;
    return Deci2Call(DECI_KPUTS, args);
}
