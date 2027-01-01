// fmod_dsp_normalize.h -- FMOD
#ifndef FMOD_DSP_NORMALIZE_H
#define FMOD_DSP_NORMALIZE_H

#include "fmod_dsp_filter.h"

namespace FMOD
{
class DSPNormalize : public DSPFilter
{
public:
    FMOD_RESULT createInternal();
    FMOD_RESULT setParameterInternal(int index, float value);

    // our names
    float mThreshold;      // +0x10c
    float mMaxAmp;         // +0x110
    float mFadeTime;       // +0x114, in milliseconds
    float mFadeStep;       // +0x118, for one sample
    float mUnknown11C;
    float mUnknown120;
    int mOutputRate;       // +0x124
};
}

#endif
