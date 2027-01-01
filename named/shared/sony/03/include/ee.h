/* Scalar types from the game's types.h. Header name ours. */
#ifndef EE_H
#define EE_H
typedef unsigned char u_char;
typedef unsigned short u_short;
typedef unsigned int u_int;
typedef unsigned long u_long;
typedef int long128 __attribute__((mode(TI)));
typedef unsigned int u_long128 __attribute__((mode(TI)));
typedef unsigned int size_t;

/* QWORD from the game's types.h. */
typedef union {
    u_long128 q;
    u_long l[2];
    u_int i[4];
    u_short s[8];
    u_char c[16];
} QWORD;

void *memset(void *, int, size_t);
void *memcpy(void *, const void *, size_t);
int memcmp(const void *, const void *, size_t);
char *strncpy(char *, const char *, size_t);
int scePrintf(const char *, ...);
int DIntr(void);
int EIntr(void);
void FlushCache(int);
int DisableDmac(int);
int EnableDmac(int);
int AddDmacHandler(int, int (*)(), int);
int RemoveDmacHandler(int, int);
#define UNCACHED(p) ((void *)((u_int)(p) | 0x20000000))
#define CACHE_LINE_SIZE 64
#define CACHE_ALIGNED __attribute__((aligned(CACHE_LINE_SIZE)))
#endif
