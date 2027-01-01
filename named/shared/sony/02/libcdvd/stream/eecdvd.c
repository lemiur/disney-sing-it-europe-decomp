/* ../eecdvd.c (.mdebug 111). The stream commands share stm_status and dum_mode. */
#include "cdvd.h"

static int stm_status = 0;
static sceCdRMode dum_mode;

/* Configure the IOP stream buffer. */
int sceCdStInit(u_int bufmax, u_int bankmax, u_int iop_bufaddr)
{
    stm_status = 0;
    return sceCdStream(bufmax, bankmax, iop_bufaddr, ST_INIT, &dum_mode);
}

/* Start a stream at the requested logical block. */
int sceCdStStart(u_int lbn, sceCdRMode *mode)
{
    stm_status = 1;
    return sceCdStream(lbn, 0, 0, ST_START, mode);
}

/* Issue the fast seek command. */
int sceCdStSeekF(u_int lbn)
{
    return sceCdStream(lbn, 0, 0, ST_SEEKF, &dum_mode);
}

/* Reposition the stream. */
int sceCdStSeek(u_int lbn)
{
    return sceCdStream(lbn, 0, 0, ST_SEEK, &dum_mode);
}

/* Stop streaming and disable reads. */
int sceCdStStop(void)
{
    stm_status = 0;
    return sceCdStream(0, 0, 0, ST_STOP, &dum_mode);
}

/* Read once or wait for the requested count. The high half holds the error. */
int sceCdStRead(u_int sectors, u_int *buf, u_int mode, u_int *err)
{
    u_int result, size, error;
    u_int lastError;
    u_int total;

    if (SCE_CD_debug > 0) {
        scePrintf("sceCdStRead call read size= %d mode= %d\n", sectors, mode);
    }
    lastError = 0;
    if (!stm_status) {
        return 0;
    }
    total = 0;
    sceSifWriteBackDCache(buf, sectors * CD_SECTOR_SIZE);
    if (mode) {
        do {
            result = sceCdStream(0, sectors - total, (u_int)buf + total * CD_SECTOR_SIZE,
                                 ST_READ, &dum_mode);
            size = result & ST_COUNT_MASK;
            error = result >> ST_ERROR_SHIFT;
            total += size;
            if (error) {
                lastError = error;
                if (SCE_CD_debug > 0) {
                    scePrintf("sceCdStRead BLK Read cur_size= %d read_size= %d req_size= %d err 0x%x\n",
                              total, size, sectors, error);
                }
            } else if (!size) {
                DelayThread(CD_STREAM_RETRY_US);
            }
        } while (total != sectors && (!error || size));
        if (SCE_CD_debug > 0) {
            scePrintf("sceCdStRead BLK Read Ended\n");
        }
        *err = lastError;
    } else {
        result = sceCdStream(0, sectors, (u_int)buf, ST_READ, &dum_mode);
        error = result >> ST_ERROR_SHIFT;
        total = result & ST_COUNT_MASK;
        *err = error;
    }
    return total;
}

/* Suspend reads while the stream is paused. */
int sceCdStPause(void)
{
    stm_status = 0;
    if (SCE_CD_debug > 0) {
        scePrintf("sceCdStPause call\n");
    }
    return sceCdStream(0, 0, 0, ST_PAUSE, &dum_mode);
}

/* Resume the current stream. */
int sceCdStResume(void)
{
    stm_status = 1;
    if (SCE_CD_debug > 0) {
        scePrintf("sceCdStResume call\n");
    }
    return sceCdStream(0, 0, 0, ST_RESUME, &dum_mode);
}

/* Query the stream status. */
int sceCdStStat(void)
{
    if (SCE_CD_debug > 0) {
        scePrintf("sceCdStStat call\n");
    }
    return sceCdStream(0, 0, 0, ST_STAT, &dum_mode);
}

/* Submit a stream command and read the uncached reply before unlocking. */
int sceCdStream(u_int lbn, u_int sectors, u_int buffer, u_int command, sceCdRMode *mode)
{
    CdStreamRequest *request = (CdStreamRequest *)_sceCd_ncmdsdata;
    int result;
    if (!_sceCd_ncmd_prechk(CD_STREAM_COMMAND)) {
        return 0;
    }
    if (SCE_CD_debug > 0) {
        scePrintf("call cdreadstm call\n");
    }
    request->lbn = lbn;
    request->sectors = sectors;
    request->buffer = buffer;
    request->command = command;
    if (mode) {
        request->mode.trycount = mode->trycount;
        request->mode.spindlctrl = mode->spindlctrl;
        request->mode.datapattern = mode->datapattern;
    }
    if (SCE_CD_debug > 0) {
        scePrintf("call cdreadstm cmd\n");
    }
    sceSifWriteBackDCache(request, sizeof(*request));
    if (sceSifCallRpc(&_sceCd_cd_ncmd, CD_STREAM_RPC, 0, request, sizeof(*request),
                      _sceCd_ncmdrdata, sizeof(int), NULL, NULL) < 0) {
        SignalSema(_sceCd_ncmd_semid);
        return 0;
    }
    if (SCE_CD_debug > 0) {
        scePrintf("cdread end\n");
    }
    result = *(int *)UNCACHED(_sceCd_ncmdrdata);
    SignalSema(_sceCd_ncmd_semid);
    return result;
}
