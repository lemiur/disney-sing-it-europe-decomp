/* Graphics interface, with types from the game's headers. */
#ifndef LIBGRAPH_H
#define LIBGRAPH_H
#include "ee_types.h"
#include "libkernel.h"
sceGsGParam *sceGsGetGParam(void);
void sceGsSetDefDispEnv(sceGsDispEnv *, short, short, short, short, short);
int sceGsSetDefDrawEnv(sceGsDrawEnv1 *, short, short, short, short, short);
int sceGsSetDefClear(sceGsClear *, int, int, int, int, int, int, int, int, int, int);
int sceGszbufaddr(int, int, int);
int sceGsPutDispEnv(sceGsDispEnv *);
int sceGsPutDrawEnv(sceGifTag *);
#define GS_WRITE(reg, value) (*(u_long *)&(reg) = (value))
#define GIF_CLEAR(tag) (*(u_long128 *)&(tag) = 0)
#define GIF_AD 14
#define GIF_IMAGE 2
#define GS_CENTER 2048
#define GS_MAX_LOOP 0x7fff
/* A+D entries in sceGsDrawEnv1 and the optional sceGsClear packet. */
#define GS_DRAW_WRITES 8
#define GS_CLEAR_WRITES 6
#define GS_FRAME 1
#define GS_INTERLACE 1
#define GS_REG_TEX0_1 6
#define GS_REG_CLAMP_1 8
#define GS_CLAMP_UV 5
#define GS_REG_TEX1_1 0x14
#define GS_REG_TEXFLUSH 0x3f
#define GS_REG_BITBLTBUF 0x50
#define GS_REG_TRXPOS 0x51
#define GS_REG_TRXREG 0x52
#define GS_REG_TRXDIR 0x53
#define GS_REG_FINISH 0x61
#define GS_REG_NOP 0x7f
#define GS_PSMCT32 0
#define GS_PSMCT24 1
#define GS_PSMCT16 2
#define GS_PSMCT16S 10
#define GS_PSMT8 19
#define GS_PSMT4 20
#define GS_PSMT8H 27
#define GS_PSMT4HL 36
#define GS_PSMT4HH 44
#define GS_PSMZ32 48
#define GS_PSMZ24 49
#define GS_PSMZ16 50
#define GS_PSMZ16S 58
#define VIF_MSKPATH3 0x06008000
#define VIF_FLUSHA 0x13000000
#define VIF_DIRECT 0x50000000
#endif
