/* graphdev.c (.mdebug 115). */
#include "graph.h"

/* Wait for vertical blank. With no callback, read the interlaced field from CSR in assembly. */
int sceGsSyncV(int mode)
{
    sceGsGParam *param = sceGsGetGParam();
    if (!param->sceGsVSCfunc) {
        VSync();
        if (param->sceGsInterMode == SCE_GS_INTERLACE) {
            return (READ64(GS_CSR) >> GS_FIELD_SHIFT) & 1;
        }
    } else {
        long field = (VSync2() >> GS_FIELD_SHIFT) & 1;
        if (param->sceGsInterMode == SCE_GS_INTERLACE) {
            return field;
        }
    }
    return 1;
}
