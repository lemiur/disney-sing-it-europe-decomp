/* DMA interface. Register offsets are those in the game's sceDmaChan. */
#ifndef LIBDMA_H
#define LIBDMA_H
#include "ee_types.h"
#define DMA_CHANNELS 10
#define DMA_CHCR_DIR 1
#define DMA_CHCR_MOD 12
#define DMA_CHAIN 4
#define DMA_INTERLEAVE 8
#define DMA_START 256
#define DMA_POLL 1
#define DMA_UNIMPLEMENTED ((void *)-1)
extern sceDmaChan *dch[DMA_CHANNELS];
int sceDmaPutEnv(sceDmaEnv *);
sceDmaChan *sceDmaGetChan(int);
int sceDmaReset(int);
void sceDmaSend(sceDmaChan *, void *);
void sceDmaSendN(sceDmaChan *, void *, int);
int sceDmaSync(sceDmaChan *, int, int);
int DIntr(void);
int EIntr(void);
/* Local helpers from the start of the DMA object, outside this range. */
void *CheckAddress(void *);
void WaitDma(sceDmaChan *);
void WatchDma(sceDmaChan *, void *, int);
#endif
