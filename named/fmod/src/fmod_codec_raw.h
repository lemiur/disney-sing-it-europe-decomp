// fmod_codec_raw.h -- The codec for files of bare samples.
#ifndef FMOD_CODEC_RAW_H
#define FMOD_CODEC_RAW_H

#include "fmod_codeci.h"

namespace FMOD
{
class CodecRaw : public Codec
{
public:
    FMOD_RESULT openInternal(FMOD_MODE usermode, FMOD_CREATESOUNDEXINFO *userexinfo);
    FMOD_RESULT closeInternal();
    FMOD_RESULT readInternal(void *buffer, unsigned int sizebytes, unsigned int *bytesread);
    FMOD_RESULT setPositionInternal(int subsound, unsigned int position, FMOD_TIMEUNIT postype);
    FMOD_RESULT canPointInternal();

    static FMOD_CODEC_DESCRIPTION_EX *getDescriptionEx();
    static FMOD_RESULT openCallback(FMOD_CODEC_STATE *state, FMOD_MODE usermode, FMOD_CREATESOUNDEXINFO *userexinfo);
    static FMOD_RESULT closeCallback(FMOD_CODEC_STATE *state);
    static FMOD_RESULT readCallback(FMOD_CODEC_STATE *state, void *buffer, unsigned int sizebytes, unsigned int *bytesread);
    static FMOD_RESULT setPositionCallback(FMOD_CODEC_STATE *state, int subsound, unsigned int position, FMOD_TIMEUNIT postype);
    static FMOD_RESULT canPointCallback(FMOD_CODEC_STATE *state);

    FMOD_CODEC_WAVEFORMAT mWaveFormat; // our name; +0xe8
    int mPCMBufferLength;              // our name; +0x210
};
}

#endif
