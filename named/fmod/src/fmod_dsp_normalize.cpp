// fmod_dsp_normalize.cpp -- Makes a quiet signal louder.
#include "fmod_dsp_normalize.h"
#include "fmod_systemi.h"

namespace FMOD
{
/*
================
DSPNormalize::createInternal
================
*/
FMOD_RESULT DSPNormalize::createInternal()
{
    FMOD_RESULT result;

    gGlobal = mGlobal;
    mUnknown120 = 1.0f;
    mUnknown11C = 1.0f;

    result = mSystem->getSoftwareFormat(&mOutputRate, 0, 0, 0, 0, 0);
    if (result != FMOD_OK)
    {
        return result;
    }

    for (int i = 0; i < mDescription.numparameters; i++)
    {
        result = setParameter(i, mDescription.paramdesc[i].defaultval);
        if (result != FMOD_OK)
        {
            return result;
        }
    }

    return FMOD_OK;
}

/*
================
DSPNormalize::setParameterInternal
================
*/
FMOD_RESULT DSPNormalize::setParameterInternal(int index, float value)
{
    switch (index)
    {
        case FMOD_DSP_NORMALIZE_FADETIME:
            mFadeTime = value;
            break;
        case FMOD_DSP_NORMALIZE_THRESHHOLD:
            mThreshold = value;
            break;
        case FMOD_DSP_NORMALIZE_MAXAMP:
            mMaxAmp = value;
            break;
    }

    if (mFadeTime != 0)
    {
        mFadeStep = 1.0f / (mFadeTime * mOutputRate / 1000.0f);
    }
    else
    {
        mFadeStep = 1.0f;
    }

    return FMOD_OK;
}
}
