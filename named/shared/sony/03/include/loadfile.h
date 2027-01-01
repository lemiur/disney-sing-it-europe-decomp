/* Header name ours. RPC layouts from eeloadfile.c. */
#ifndef LOADFILE_H
#define LOADFILE_H
#include "sif.h"
enum {
    LF_SERVER = 0x80000006, LF_MODULE = 0, LF_ELF = 1, LF_SET = 2, LF_GET = 3,
    LF_BUFFER = 6, LF_STOP, LF_UNLOAD, LF_SEARCH_NAME, LF_SEARCH_ADDR, LF_VERSION = 255,
    LF_BIND_ERROR = -0x10000, LF_RPC_ERROR = -0x10001, LF_BAD_TYPE = -0x10002,
    LF_NO_ENTRY = -0x10003, LF_BAD_VERSION = -0x10004,
    LF_VERSION_OFFSET = 12, LF_LIMIT = 252, LF_MODULE_REPLY = 8, LF_ELF_REPLY = 16, LF_IO_SIZE = 32,
    LF_BYTE = 0, LF_HALF, LF_WORD
};
typedef struct {
    u_int code0, code1;
    char data0[LF_LIMIT], data1[LF_LIMIT];
} _sceLoadFileData;
/* The fourth word is named dummy in both LOADFILE and IOP heap type records. */
typedef struct { u_int epc, gp, sp, dummy; } sceExecData;
extern char __ps2_klibinfo__[];
#endif
