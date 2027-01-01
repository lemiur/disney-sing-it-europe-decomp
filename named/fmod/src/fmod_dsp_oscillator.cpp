// fmod_dsp_oscillator.cpp -- Makes a tone.
#include "fmod_dsp_oscillator.h"
#include "fmod_systemi.h"

namespace FMOD
{
/*
================
DSPOscillator::setParameterInternal
================
*/
FMOD_RESULT DSPOscillator::setParameterInternal(int index, float value)
{
    FMOD_RESULT result;
    int outputrate;

    switch (index)
    {
        case FMOD_DSP_OSCILLATOR_TYPE:
            mType = (int)value;
            break;
        case FMOD_DSP_OSCILLATOR_RATE:
            mRate = value;
            break;
    }

    mUnknown118 = 1;

    result = mSystem->getSoftwareFormat(&outputrate, 0, 0, 0, 0, 0);
    if (result != FMOD_OK)
    {
        return result;
    }

    mSpeed = mRate / (float)outputrate;

    return FMOD_OK;
}
}
