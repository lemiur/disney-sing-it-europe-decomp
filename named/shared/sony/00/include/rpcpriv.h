#ifndef RPCPRIV_H
#define RPCPRIV_H
#include "sif.h"
/* Types from sifrpc.c. Constant names are ours. RPC packets occupy one cache line. */
#define RPC_INIT  0x80000002
#define RPC_END   0x80000008
#define RPC_BIND  0x80000009
#define RPC_CALL  0x8000000a
#define RPC_RDATA 0x8000000c
enum { RPC_INDEX_SHIFT = 16, RPC_BUSY = 1, RPC_INDEXED = 4, RPC_COUNT = 32, RPC_RETRY = 2048 };
enum { RPC_NO_PACKET = -1, RPC_SEND_FAILED = -2, RPC_NO_SEMA = -3 };
typedef struct {
    u_int request, opt0, opt1, opt2, opt3;
} _enddata;

typedef struct {
    u_int command;
} _binddata;

typedef struct {
    void *src, *dest;
    int size;
} _rdata;

typedef struct {
    u_int fno;
    int ssize;
    void *receive;
    int rsize, mode;
    sceSifServeData *serve;
} _calldata;

typedef struct {
    u_int fno;
    sceSifServeData *serve;
} _canceldata;

typedef struct {
    sceSifCmdHdr chdr;
    u_int status;
    void *paddr;
    u_int pid;
    sceSifRpcData *client;
    union {
        u_int dummy[8]; /* Original name of the full payload in the type record. */
        _enddata end;
        _binddata bind;
        _calldata call;
        _canceldata cancel;
        _rdata rdata;
    } type;
} _sceRpcPacket;

typedef struct {
    u_int idkey;
    _sceRpcPacket *sys_buffer;
    int ssize;
    _sceRpcPacket *user_buffer;
    int usize;
    _sceRpcPacket *free_buffer;
    int fsize;
    _sceRpcPacket *free_buffer2;
    int fsize2, findex;
    sceSifQueueData *qdata;
} _sceRpcDataTable;
#endif
