/* Kernel argument block and system call entry. Type names are ours. */
#ifndef EE_EXEC_H
#define EE_EXEC_H
#include "ee_types.h"
#define EXEC_SLOTS 16
#define SYS_COPY 0x5a
typedef struct {
    int code;
    int (*handler)(void *, const void *, size_t);
} ExecSysEntry;
extern char **_kExecArg;
int Copy(void *, const void *, size_t);
int setup(int, int (*)(void *, const void *, size_t));
size_t strlen(const char *);
void InitTLB(void);
int _ExecPS2(void *, void *, int, char **);
void _LoadExecPS2(const char *, int, char **);
void _Exit(int);
void _ExecOSD(int, char **);
#endif
