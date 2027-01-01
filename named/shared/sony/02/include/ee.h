#ifndef EE_H
#define EE_H

/* EE types from the game's types.h. */
typedef unsigned char u_char;
typedef unsigned short u_short;
typedef unsigned int u_int;
typedef unsigned int size_t;
typedef unsigned long u_long;
typedef int long128 __attribute__((mode(TI)));
typedef unsigned int u_long128 __attribute__((mode(TI)));

void *memcpy(void *dest, const void *src, size_t count);

#define NULL ((void *)0)
#define UNCACHED(p) ((void *)((u_int)(p) | 0x20000000))

#endif
