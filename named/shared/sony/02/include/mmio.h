#ifndef MMIO_H
#define MMIO_H
#include "ee.h"

/* Single hardware register transfers. The R constraint names memory
 * reachable with one load. Keep the memory input on reads inside polls. */
#define READ32(address) \
    ({ u_int data; __asm__("lw %0, %1" : "=r"(data) : "R"(*(u_int *)(address)) : "memory"); data; })
#define WRITE32(address, data) \
    __asm__("sw %2, 0(%1)" : "=m"(*(u_int *)(address)) : "r"(address), "r"(data) : "memory")
#define READ64(address) \
    ({ u_long data; __asm__("ld %0, %1" : "=r"(data) : "R"(*(u_long *)(address)) : "memory"); data; })
#define WRITE64(address, data) \
    __asm__("sd %1, 0(%0)" : : "r"(address), "r"(data) : "memory")
#endif
