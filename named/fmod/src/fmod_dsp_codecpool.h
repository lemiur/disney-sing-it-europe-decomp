// fmod_dsp_codecpool.h -- The pool of the DSP units that decode compressed samples while they play.
#ifndef FMOD_DSP_CODECPOOL_H
#define FMOD_DSP_CODECPOOL_H

#include "fmod.hpp"

const int WAVE_FORMAT_IMA_ADPCM = 0x11; // the tag of the WAVE format

// The format block of a WAVE file. It is packed: the code writes its 16-bit members byte by byte.
struct WAVE_FORMATEX // our name
{
    unsigned short wFormatTag; // our name
} __attribute__((packed));

namespace FMOD
{
enum FMOD_DSP_CATEGORY
{
    FMOD_DSP_CATEGORY_FILTER,
    FMOD_DSP_CATEGORY_DSPCODECMPEG,
    FMOD_DSP_CATEGORY_DSPCODECADPCM // our names
};

// what the pool sets in each unit's decoder: only the offsets are known
struct DSPCodecState
{
    char mUnknown00[0xB4];
    int mUnknownB4;
    char mUnknownB8[0x11C - 0xB8];
    WAVE_FORMATEX mWaveFormatMemory; // our name; +0x11c
    char mUnknown11E[0x144 - 0x11E];
    WAVE_FORMATEX *mWaveFormat;      // our name; +0x144
};

struct DSPCodec
{
    char mUnknown000[0x45C];
    DSPCodecState *mState; // our name; +0x45c
};

class DSPCodecPool
{
public:
    FMOD_RESULT init(FMOD_DSP_CATEGORY category, int blocksize, int count);

    int mUnknown00;
    int mNumCodecs;    // our name; +0x04
    DSPCodec **mCodec; // our name; +0x08
    char mUnknown0C[0x10C - 0x0C];
    int mUnknown10C;
};
}

#endif
