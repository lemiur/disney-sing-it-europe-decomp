/* tty.c - EE kernel DECI2 terminal. */
#include "ee.h"
#include "kernel.h"
#include "tty.h"

#define TTY_PROTOCOL 0x210
#define TTY_BUFFER_SIZE 320
#define UNCACHED(p) ((char *)((unsigned int)(p) | 0x20000000))
enum { DECI_READ = 1, DECI_READDONE, DECI_WRITE, DECI_WRITEDONE };

static TTYINFO tinfo;
static char wbuf[TTY_BUFFER_SIZE] __attribute__((aligned(64)));
static char rbuf[TTY_BUFFER_SIZE] __attribute__((aligned(64)));

/* Reset the terminal's single receive queue. */
static CHQUEUE *QueueInit(int num)
{
    static CHQUEUE q;
    q.num = num;
    q.count = 0;
    q.rp = q.wp = q.buf;
    return &q;
}

/* Commit one byte and wrap the write cursor. */
static void QueuePeekWriteDone(CHQUEUE *q)
{
    q->count++;
    if (++q->wp == &q->buf[q->num])
        q->wp = q->buf;
}

/* Consume one byte and wrap the read cursor. */
static void QueuePeekReadDone(CHQUEUE *q)
{
    q->count--;
    if (++q->rp == &q->buf[q->num])
        q->rp = q->buf;
}

/* Transfer DECI2 packet fragments and queue completed input. */
static void sceTtyHandler(int event, int param, TTYINFO *ti)
{
    int n, sz;
    sceDeci2Hdr *deci;

    switch (event) {
    case DECI_READ:
    case DECI_READDONE:
        if (param) {
            if (ti->rlen + param > sizeof(rbuf))
                kprintf("TTY: packet size larger than expect\n");
            n = sceDeci2ExRecv(ti->s, ti->rptr + ti->rlen, param);
            if (n < 0)
                kprintf("TTY: receive error");
            ti->rlen += n;
        } else {
            deci = (sceDeci2Hdr *)ti->rptr;
            for (n = sizeof(TtyHeader); n < deci->len; n++) {
                *(char *)ti->rq->wp = ti->rptr[n];
                QueuePeekWriteDone(ti->rq);
            }
            ti->rlen = 0;
        }
        break;

    case DECI_WRITE:
        sz = sceDeci2ExSend(ti->s, ti->wptr, ti->wlen);
        if (sz < 0) {
            kprintf("TTY: send err %d\n", sz);
            ti->isSending = 0;
        } else {
            ti->wptr += sz;
            ti->wlen -= sz;
        }
        break;

    case DECI_WRITEDONE:
        if (ti->wlen)
            kprintf("TTY: err ti->wlen=%08x\n", ti->wlen);
        ti->isSending = 0;
        break;
    }
}

/* Send up to one packet, expanding line feeds to CR/LF. */
int sceTtyWrite(char *buf, int nbytes)
{
    int ret = 0, out = 0;
    char *tmp;
    int intr;
    TtyHeader *header;

    if (tinfo.isSending)
        return -1;
    intr = DIntr();
    tinfo.isSending = 1;
    tinfo.wptr = UNCACHED(wbuf);
    header = (TtyHeader *)tinfo.wptr;
    tmp = tinfo.wptr + sizeof(TtyHeader);
    while (nbytes--) {
        if (*buf == '\n') {
            *tmp++ = '\r';
            if (++out >= TTY_CAPACITY)
                break;
        }
        *tmp++ = *buf++;
        ret++;
        if (++out >= TTY_CAPACITY)
            break;
    }
    tinfo.wlen = out + sizeof(TtyHeader);
    header->deci.len = tinfo.wlen;
    if (sceDeci2ReqSend(tinfo.s, header->deci.dest) < 0) {
        tinfo.isSending = 0;
        if (intr)
            EIntr();
        return -1;
    }
    while (tinfo.isSending)
        sceDeci2Poll(tinfo.s);
    if (intr)
        EIntr();
    return ret;
}

/* Read through the first CR or LF. The compiler barrier keeps the count
 * load inside the wait for the DECI2 interrupt, without emitting code. */
int sceTtyRead(char *buf, int nbytes)
{
    int i;

    for (i = 0; i < nbytes; i++) {
        CHQUEUE *rq = tinfo.rq;

        /* The DECI2 callback commits input by updating the count. */
        do {
        } while (!rq->count);
        buf[i] = *(char *)tinfo.rq->rp;
        QueuePeekReadDone(tinfo.rq);
        if (buf[i] == '\n' || buf[i] == '\r')
            return i + 1;
    }
    return i;
}

/* Open the terminal and prepare the uncached packet buffers.
 * A compiler barrier separates socket publication from buffer setup. */
int sceTtyInit(void)
{
    TtyHeader *header;
    FlushCache(0);
    tinfo.s = sceDeci2Open(TTY_PROTOCOL, &tinfo, sceTtyHandler);
    /* Publish the socket to the callback before setting up the buffers. */
    if (tinfo.s < 0)
        return 0;

    tinfo.isSending = 0;
    tinfo.wlen = 0;
    tinfo.rlen = 0;
    tinfo.rptr = UNCACHED(rbuf);
    tinfo.wptr = UNCACHED(wbuf);
    header = (TtyHeader *)tinfo.wptr;
    header->deci.proto = TTY_PROTOCOL;
    header->deci.src = 'E';
    header->deci.dest = 'H';
    header->channel = 0;
    header->deci.rsvd = 0;
    tinfo.rq = QueueInit(TTY_CAPACITY);
    return 1;
}
