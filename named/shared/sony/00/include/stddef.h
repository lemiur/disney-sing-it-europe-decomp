#ifndef EE_STDDEF_H
#define EE_STDDEF_H
/* EE GCC uses 32-bit addresses and an unsigned int size_t. */
typedef unsigned int size_t;
#define offsetof(type, member) ((size_t)&((type *)0)->member)
#endif
