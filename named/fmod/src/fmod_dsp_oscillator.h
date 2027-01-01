// fmod_dsp_oscillator.h -- FMOD
#ifndef FMOD_DSP_OSCILLATOR_H
#define FMOD_DSP_OSCILLATOR_H

#include "fmod_dsp_filter.h"

namespace FMOD
{
class DSPOscillator : public DSPFilter
{
public:
    FMOD_RESULT createInternal();
    FMOD_RESULT setParameterInternal(int index, float value);

    // our names
    float mSpeed;          // +0x10c, of a wave's length for one sample
    int mType;             // +0x110
    float mRate;           // +0x114
    int mUnknown118;
};
}

#endif
