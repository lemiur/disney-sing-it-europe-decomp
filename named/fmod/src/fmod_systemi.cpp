// fmod_systemi.cpp -- The system object's own functions.
#include "fmod_systemi.h"

namespace FMOD
{
/*
================
SystemI::get3DSettings
================
*/
FMOD_RESULT SystemI::get3DSettings(float *dopplerscale, float *distancefactor, float *rolloffscale)
{
    if (dopplerscale)
    {
        *dopplerscale = mDopplerScale;
    }
    if (distancefactor)
    {
        *distancefactor = mDistanceFactor;
    }
    if (rolloffscale)
    {
        *rolloffscale = mRolloffScale;
    }
    return FMOD_OK;
}

/*
================
SystemI::setStreamBufferSize
================
*/
FMOD_RESULT SystemI::setStreamBufferSize(unsigned int filebuffersize, unsigned int filebuffersizetype)
{
    if (!filebuffersize)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    if (filebuffersizetype != FMOD_TIMEUNIT_MS && filebuffersizetype != FMOD_TIMEUNIT_PCM &&
        filebuffersizetype != FMOD_TIMEUNIT_PCMBYTES && filebuffersizetype != FMOD_TIMEUNIT_RAWBYTES)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    mStreamBufferSize = filebuffersize;
    mStreamBufferSizeType = filebuffersizetype;
    return FMOD_OK;
}

/*
================
SystemI::getStreamBufferSize
================
*/
FMOD_RESULT SystemI::getStreamBufferSize(unsigned int *filebuffersize, unsigned int *filebuffersizetype)
{
    if (filebuffersize)
    {
        *filebuffersize = mStreamBufferSize;
    }
    if (filebuffersizetype)
    {
        *filebuffersizetype = mStreamBufferSizeType;
    }
    return FMOD_OK;
}

/*
================
SystemI::getUserData
================
*/
FMOD_RESULT SystemI::getUserData(void **userdata)
{
    if (!userdata)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    *userdata = mUserData;
    return FMOD_OK;
}

/*
================
SystemI::getGeometrySettings
================
*/
FMOD_RESULT SystemI::getGeometrySettings(float *maxworldsize)
{
    if (!maxworldsize)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    *maxworldsize = mGeometryMgr.getMaxWorldSize();
    return FMOD_OK;
}

/*
================
SystemI::getDSPClock
================
*/
FMOD_RESULT SystemI::getDSPClock(unsigned int *hi, unsigned int *lo)
{
    if (hi)
    {
        *hi = mDSPClock.mHigh;
    }
    if (lo)
    {
        *lo = mDSPClock.mLow;
    }
    return FMOD_OK;
}
}
