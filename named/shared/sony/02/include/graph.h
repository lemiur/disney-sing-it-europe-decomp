#ifndef GRAPH_H
#define GRAPH_H
#include "mmio.h"

/* Display register bit fields and container from the game's types.h. */
typedef struct {
    u_int EN1:1, EN2:1, CRTMD:3, MMOD:1, AMOD:1, SLBG:1, ALP:8, p0:16;
    u_int p1;
} tGS_PMODE;

typedef struct {
    u_int INT:1, FFMD:1, DPMS:2, p0:28;
    u_int p1;
} tGS_SMODE2;

typedef struct {
    u_int FBP:9, FBW:6, PSM:5, p0:12;
    u_int DBX:11, DBY:11, p1:10;
} tGS_DISPFB2;

typedef struct {
    u_int DX:12, DY:11, MAGH:4, MAGV:2, p0:3;
    u_int DW:12, DH:11, p1:9;
} tGS_DISPLAY2;

typedef struct {
    u_int R:8, G:8, B:8, p0:8;
    u_int p1;
} tGS_BGCOLOR;

typedef struct {
    tGS_PMODE pmode;
    tGS_SMODE2 smode2;
    tGS_DISPFB2 dispfb;
    tGS_DISPLAY2 display;
    tGS_BGCOLOR bgcolor;
} sceGsDispEnv;

typedef struct {
    short sceGsInterMode, sceGsOutMode, sceGsFFMode, sceGsVersion;
    int (*sceGsVSCfunc)();
    int sceGsVSCid;
} sceGsGParam;

#define GS_PMODE    0x12000000
#define GS_SMODE2   0x12000020
#define GS_DISPFB1  0x12000070
#define GS_DISPLAY1 0x12000080
#define GS_DISPFB2  0x12000090
#define GS_DISPLAY2 0x120000a0
#define GS_EARLY_BGCOLOR   0x120000c0
#define GS_BGCOLOR  0x120000e0
#define GS_CSR      0x12001000
#define GS_VERSION_1 1
#define GS_FIELD_SHIFT 13
#define SCE_GS_INTERLACE 1
sceGsGParam *sceGsGetGParam(void);
void VSync(void);
long VSync2(void);

int sceGsSyncV(int mode);
/* guess - void return. The game ignores the result. The two paths leave unrelated values in v0. */
void sceGsPutDispEnv(sceGsDispEnv *disp);

#endif
