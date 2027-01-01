// fmod_channeli.cpp -- The channel object's own functions.
#include "fmod_channeli.h"
#include "fmod_channel_real.h"

namespace FMOD
{
/*
================
ChannelI::get3DConeSettings
================
*/
FMOD_RESULT ChannelI::get3DConeSettings(float *insideconeangle, float *outsideconeangle, float *outsidevolume)
{
    if (!mRealChannel[0])
    {
        return FMOD_ERR_INVALID_HANDLE;
    }
    if (!(mRealChannel[0]->mMode & FMOD_3D))
    {
        return FMOD_ERR_NEEDS3D;
    }
    if (insideconeangle)
    {
        *insideconeangle = mConeInsideAngle;
    }
    if (outsideconeangle)
    {
        *outsideconeangle = mConeOutsideAngle;
    }
    if (outsidevolume)
    {
        *outsidevolume = mConeOutsideVolume;
    }
    return FMOD_OK;
}

/*
================
ChannelI::get3DOcclusion
================
*/
FMOD_RESULT ChannelI::get3DOcclusion(float *directocclusion, float *reverbocclusion)
{
    if (!mRealChannel[0])
    {
        return FMOD_ERR_INVALID_HANDLE;
    }
    if (!(mRealChannel[0]->mMode & FMOD_3D))
    {
        return FMOD_ERR_NEEDS3D;
    }
    if (directocclusion)
    {
        *directocclusion = mDirectOcclusion;
    }
    if (reverbocclusion)
    {
        *reverbocclusion = mReverbOcclusion;
    }
    return FMOD_OK;
}

/*
================
ChannelI::getPriority
================
*/
FMOD_RESULT ChannelI::getPriority(int *priority)
{
    if (!priority)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    *priority = mPriority;
    return FMOD_OK;
}

/*
================
ChannelI::getUserData
================
*/
FMOD_RESULT ChannelI::getUserData(void **userdata)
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
ChannelI::getIndex
================
*/
FMOD_RESULT ChannelI::getIndex(int *index)
{
    if (!index)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    *index = mIndex;
    return FMOD_OK;
}

/*
================
ChannelI::set3DDopplerLevel
================
*/
FMOD_RESULT ChannelI::set3DDopplerLevel(float level)
{
    if (!mRealChannel[0])
    {
        return FMOD_ERR_INVALID_HANDLE;
    }
    if (!(mRealChannel[0]->mMode & FMOD_3D))
    {
        return FMOD_ERR_NEEDS3D;
    }
    if (level < 0.0f || level > 5.0f)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    mDopplerLevel = level;
    return FMOD_OK;
}

/*
================
ChannelI::getPosition
================
*/
FMOD_RESULT ChannelI::getPosition(unsigned int *position, unsigned int postype)
{
    if (!position)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    if (!mRealChannel[0])
    {
        return FMOD_ERR_INVALID_HANDLE;
    }
    return mRealChannel[0]->getPosition(position, postype);
}

/*
================
ChannelI::getReverbProperties
================
*/
FMOD_RESULT ChannelI::getReverbProperties(FMOD_REVERB_CHANNELPROPERTIES *prop)
{
    FMOD_RESULT result = FMOD_OK;
    if (!mRealChannel[0])
    {
        return FMOD_ERR_INVALID_HANDLE;
    }
    for (int i = 0; i < mNumRealChannels; i++)
    {
        FMOD_RESULT result2 = mRealChannel[i]->getReverbProperties(prop); // our name
        if (result == FMOD_OK)
        {
            result = result2;
        }
    }
    return result;
}

/*
================
ChannelI::getDSPHead
================
*/
FMOD_RESULT ChannelI::getDSPHead(DSPI **dsp)
{
    if (!dsp)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    if (!mRealChannel[0])
    {
        return FMOD_ERR_INVALID_HANDLE;
    }
    return mRealChannel[0]->getDSPHead(dsp);
}

/*
================
ChannelI::getSpectrum
================
*/
FMOD_RESULT ChannelI::getSpectrum(float *spectrumarray, int numvalues, int channeloffset, FMOD_DSP_FFT_WINDOW windowtype)
{
    if (!mRealChannel[0])
    {
        return FMOD_ERR_INVALID_HANDLE;
    }
    if (mNumRealChannels >= 2)
    {
        if (channeloffset >= mNumRealChannels || channeloffset < 0)
        {
            return FMOD_ERR_INVALID_PARAM;
        }
        return mRealChannel[channeloffset]->getSpectrum(spectrumarray, numvalues, 0, windowtype);
    }
    return mRealChannel[0]->getSpectrum(spectrumarray, numvalues, channeloffset, windowtype);
}

/*
================
ChannelI::getWaveData
================
*/
FMOD_RESULT ChannelI::getWaveData(float *wavearray, int numvalues, int channeloffset)
{
    if (!mRealChannel[0])
    {
        return FMOD_ERR_INVALID_HANDLE;
    }
    if (mNumRealChannels >= 2)
    {
        if (channeloffset >= mNumRealChannels || channeloffset < 0)
        {
            return FMOD_ERR_INVALID_PARAM;
        }
        return mRealChannel[channeloffset]->getWaveData(wavearray, numvalues, 0);
    }
    return mRealChannel[0]->getWaveData(wavearray, numvalues, channeloffset);
}
}
