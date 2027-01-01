/* SIF remote procedure calls. */
#include "rpcpriv.h"

static int _sceSifInitCheck = 0;
static _sceRpcPacket _packet_buffer[RPC_COUNT] ALIGNED;
static _sceRpcPacket _free_buffer[RPC_COUNT] ALIGNED;
static _sceRpcPacket _free_buffer2[RPC_COUNT] ALIGNED;
static _sceRpcDataTable _data_table;
static void _request_end(void *, void *);
static void _request_bind(void *, void *);
static void _request_call(void *, void *);
static void _request_rdata(void *, void *);

/* Register the RPC command handlers and synchronize with the IOP. */
void sceSifInitRpc(u_int mode)
{
    DIntr();
    if (_sceSifInitCheck) {
        EIntr();
        return;
    }
    _sceSifInitCheck = 1;
    EIntr();
    sceSifInitCmd();
    DIntr();
    _data_table.sys_buffer = UNCACHED(_packet_buffer);
    _data_table.ssize = RPC_COUNT;
    _data_table.user_buffer = 0;
    _data_table.usize = 0;
    _data_table.free_buffer = UNCACHED(_free_buffer);
    _data_table.fsize = RPC_COUNT;
    _data_table.free_buffer2 = UNCACHED(_free_buffer2);
    _data_table.fsize2 = RPC_COUNT;
    _data_table.findex = 0;
    _data_table.idkey = 1;
    sceSifAddCmdHandler(RPC_END, _request_end, &_data_table);
    sceSifAddCmdHandler(RPC_BIND, _request_bind, &_data_table);
    sceSifAddCmdHandler(RPC_CALL, _request_call, &_data_table);
    sceSifAddCmdHandler(RPC_RDATA, _request_rdata, &_data_table);
    EIntr();

    if (sceSifGetReg(RPC_INIT))
        return;
    {
        sceSifCmdSRData *p = (sceSifCmdSRData *)&_packet_buffer[1];
        p->chdr.opt = 1;
        sceSifSendCmd(RPC_INIT, p, sizeof(p->chdr), 0, 0, 0);
    }
    while (!sceSifGetSreg(0))
        ;
    sceSifSetReg(RPC_INIT, 1);
}

/* Shut down the command layer and allow another initialization. */
void sceSifExitRpc(void)
{
    sceSifExitCmd();
    _sceSifInitCheck = 0;
}

/* Reserve an idle packet and assign its serial number under interrupt lock. */
static _sceRpcPacket *_sceRpcGetPacket(_sceRpcDataTable *table)
{
    int i;
    u_int id;
    _sceRpcPacket *p;
    DIntr();
    p = table->sys_buffer;
    for (i = 0; i < table->ssize; i++, p++) {
        if (!(p->status & RPC_BUSY)) {
            p->status = (i << RPC_INDEX_SHIFT) | RPC_INDEXED | RPC_BUSY;
            /* When ID 1 is issued, advance the counter once more. */
            if (++table->idkey == 1)
                id = table->idkey++;
            else
                id = table->idkey;
            p->paddr = p;
            p->pid = id;
            EIntr();
            return p;
        }
    }
    EIntr();
    return 0;
}

/* Release the packet and invalidate its serial number. */
static void _sceRpcFreePacket(_sceRpcPacket *p)
{
    p->status &= ~RPC_BUSY;
    p->pid = 0;
}

/* Cycle through the shared reply pool. */
static _sceRpcPacket *_sceRpcGetFPacket(_sceRpcDataTable *table)
{
    table->findex %= table->fsize;
    return &table->free_buffer[table->findex++];
}

/* Select the peer's reply slot, falling back to the shared pool. */
static _sceRpcPacket *_sceRpcGetFPacket2(_sceRpcDataTable *table, int index)
{
    if (index < 0 || index >= table->fsize2)
        return _sceRpcGetFPacket(table);
    return &table->free_buffer2[index];
}

/* Complete the client operation. SetGp uses EE assembly around the callback. */
static void _request_end(void *send, void *local)
{
    _sceRpcPacket *p = send;
    sceSifClientData *client;
    sceSifRpcData *rpc;
    void *gp;
    switch (p->type.end.request) {
    case RPC_CALL:
        client = (sceSifClientData *)p->client;
        if (client->func) {
            gp = SetGp(client->gp);
            client->func(client->para);
            SetGp(gp);
        }
        break;
    case RPC_RDATA:
        break;
    case RPC_BIND:
        client = (sceSifClientData *)p->client;
        client->serve = (sceSifServeData *)p->type.end.opt0;
        client->buff = (void *)p->type.end.opt1;
        break;
    }
    rpc = p->client;
    if (rpc->tid >= 0)
        iSignalSema(rpc->tid);
    _sceRpcFreePacket(rpc->paddr);
    rpc->paddr = 0;
}

/* Retry a data reply from the timer interrupt. */
static u_long _alarm_rdata(int id, u_long settime, u_long calltime, void *arg, void *addr)
{
    _sceRpcPacket *p = arg;
    return isceSifSendCmd(RPC_END, p, sizeof(*p), (void *)p->type.end.opt0,
                          (void *)p->type.end.opt1, (int)p->type.end.opt2)
        ? 0 : RPC_RETRY;
}

/* Return the requested data and arrange a retry if the queue is full. */
static void _request_rdata(void *send, void *local)
{
    _sceRpcPacket *p = send;
    _sceRpcDataTable *table = local;
    _sceRpcPacket *reply;
    if (p->status & RPC_INDEXED)
        reply = _sceRpcGetFPacket2(table, p->status >> RPC_INDEX_SHIFT);
    else
        reply = _sceRpcGetFPacket(table);
    reply->paddr = p->paddr;
    reply->client = p->client;
    reply->type.end.request = RPC_RDATA;
    reply->type.end.opt0 = (u_int)p->type.rdata.src;
    reply->type.end.opt1 = (u_int)p->type.rdata.dest;
    reply->type.end.opt2 = p->type.rdata.size;
    if (!isceSifSendCmd(RPC_END, reply, sizeof(*reply),
                        p->type.rdata.src, p->type.rdata.dest, p->type.rdata.size))
        iSetTimerAlarm(RPC_RETRY, _alarm_rdata, reply);
}

/* Request a transfer from the other processor. */
int sceSifGetOtherData(sceSifReceiveData *rd, void *src, void *dest, int size, u_int mode)
{
    sceSemaParam sema;
    _sceRpcPacket *p = _sceRpcGetPacket(&_data_table);
    if (!p)
        return RPC_NO_PACKET;
    rd->rpcd.paddr = p;
    rd->rpcd.pid = p->pid;
    p->type.rdata.src = src;
    p->type.rdata.dest = dest;
    p->type.rdata.size = size;
    p->paddr = p;
    p->client = &rd->rpcd;

    if (!(mode & SIF_RPC_M_NOWAIT)) {
        sema.initCount = 0;
        sema.maxCount = 1;
        rd->rpcd.tid = CreateSema(&sema);
        if (rd->rpcd.tid < 0) {
            _sceRpcFreePacket(p);
            return RPC_NO_SEMA;
        }
        if (!sceSifSendCmd(RPC_RDATA, p, sizeof(*p), 0, 0, 0)) {
            _sceRpcFreePacket(p);
            DeleteSema(rd->rpcd.tid);
            return RPC_SEND_FAILED;
        }
        WaitSema(rd->rpcd.tid);
        DeleteSema(rd->rpcd.tid);
    } else {
        rd->rpcd.tid = -1;
        if (!sceSifSendCmd(RPC_RDATA, p, sizeof(*p), 0, 0, 0)) {
            _sceRpcFreePacket(p);
            return RPC_SEND_FAILED;
        }
    }
    return 0;
}

/* Find the first server with this command number on any queue. */
static sceSifServeData *_search_svdata(u_int command, _sceRpcDataTable *table)
{
    sceSifQueueData *q;
    sceSifServeData *s;
    for (q = table->qdata; q; q = q->next)
        for (s = q->link; s; s = s->link)
            if (s->command == command)
                return s;
    return 0;
}

/* Retry delivery of a bind reply. */
static u_long _alarm_bind(int id, u_long settime, u_long calltime, void *arg, void *addr)
{
    _sceRpcPacket *p = arg;
    return isceSifSendCmd(RPC_END, p, sizeof(*p), 0, 0, 0) ? 0 : RPC_RETRY;
}

/* Answer a bind request with the server address and input buffer. */
static void _request_bind(void *send, void *local)
{
    _sceRpcPacket *p = send;
    _sceRpcDataTable *table = local;
    _sceRpcPacket *reply = _sceRpcGetFPacket(table);
    sceSifServeData *s;
    reply->paddr = p->paddr;
    reply->client = p->client;
    reply->type.end.request = RPC_BIND;
    s = _search_svdata(p->type.bind.command, table);
    if (!s) {
        reply->type.end.opt0 = 0;
        reply->type.end.opt1 = 0;
    } else {
        reply->type.end.opt0 = (u_int)s;
        reply->type.end.opt1 = (u_int)s->buff;
    }
    if (!isceSifSendCmd(RPC_END, reply, sizeof(*reply), 0, 0, 0))
        iSetTimerAlarm(RPC_RETRY, _alarm_bind, reply);
}

/* Bind a client to a remote service, optionally waiting for its reply. */
int sceSifBindRpc(sceSifClientData *client, u_int id, u_int mode)
{
    sceSemaParam sema;
    _sceRpcPacket *p;
    client->command = 0;
    client->serve = 0;
    p = _sceRpcGetPacket(&_data_table);
    if (!p)
        return RPC_NO_PACKET;
    client->rpcd.paddr = p;
    client->rpcd.pid = p->pid;
    p->type.bind.command = id;
    p->paddr = p;
    p->client = &client->rpcd;

    if (!(mode & SIF_RPC_M_NOWAIT)) {
        sema.initCount = 0;
        sema.maxCount = 1;
        client->rpcd.tid = CreateSema(&sema);
        if (client->rpcd.tid < 0) {
            _sceRpcFreePacket(p);
            return RPC_NO_SEMA;
        }
        if (!sceSifSendCmd(RPC_BIND, p, sizeof(*p), 0, 0, 0)) {
            _sceRpcFreePacket(p);
            DeleteSema(client->rpcd.tid);
            return RPC_SEND_FAILED;
        }
        WaitSema(client->rpcd.tid);
        DeleteSema(client->rpcd.tid);
    } else {
        client->rpcd.tid = -1;
        if (!sceSifSendCmd(RPC_BIND, p, sizeof(*p), 0, 0, 0)) {
            _sceRpcFreePacket(p);
            return RPC_SEND_FAILED;
        }
    }
    return 0;
}

/* Append a pending call and wake the server thread if idle. */
static void _request_call(void *send, void *local)
{
    _sceRpcPacket *p = send;
    sceSifServeData *s = p->type.call.serve;
    sceSifQueueData *q = s->base;
    if (!q->start) {
        q->start = s;
        q->end = s;
    } else {
        q->end->next = s;
        q->end = s;
    }
    s->paddr = p->paddr;
    s->client = (sceSifClientData *)p->client;
    s->fno = p->type.call.fno;
    s->size = p->type.call.ssize;
    s->receive = p->type.call.receive;
    s->rsize = p->type.call.rsize;
    s->rmode = p->type.call.mode;
    s->rid = p->status;
    if (q->key >= 0 && !q->active)
        iWakeupThread(q->key);
}

/* Dispatch a call. The EE GP register is saved for the end function. */
int sceSifCallRpc(sceSifClientData *client, u_int fno, u_int mode,
                  void *send, int size, void *receive, int rsize,
                  sceSifEndFunc end, void *para)
{
    sceSemaParam sema;
    _sceRpcPacket *p = _sceRpcGetPacket(&_data_table);
    if (!p)
        return RPC_NO_PACKET;
    client->rpcd.paddr = p;
    client->rpcd.pid = p->pid;
    client->func = end;
    client->para = para;
    client->gp = GetGp();
    p->type.call.fno = fno;
    p->type.call.ssize = size;
    p->type.call.receive = receive;
    p->type.call.rsize = rsize;
    p->paddr = p;
    p->client = &client->rpcd;
    p->type.call.serve = client->serve;

    if (!(mode & SIF_RPC_M_NOWBDC)) {
        if (send == receive)
            sceSifWriteBackDCache(send, size < rsize ? rsize : size);
        else {
            if (size > 0)
                sceSifWriteBackDCache(send, size);
            if (rsize > 0)
                sceSifWriteBackDCache(receive, rsize);
        }
    }
    if (mode & SIF_RPC_M_NOWAIT) {
        if (!end)
            p->type.call.mode = 0;
        else
            p->type.call.mode = 1;
        client->rpcd.tid = -1;
        if (!sceSifSendCmd(RPC_CALL, p, sizeof(*p), send, client->buff, size)) {
            _sceRpcFreePacket(p);
            return RPC_SEND_FAILED;
        }
    } else {
        sema.initCount = 0;
        sema.maxCount = 1;
        client->rpcd.tid = CreateSema(&sema);
        if (client->rpcd.tid < 0) {
            _sceRpcFreePacket(p);
            return RPC_NO_SEMA;
        }
        p->type.call.mode = 1;
        if (!sceSifSendCmd(RPC_CALL, p, sizeof(*p), send, client->buff, size)) {
            DeleteSema(client->rpcd.tid);
            _sceRpcFreePacket(p);
            return RPC_SEND_FAILED;
        }
        WaitSema(client->rpcd.tid);
        DeleteSema(client->rpcd.tid);
    }
    return 0;
}

/* Check both ownership and the busy flag, since packets are reused. */
int sceSifCheckStatRpc(sceSifRpcData *rpc)
{
    _sceRpcPacket *p = rpc->paddr;
    if (!p || rpc->pid != p->pid || !(p->status & RPC_BUSY))
        return 0;
    return 1;
}

/* Attach an empty service queue to the global list. */
void sceSifSetRpcQueue(sceSifQueueData *q, int key)
{
    sceSifQueueData *tail;
    DIntr();
    q->key = key;
    q->active = 0;
    q->link = 0;
    q->start = 0;
    q->end = 0;
    q->next = 0;
    if (!_data_table.qdata)
        _data_table.qdata = q;
    else {
        tail = _data_table.qdata;
        while (tail->next)
            tail = tail->next;
        tail->next = q;
    }
    EIntr();
}

/* Add a server to the queue's service list. */
void sceSifRegisterRpc(sceSifServeData *s, u_int id, sceSifRpcFunc func,
                       void *buff, sceSifRpcFunc cfunc, void *cbuff, sceSifQueueData *q)
{
    sceSifServeData *tail;
    DIntr();
    s->command = id;
    s->func = func;
    s->buff = buff;
    s->cfunc = cfunc;
    s->cbuff = cbuff;
    s->next = 0;
    s->link = 0;
    s->base = q;
    if (!q->link)
        q->link = s;
    else {
        tail = q->link;
        while (tail->link)
            tail = tail->link;
        tail->link = s;
    }
    EIntr();
}

/* Unlink a service and return the list entry at which it was found. */
sceSifServeData *sceSifRemoveRpc(sceSifServeData *s, sceSifQueueData *q)
{
    sceSifServeData *cur;
    DIntr();
    cur = q->link;
    if (cur == s)
        q->link = cur->link;
    else {
        while (cur) {
            if (cur->link == s) {
                cur->link = s->link;
                break;
            }
            cur = cur->link;
        }
    }
    EIntr();
    return cur;
}

/* Detach a server queue under interrupt lock. */
sceSifQueueData *sceSifRemoveRpcQueue(sceSifQueueData *q)
{
    sceSifQueueData *cur;
    DIntr();
    cur = _data_table.qdata;
    if (cur == q)
        _data_table.qdata = cur->next;
    else {
        while (cur) {
            if (cur->next == q) {
                cur->next = q->next;
                break;
            }
            cur = cur->next;
        }
    }
    EIntr();
    return cur;
}

/* Pop the head request or mark the queue idle. */
sceSifServeData *sceSifGetNextRequest(sceSifQueueData *q)
{
    sceSifServeData *s;
    DIntr();
    s = q->start;
    if (!s)
        q->active = 0;
    else {
        q->active = 1;
        q->start = s->next;
    }
    EIntr();
    return s;
}

/* Run a server function and return its result by command or direct DMA. */
void sceSifExecRequest(sceSifServeData *s)
{
    sceSifDmaData dma[2];
    _sceRpcPacket *p;
    void *result;
    int size = 0, count, delay;
    u_int id;

    result = s->func(s->fno, s->buff, s->size);
    if (result)
        size = s->rsize;
    if (s->size > 0)
        sceSifWriteBackDCache(s->buff, s->size);
    if (size > 0)
        sceSifWriteBackDCache(result, size);

    DIntr();
    if (s->rid & RPC_INDEXED)
        p = _sceRpcGetFPacket2(&_data_table, s->rid >> RPC_INDEX_SHIFT);
    else
        p = _sceRpcGetFPacket(&_data_table);
    EIntr();
    p->client = (sceSifRpcData *)s->client;
    p->type.end.request = RPC_CALL;
    if (s->rmode) {
        while (!sceSifSendCmd(RPC_END, p, sizeof(*p), result, s->receive, size))
            ;
    } else {
        p->pid = 0;
        p->status = 0;
        count = 0;
        if (size > 0) {
            dma[count].data = (u_int)result;
            dma[count].addr = (u_int)s->receive;
            dma[count].size = size;
            dma[count].mode = 0;
            count++;
        }
        dma[count].data = (u_int)p;
        dma[count].addr = (u_int)s->paddr;
        dma[count].size = sizeof(*p);
        dma[count].mode = 0;
        count++;
        do {
            id = sceSifSetDma(dma, count);
            if (!id)
                for (delay = SIF_RETRY_DELAY; delay--; )
                    ;
        } while (!id);
    }
}

/* Drain the request queue and sleep until a new request arrives. */
void sceSifRpcLoop(sceSifQueueData *q)
{
    sceSifServeData *s;
    for (;;) {
        while ((s = sceSifGetNextRequest(q)) != 0)
            sceSifExecRequest(s);
        SleepThread();
    }
}
