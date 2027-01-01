// PDA.cpp -- pitch detection algorithms: harmonic product spectrum and maximum likelihood

#include "game.h"

Audio::DetectionAlgorithm PDA::m_PDA = Audio::PDAHPS;

/*
================
PDA::SetDetectionAlgorithm

Checks and stores the algorithm from the configuration. Nothing reads it: PitchDetection::SetPDA always creates a SuperSimplePDA.
================
*/
void PDA::SetDetectionAlgorithm(Audio::DetectionAlgorithm algorithm)
{
    ASSERT(24, ( algorithm > Audio::PDAInvalid ) && ( algorithm < Audio::PDANum ));
    PDA::m_PDA = algorithm;
}

/*
================
HarmonicProductSpectrum::HarmonicProductSpectrum

Sets up harmonic product spectrum pitch detection for a 256-bin FFT amplitude spectrum.
Allocates the 64-bin product buffer and three downsamplers for harmonic factors 2, 3 and 4.
================
*/
HarmonicProductSpectrum::HarmonicProductSpectrum(const float *pFftAmplitudeSpectrum)
    : PDA(pFftAmplitudeSpectrum)
{
    ASSERT(31, pFftAmplitudeSpectrum);
    m_pFftAmplitudeSpectrum = pFftAmplitudeSpectrum;
    m_hpsSize = Audio::kTransformSize / (kMaxDownSample + 1);
    m_hZStepSize = zoeMicrophone::SAMPLING_FREQUENCY / (float) Audio::kTransformSize;
    m_pHpsSpectrum = new float[m_hpsSize];
    for (int downSampleIndex = 0; downSampleIndex < kMaxDownSample; downSampleIndex++)
    {
        m_pFourierDownSampler[downSampleIndex] = new DownSampler(m_pFftAmplitudeSpectrum, downSampleIndex + 2);
        m_pDownSampledBuffer[downSampleIndex] = m_pFourierDownSampler[downSampleIndex]->GetDownSampledBuffer();
    }
}

/*
================
HarmonicProductSpectrum::~HarmonicProductSpectrum

Frees the harmonic product buffer and its three downsamplers
================
*/
HarmonicProductSpectrum::~HarmonicProductSpectrum()
{
    delete[] m_pHpsSpectrum;
    for (int downSampleIndex = 0; downSampleIndex < kMaxDownSample; downSampleIndex++)
    {
        delete m_pFourierDownSampler[downSampleIndex];
    }
}

/*
================
HarmonicProductSpectrum::Calculate

Builds the harmonic product spectrum and updates the fundamental estimate in Hz
================
*/
void HarmonicProductSpectrum::Calculate()
{
    CreateHpsSpectrum();
    SetFundamental();
}

/*
================
HarmonicProductSpectrum::CreateHpsSpectrum

For each bin i from 0 to 63, multiplies the FFT magnitudes at i, 2i, 3i and 4i
================
*/
void HarmonicProductSpectrum::CreateHpsSpectrum()
{
    ASSERT(59, m_pHpsSpectrum);
    // BUG: clears m_hpsSize bytes instead of m_hpsSize * sizeof(float) (harmless because the loop overwrites every element)
    memset(m_pHpsSpectrum, 0, m_hpsSize);
    for (unsigned int hpsIndex = 0; hpsIndex < m_hpsSize; hpsIndex++)
    {
        m_pHpsSpectrum[hpsIndex] = m_pFftAmplitudeSpectrum[hpsIndex];
        for (int downSampleIndex = 0; downSampleIndex < kMaxDownSample; downSampleIndex++)
        {
            m_pHpsSpectrum[hpsIndex] *= *m_pDownSampledBuffer[downSampleIndex][hpsIndex];
        }
    }
}

/*
================
HarmonicProductSpectrum::SetFundamental

Scans from bin 5 and stores the previous leader in Hz whenever a larger product appears. If bin 5 stays ahead the result is zero.
================
*/
void HarmonicProductSpectrum::SetFundamental()
{
    ASSERT(80, m_pHpsSpectrum);
    unsigned int greatestMagnitudeIndex = 5;
    m_fundamentalFrequency = 0.0f;
    for (unsigned int hpsIndex = greatestMagnitudeIndex + 1; hpsIndex < m_hpsSize; hpsIndex++)
    {
        if (m_pHpsSpectrum[hpsIndex] > m_pHpsSpectrum[greatestMagnitudeIndex])
        {
            // BUG: computes frequency from the previous greatestMagnitudeIndex instead of hpsIndex (swapped with the next line)
            m_fundamentalFrequency = greatestMagnitudeIndex * m_hZStepSize;
            greatestMagnitudeIndex = hpsIndex;
        }
    }
}

/*
================
HarmonicProductSpectrum::DownSampler::DownSampler

Builds a table of pointers sampling every factor-th bin of the 256-bin FFT amplitude spectrum
================
*/
HarmonicProductSpectrum::DownSampler::DownSampler(const float *pAmplitudeSpectrum, int factor)
    : m_pAmplitudeSpectrum(pAmplitudeSpectrum), m_downSampledBufferSize(Audio::kTransformSize / factor), m_factor(factor)
{
    ASSERT(100, m_pAmplitudeSpectrum);
    ASSERT(101, m_downSampledBufferSize);
    ASSERT(102, m_factor > 1);
    m_pFourierDownSampledBuffer = new const float *[m_downSampledBufferSize];
    unsigned int ampIndex;
    unsigned int downSampledIndex;
    for (downSampledIndex = 0, ampIndex = 0;
        ampIndex < Audio::kTransformSize && downSampledIndex < m_downSampledBufferSize;
        downSampledIndex++, ampIndex += m_factor)
    {
        m_pFourierDownSampledBuffer[downSampledIndex] = &m_pAmplitudeSpectrum[ampIndex];
    }
}

/*
================
HarmonicProductSpectrum::DownSampler::~DownSampler
================
*/
HarmonicProductSpectrum::DownSampler::~DownSampler()
{
    delete[] m_pFourierDownSampledBuffer;
}

/*
================
MaxLikelihood::MaxLikelihood

Sets up maximum-likelihood pitch detection for a 256-bin FFT amplitude spectrum and allocates the candidate frequency buffer
================
*/
MaxLikelihood::MaxLikelihood(const float *pFftAmplitudeSpectrum)
    : PDA(pFftAmplitudeSpectrum), m_targetFrequency(0.0f), m_targetFrequencySet(false)
{
    ASSERT(120, pFftAmplitudeSpectrum);
    m_pFftAmplitudeSpectrum = pFftAmplitudeSpectrum;
    m_hZStepSize = zoeMicrophone::SAMPLING_FREQUENCY / (float) Audio::kTransformSize;
    m_pToleranceFrequencies = new float[Audio::kTransformSize];
}

/*
================
MaxLikelihood::~MaxLikelihood
================
*/
MaxLikelihood::~MaxLikelihood()
{
    delete[] m_pToleranceFrequencies;
}

/*
================
MaxLikelihood::SetTargetFrequency

Sets the expected note frequency in Hz for the next pitch calculation
================
*/
void MaxLikelihood::SetTargetFrequency(float targetFrequency)
{
    ASSERT(134, targetFrequency > 0.0f);
    m_targetFrequency = targetFrequency;
    m_targetFrequencySet = true;
}

/*
================
MaxLikelihood::Calculate

Collects strong FFT bins and selects a frequency in Hz using the current target
================
*/
void MaxLikelihood::Calculate()
{
    CreateToleranceSpectrum();
    SetFundamental();
}

/*
================
MaxLikelihood::CreateToleranceSpectrum

Logs and stores frequencies in Hz for bins with magnitude above 50. The size field holds the last index or zero for an empty list.
================
*/
void MaxLikelihood::CreateToleranceSpectrum()
{
    float absoluteValue;
    unsigned int toleranceIndex = 0;
    memset(m_pToleranceFrequencies, 0, Audio::kTransformSize * sizeof(float));
    for (unsigned int fourierIndex = 0; fourierIndex < Audio::kTransformSize; fourierIndex++)
    {
        absoluteValue = m_pFftAmplitudeSpectrum[fourierIndex];
        if (absoluteValue > Audio::kMLMagnitudeTolerance)
        {
            zoePrintf("Magnitude is %f, frequency is %f, index is %d\n", absoluteValue, fourierIndex * m_hZStepSize, toleranceIndex);
            m_pToleranceFrequencies[toleranceIndex++] = fourierIndex * m_hZStepSize;
        }
    }
    if (toleranceIndex != 0)
    {
        m_toleranceFrequencySize = toleranceIndex - 1;
    }
    else
    {
        m_toleranceFrequencySize = 0;
    }
}

/*
================
MaxLikelihood::SetFundamental

Chooses the farther frequency in Hz of a pair bracketing the target, taking the lower on ties.
Without a bracket the last lower endpoint examined remains, or zero for fewer than two candidates. Each search consumes the target flag.
================
*/
void MaxLikelihood::SetFundamental()
{
    ASSERT(172, m_targetFrequencySet);
    m_fundamentalFrequency = 0.0f;
    int left = 0;
    int midpt = 0;
    int right = m_toleranceFrequencySize - 1;
    bool targetFound = false;
    while (left <= right && !targetFound)
    {
        midpt = (left + right) / 2;
        m_fundamentalFrequency = m_pToleranceFrequencies[midpt];
        if (m_targetFrequency >= m_fundamentalFrequency && m_targetFrequency <= m_pToleranceFrequencies[midpt + 1])
        {
            // BUG: picks the farther bracketing frequency instead of the closer one (comparison is reversed; meant <)
            if (m_pToleranceFrequencies[midpt + 1] - m_targetFrequency > m_targetFrequency - m_fundamentalFrequency)
            {
                m_fundamentalFrequency = m_pToleranceFrequencies[midpt + 1];
            }
            targetFound = true;
        }
        else if (m_targetFrequency > m_fundamentalFrequency)
        {
            left = midpt + 1;
        }
        else
        {
            right = midpt - 1;
        }
    }
    m_targetFrequencySet = false;
}
