#ifndef TTY_H
#define TTY_H

/* tty.c types from the executable's STABS records. */
#define TTY_CAPACITY 256
typedef struct {
    unsigned short len, rsvd, proto;
    unsigned char src, dest;
} sceDeci2Hdr;

typedef struct {
    int num, count;
    void *rp, *wp;
    char buf[TTY_CAPACITY];
} CHQUEUE;

typedef struct {
    int s;
    unsigned int wlen, rlen, isSending;
    char *wptr, *rptr;
    CHQUEUE *rq;
} TTYINFO;

/* Our name for the DECI2 header followed by the TTY channel word. */
typedef struct {
    sceDeci2Hdr deci;
    unsigned int channel;
} TtyHeader;

int sceDeci2Open(unsigned short proto, void *arg, void (*handler)(int, int, TTYINFO *));
int sceDeci2ExRecv(int s, void *buf, unsigned short size);
int sceDeci2ExSend(int s, void *buf, unsigned short size);
int sceDeci2ReqSend(int s, char dest);
int sceDeci2Poll(int s);
#endif
