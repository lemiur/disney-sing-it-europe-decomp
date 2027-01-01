// fmod_codec_raw.cpp -- The codec for files of bare samples: the format comes from the caller.
#include <string.h>

#include "fmod_codec_raw.h"
#include "fmod_soundi.h"
#include "fmod_systemi.h"

namespace FMOD
{
FMOD_CODEC_DESCRIPTION_EX rawcodec;

/*
================
CodecRaw::getDescriptionEx
================
*/
FMOD_CODEC_DESCRIPTION_EX *CodecRaw::getDescriptionEx()
{
    memset(&rawcodec, 0, sizeof(FMOD_CODEC_DESCRIPTION_EX));

    rawcodec.name = "FMOD Raw Codec";
    rawcodec.version = 0x00010100;
    rawcodec.timeunits = 0xA;
    rawcodec.open = &CodecRaw::openCallback;
    rawcodec.close = &CodecRaw::closeCallback;
    rawcodec.read = &CodecRaw::readCallback;
    rawcodec.setposition = &CodecRaw::setPositionCallback;
    rawcodec.canpoint = &CodecRaw::canPointCallback;
    rawcodec.mType = FMOD_SOUND_TYPE_RAW;
    rawcodec.mSize = sizeof(CodecRaw);

    return &rawcodec;
}

/*
================
CodecRaw::openInternal
================
*/
FMOD_RESULT CodecRaw::openInternal(FMOD_MODE usermode, FMOD_CREATESOUNDEXINFO *userexinfo)
{
    mMetadata = 0;
    numsubsounds = 0;
    gGlobal = mGlobal;
    mType = FMOD_SOUND_TYPE_RAW;
    waveformat = 0;

    FMOD_RESULT result = mFile->seek(0, 0);
    if (result != FMOD_OK)
    {
        return result;
    }

    waveformat = &mWaveFormat;

    result = mFile->getSize(&mWaveFormat.lengthbytes);
    if (result != FMOD_OK)
    {
        return result;
    }

    mSrcDataOffset = 0;

    if (usermode & FMOD_SOFTWARE)
    {
        if (usermode & FMOD_CREATECOMPRESSEDSAMPLE)
        {
            if (userexinfo->format != FMOD_SOUND_FORMAT_IMAADPCM)
            {
                return FMOD_ERR_FORMAT;
            }
        }
        else if (userexinfo->format < FMOD_SOUND_FORMAT_PCM8 || userexinfo->format > FMOD_SOUND_FORMAT_PCMFLOAT)
        {
            return FMOD_ERR_FORMAT;
        }
    }

    waveformat->format = userexinfo->format;
    waveformat->channels = userexinfo->numchannels;
    waveformat->frequency = userexinfo->defaultfrequency;
    SoundI::getSamplesFromBytes(waveformat->lengthbytes, &waveformat->lengthpcm, userexinfo->numchannels, userexinfo->format);
    waveformat->blockalign = waveformat->channels * 2;
    numsubsounds = 0;

    if (waveformat->format == FMOD_SOUND_FORMAT_IMAADPCM)
    {
        if (waveformat->channels > 2)
        {
            return FMOD_ERR_TOOMANYCHANNELS;
        }

        mPCMBufferLength = 0x40;
        mReadBufferLength = waveformat->channels * 36;

        if (!mSystem->mADPCMCodecPool.mNumCodecs)
        {
            result = mSystem->mADPCMCodecPool.init(FMOD_DSP_CATEGORY_DSPCODECADPCM, 0x40, mSystem->mAdvancedSettings.maxADPCMcodecs ? mSystem->mAdvancedSettings.maxADPCMcodecs : 32);
            if (result != FMOD_OK)
            {
                return result;
            }

            for (int i = 0; i < mSystem->mADPCMCodecPool.mNumCodecs; i++)
            {
                DSPCodecState *state = mSystem->mADPCMCodecPool.mCodec[i]->mState;

                state->mUnknownB4 = mSystem->mADPCMCodecPool.mUnknown10C;
                state->mWaveFormat = &state->mWaveFormatMemory;
                state->mWaveFormat->wFormatTag = WAVE_FORMAT_IMA_ADPCM;
            }
        }
    }

    return result;
}

/*
================
CodecRaw::closeInternal
================
*/
FMOD_RESULT CodecRaw::closeInternal()
{
    return FMOD_OK;
}

/*
================
CodecRaw::readInternal
================
*/
FMOD_RESULT CodecRaw::readInternal(void *buffer, unsigned int sizebytes, unsigned int *bytesread)
{
    FMOD_RESULT result;

    if (waveformat->format == FMOD_SOUND_FORMAT_PCM16)
    {
        result = mFile->read(buffer, 2, sizebytes / 2, bytesread);
        *bytesread *= 2;
    }
    else
    {
        result = mFile->read(buffer, 1, sizebytes, bytesread);
    }
    return result;
}

/*
================
CodecRaw::setPositionInternal
================
*/
FMOD_RESULT CodecRaw::setPositionInternal(int subsound, unsigned int position, FMOD_TIMEUNIT postype)
{
    unsigned int bytes;
    FMOD_RESULT result;

    if (postype == FMOD_TIMEUNIT_RAWBYTES)
    {
        bytes = position;
    }
    else
    {
        bytes = (unsigned int)((unsigned long)position * waveformat->lengthbytes / waveformat->lengthpcm);
        bytes /= waveformat->blockalign;
        bytes *= waveformat->blockalign;
    }

    result = mFile->seek(mSrcDataOffset + bytes, 0);
    if (result != FMOD_OK)
    {
        return result;
    }

    return FMOD_OK;
}

/*
================
CodecRaw::canPointInternal
================
*/
FMOD_RESULT CodecRaw::canPointInternal()
{
    return FMOD_OK;
}

/*
================
CodecRaw::openCallback
================
*/
FMOD_RESULT CodecRaw::openCallback(FMOD_CODEC_STATE *state, FMOD_MODE usermode, FMOD_CREATESOUNDEXINFO *userexinfo)
{
    return static_cast<CodecRaw *>(state)->openInternal(usermode, userexinfo);
}

/*
================
CodecRaw::closeCallback
================
*/
FMOD_RESULT CodecRaw::closeCallback(FMOD_CODEC_STATE *state)
{
    return static_cast<CodecRaw *>(state)->closeInternal();
}

/*
================
CodecRaw::readCallback
================
*/
FMOD_RESULT CodecRaw::readCallback(FMOD_CODEC_STATE *state, void *buffer, unsigned int sizebytes, unsigned int *bytesread)
{
    return static_cast<CodecRaw *>(state)->readInternal(buffer, sizebytes, bytesread);
}

/*
================
CodecRaw::setPositionCallback
================
*/
FMOD_RESULT CodecRaw::setPositionCallback(FMOD_CODEC_STATE *state, int subsound, unsigned int position, FMOD_TIMEUNIT postype)
{
    return static_cast<CodecRaw *>(state)->setPositionInternal(subsound, position, postype);
}

/*
================
CodecRaw::canPointCallback
================
*/
FMOD_RESULT CodecRaw::canPointCallback(FMOD_CODEC_STATE *state)
{
    return static_cast<CodecRaw *>(state)->canPointInternal();
}
}
