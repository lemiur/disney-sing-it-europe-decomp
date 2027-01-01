/* Internal names here are ours. EE variadic arguments occupy 8-byte slots. */
#ifndef KPRINTF_H
#define KPRINTF_H
#include "libkernel.h"
#include "libdma.h"
typedef void (*OutputChar)(int);
typedef char *PrintArgs;
/* On EE the last seven integer argument registers are saved immediately
 * below the first overflow argument. Both entry points take one fixed arg. */
#define PRINT_ARGS(format) ((char *)__builtin_next_arg(format) - 7 * sizeof(long))
#define NEXT_ARG(args, type) (*(type *)((args += sizeof(long)) - sizeof(long)))
#define LINE_SIZE 128
#define NUMBER_SIZE 32
#endif
