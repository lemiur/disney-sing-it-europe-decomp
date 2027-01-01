/* IOP heap RPC client. Original iopheap.c. */
#include "sif.h"

enum { HEAP_SERVER = 0x80000003, HEAP_ALLOC = 1, HEAP_FREE, HEAP_LOAD,
       HEAP_ALLOC_SYS, HEAP_SIZE, HEAP_MAX_FREE, HEAP_TOTAL_FREE, HEAP_TOP, HEAP_BLOCK_SIZE };
static int _bind = -1;
static sceSifClientData cd CACHE_ALIGNED;
static u_int rdata[HEAP_WORDS] CACHE_ALIGNED;
static u_int sdata[HEAP_WORDS] CACHE_ALIGNED;
static _sceLoadIHData _lih_data CACHE_ALIGNED;

/* Wait for the IOP memory server, allowing a delay between binds. */
int sceSifInitIopHeap(void)
{
    int delay;
    for (;;) {
        if (sceSifBindRpc(&cd, HEAP_SERVER, 0) < 0)
            return -1;
        if (cd.serve) {
            _bind = 0;
            break;
        }
        for (delay = BIND_DELAY; delay--; )
            ;
    }
    return 0;
}

/* Request an unplaced IOP allocation. */
void *sceSifAllocIopHeap(u_int size)
{
    if (_bind < 0)
        return 0;
    sdata[0] = size;
    if (sceSifCallRpc(&cd, HEAP_ALLOC, 0, sdata, sizeof(size), rdata, sizeof(rdata[0]), 0, 0) < 0)
        return 0;
    return (void *)rdata[0];
}

/* Allocate using the supplied placement policy and address. */
void *sceSifAllocSysMemory(int type, u_int size, void *addr)
{
    _sceAllocSMData *p;
    if (_bind < 0)
        return 0;
    p = (_sceAllocSMData *)sdata;
    p->heap_size = size;
    p->alloc_type = type;
    p->addr = addr;
    if (sceSifCallRpc(&cd, HEAP_ALLOC_SYS, 0, p, sizeof(*p), rdata, sizeof(rdata[0]), 0, 0) < 0)
        return 0;
    return (void *)rdata[0];
}

/* Free a system allocation and return the IOP result. */
int sceSifFreeSysMemory(void *addr)
{
    if (_bind < 0)
        return 0;
    sdata[0] = (u_int)addr;
    if (sceSifCallRpc(&cd, HEAP_FREE, 0, sdata, sizeof(addr), rdata, sizeof(rdata[0]), 0, 0) < 0)
        return -1;
    return rdata[0];
}

/* Release an IOP heap block. */
int sceSifFreeIopHeap(void *addr)
{
    return sceSifFreeSysMemory(addr);
}

/* Send a destination address and a bounded file name to the heap server. */
int sceSifLoadIopHeap(const char *name, void *addr)
{
    int i;
    if (_bind < 0)
        return 0;
    for (i = 0; i < HEAP_PATH; ++i)
        if (!(_lih_data.name[i] = name[i]))
            break;
    if (i == HEAP_PATH) {
        i--;
        _lih_data.name[i] = 0;
    }
    _lih_data.load_addr = addr;
    _lih_data.name[HEAP_PATH - 1] = 0;
    if (sceSifCallRpc(&cd, HEAP_LOAD, 0, &_lih_data, i + sizeof(addr) + 1,
                      rdata, sizeof(rdata[0]), 0, 0) < 0)
        return -1;
    return rdata[0];
}

/* Query the total IOP memory size. */
u_int sceSifQueryMemSize(void)
{
    if (_bind < 0)
        return 0;
    if (sceSifCallRpc(&cd, HEAP_SIZE, 0, 0, 0, rdata, sizeof(rdata[0]), 0, 0) < 0)
        return -1;
    return rdata[0];
}

/* Query the largest free IOP block. */
u_int sceSifQueryMaxFreeMemSize(void)
{
    if (_bind < 0)
        return 0;
    if (sceSifCallRpc(&cd, HEAP_MAX_FREE, 0, 0, 0, rdata, sizeof(rdata[0]), 0, 0) < 0)
        return -1;
    return rdata[0];
}

/* Query the total free IOP memory. */
u_int sceSifQueryTotalFreeMemSize(void)
{
    if (_bind < 0)
        return 0;
    if (sceSifCallRpc(&cd, HEAP_TOTAL_FREE, 0, 0, 0, rdata, sizeof(rdata[0]), 0, 0) < 0)
        return -1;
    return rdata[0];
}

/* Query the base address of the containing block. */
void *sceSifQueryBlockTopAddress(void *addr)
{
    if (_bind < 0)
        return 0;
    sdata[0] = (u_int)addr;
    if (sceSifCallRpc(&cd, HEAP_TOP, 0, sdata, sizeof(addr), rdata, sizeof(rdata[0]), 0, 0) < 0)
        return (void *)-1;
    return (void *)rdata[0];
}

/* Query the size of the containing block. */
u_int sceSifQueryBlockSize(void *addr)
{
    if (_bind < 0)
        return 0;
    sdata[0] = (u_int)addr;
    if (sceSifCallRpc(&cd, HEAP_BLOCK_SIZE, 0, sdata, sizeof(addr), rdata, sizeof(rdata[0]), 0, 0) < 0)
        return -1;
    return rdata[0];
}
