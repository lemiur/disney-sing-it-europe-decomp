/* EE device addresses. File and shorthand names ours. */
#ifndef HW_H
#define HW_H
#include "ee.h"
#define D_STAT ((u_int *)0x1000e010)
#define D5_CHCR ((u_int *)0x1000c000)
#define DMA_STR 0x100
#define DMA_PHYSICAL 0x0fffffff
#define D_ENABLER ((u_int *)0x1000f520)
#define D_ENABLEW ((u_int *)0x1000f590)
#define DMA_SUSPEND 0x10000
#define D3_CHCR ((u_int *)0x1000b000)
#define D4_CHCR ((u_int *)0x1000b400)
#define D3_QWC ((u_int *)0x1000b020)
#define D4_QWC ((u_int *)0x1000b420)

/* EE device transfers. The memory operands describe the affected register.
   Each FIFO push also depends on the preceding one, even for identical data. */
#define WRITE_HW(port, value) \
    __asm__("sw %z1,0(%2)" : "=m"(*(port)) : "rJ"((u_int)(value)), "r"(port) : "memory")
#define WRITE_HW64(port, value) \
    __asm__("sd %z1,0(%2)" : "=m"(*(port)) : "rJ"((u_long)(value)), "r"(port) : "memory")
#define PUSH_Q(port, value) \
    __asm__("sq %1,%0" : "+m"(*(port)) : "r"(value) : "memory")

/* Keep the address separate from the status or FIFO value being sampled. */
#define READ_PORT(op, port) \
    ({ __typeof__(*(port)) sample; \
       __asm__(op " %0,0(%1)" : "=&r"(sample) : "r"(port), "m"(*(port)) : "memory"); \
       sample; })
#define READ_HW(port) READ_PORT("lw",port)
#define READ_HW64(port) READ_PORT("ld",port)
#define POP_Q(port) READ_PORT("lq",port)
#endif
