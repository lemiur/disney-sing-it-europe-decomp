#ifndef LIBPAD_H
#define LIBPAD_H
#include "sif.h"
enum { PAD_PORTS = 2, PAD_SLOTS = 4, PAD_ACTUATORS = 6, PAD_BUTTONS = 12 };
enum { PAD_STATE_EXECCMD = 5, PAD_STATE_STABLE = 6, PAD_STATE_ERROR = 7, PAD_STATE_CLOSED = 99,
       PAD_RSTAT_BUSY = 2, PAD_MODE_CONFIG = 0xf3, PAD_READY = 1 };
enum { PAD_MODECURID = 1, PAD_MODECUREXID, PAD_MODECUROFFS, PAD_MODETABLE };
enum { PAD_ACTFUNC = 1, PAD_ACTSUB, PAD_ACTSIZE, PAD_ACTCURR };
enum { PAD_OPEN = 1, PAD_SET_MODE = 6, PAD_ALIGN = 8, PAD_SET_BUTTON = 10,
       PAD_VREF, PAD_MAX_PORT, PAD_MAX_SLOT, PAD_CLOSE, PAD_END, PAD_INIT,
       PAD_VERSION = 18, PAD_WARNING = 20 };
#define PAD_PRESS_MASK 0x3ffff
#define PAD_PRESS_ALL 0xfff
enum { PAD_RPC_COMMAND = 1, PAD_BIND_DELAY = 0x10000, PAD_DMA_CAPACITY = 16,
       PAD_DIRECT = 1, PAD_RSTAT_LIMIT = 3, PAD_MODE_READY = 2 };
#define PAD_SERVICE 0x80000100
#define PAD_DMA_COUNT 2
#define PAD_MAJOR 4
#define PAD_MINOR 0

/* Private types and field names are ours (guess). Unknown bytes are reserved. */
typedef struct {
    u_char data[32], reserved[16];
    u_char act[4][4], comb[4][4];
    unsigned short modes[4];
    int frame, reserved2, length;
    u_char modeState, modeId, model, buttonReady;
    u_char modeCount, modeOffset, actCount, combCount;
    u_char reserved3[4];
    u_char state, reqState, task;
    u_char reserved4[6], mask[4], reserved5[3];
} PadFrame;
typedef struct {
    int frame, command, size;
    u_char direct[PAD_ACTUATORS], reserved[14];
} PadOutput;
typedef struct {
    PadFrame *input;
    PadOutput *output, *iop;
    u_int dmaId;
    int open, port, slot;
} PadPort;

/* The open command returns both a result and the IOP DMA address.
   The names and grouping of the RPC records are ours (guess). */
typedef struct {
    int command, port, slot;
    int result;
    void *addr;
    PadOutput *iop;
} PadOpenCommand;
typedef struct {
    int command, port, slot;
    union {
        struct { int result, wait; } close;
        struct { int result, reserved; } init;
        struct { int offset, lock, result; } mode;
        struct { int mask, result; } button;
        struct { u_char data[PAD_ACTUATORS]; int result; } align;
        struct { u_char data[PAD_BUTTONS]; int reserved, result; } vref;
        int result;
        int words[29];
    } args;
} PadRequest;

/* Every call sends and receives the entire 128-byte buffer. */
typedef union {
    PadOpenCommand open;
    PadRequest request;
} PadCommand;
int scePadInit(int);
int scePadEnd(void);
int scePadPortOpen(int, int, u_long128 *);
int scePadPortClose(int, int);
int scePadGetFrameCount(int, int);
int scePadRead(int, int, u_char *);
int scePadGetState(int, int);
void scePadStateIntToStr(int, char *);
int scePadGetReqState(int, int);
void scePadReqIntToStr(int, char *);
int scePadInfoAct(int, int, int, int);
int scePadInfoComb(int, int, int, int);
int scePadInfoMode(int, int, int, int);
int scePadSetMainMode(int, int, int, int);
int scePadSetActDirect(int, int, const u_char *);
int scePadSetActAlign(int, int, const u_char *);
int scePadInfoPressMode(int, int);
int scePadEnterPressMode(int, int);
int scePadExitPressMode(int, int);
int scePadGetSlotMax(int);
int scePadSetWarningLevel(int);
#endif
