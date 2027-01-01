// PDA.h -- pitch detection algorithms: base PDA interface, HarmonicProductSpectrum and MaxLikelihood

#include "game.h"

/*
================
PDA::~PDA
================
*/
inline PDA::~PDA()
{
}

/*
================
PDA::PDA

Base constructor for pitch detection algorithms; ignores the spectrum pointer
================
*/
inline PDA::PDA(const float *)
{
}

/*
================
HarmonicProductSpectrum::SetTargetFrequency

Does nothing because harmonic product spectrum detects pitch without a target frequency
================
*/
inline void HarmonicProductSpectrum::SetTargetFrequency(float)
{
}

/*
================
HarmonicProductSpectrum::GetFundamentalFrequency
================
*/
inline float HarmonicProductSpectrum::GetFundamentalFrequency() const
{
    return m_fundamentalFrequency;
}

/*
================
HarmonicProductSpectrum::DownSampler::GetDownSampledBuffer
================
*/
inline const float **HarmonicProductSpectrum::DownSampler::GetDownSampledBuffer() const
{
    return m_pFourierDownSampledBuffer;
}

/*
================
MaxLikelihood::GetFundamentalFrequency
================
*/
inline float MaxLikelihood::GetFundamentalFrequency() const
{
    return m_fundamentalFrequency;
}

