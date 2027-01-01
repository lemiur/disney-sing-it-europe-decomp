// Fourier.cpp -- 256-sample FFT, amplitude spectrum and lookup-table square root for pitch detection

#include "game.h"

/*
================
Fourier::Fourier

Starts uninitialised with all spectrum and lookup buffers empty
================
*/
Fourier::Fourier()
    : m_pFourierIn(NULL), m_pFourierOut(NULL), m_pPowerSpectrum(NULL), m_pAmplitudeSpectrum(NULL), m_pSqrtEntries(NULL), m_initialised(false)
{
}

/*
================
Fourier::~Fourier
================
*/
Fourier::~Fourier()
{
}

/*
================
Fourier::Init

Allocates the FFT buffers, creates the 256-sample FFTW plan, and fills the 10000-entry square-root lookup table
================
*/
void Fourier::Init()
{
    ASSERT(30, !m_initialised);
    m_pPowerSpectrum = new double[Audio::kTransformSize];
    m_pAmplitudeSpectrum = new float[Audio::kTransformSize];
    m_pFourierIn = (float *) fftwf_malloc(sizeof(float) * Audio::kTransformSize);
    m_pFourierOut = (fftwf_complex *) fftwf_malloc(sizeof(fftwf_complex) * Audio::kTransformSize);
    m_plan = fftwf_plan_dft_r2c_1d(Audio::kTransformSize, m_pFourierIn, m_pFourierOut, FFTW_ESTIMATE);
    m_pSqrtEntries = new float[10000];
    for (int sqrIndex = 0; sqrIndex < 10000; sqrIndex++)
    {
        m_pSqrtEntries[sqrIndex] = sqrtf(sqrIndex);
    }
    m_initialised = true;
}

/*
================
Fourier::DeInit

Releases the FFTW plan, FFT buffers, spectrum arrays and square-root lookup table
================
*/
void Fourier::DeInit()
{
    ASSERT(47, m_initialised);
    fftwf_destroy_plan(m_plan);
    fftwf_free(m_pFourierIn);
    fftwf_free(m_pFourierOut);
    fftwf_cleanup();
    delete[] m_pSqrtEntries;
    delete[] m_pPowerSpectrum;
    delete[] m_pAmplitudeSpectrum;
    m_initialised = false;
}

/*
================
Fourier::ComputeFft

Runs the 256-sample FFT on pInputData and copies the first 128 complex output bins into pOutputData
================
*/
void Fourier::ComputeFft(const float *pInputData, float (*pOutputData) [2])
{
    ASSERT(63, m_initialised);
    ASSERT(64, pInputData);
    ASSERT(65, pOutputData);
    MakeFft(pInputData);
    memcpy(pOutputData, m_pFourierOut, sizeof(fftwf_complex) * (Audio::kTransformSize / 2));
}

/*
================
Fourier::ComputePower

Runs the FFT on pInputData and copies m_pPowerSpectrum into pOutputData.
Because of an original bug, m_pPowerSpectrum is never updated and is copied 256 times.
================
*/
void Fourier::ComputePower(const float *pInputData, double *pOutputData)
{
    ASSERT(73, m_initialised);
    ASSERT(74, m_pPowerSpectrum);
    ASSERT(75, pInputData);
    ASSERT(76, pOutputData);
    MakeFft(pInputData);
    // BUG: m_pPowerSpectrum is never computed from m_pFourierOut, and the copy runs inside the loop
    // instead of once after filling all 256 bins.
    for (unsigned int fourierIndex = 0; fourierIndex < Audio::kTransformSize; fourierIndex++)
    {
        memcpy(pOutputData, m_pPowerSpectrum, sizeof(double) * Audio::kTransformSize);
    }
}

/*
================
Fourier::ComputeAmplitude

Estimates unscaled magnitudes for 256 complex slots from the sum of squared real and imaginary parts.
Squared magnitudes below one give zero.
================
*/
void Fourier::ComputeAmplitude(const float *pInputData, float *pOutputData)
{
    ASSERT(100, m_initialised);
    ASSERT(101, m_pAmplitudeSpectrum);
    ASSERT(102, pInputData);
    ASSERT(103, pOutputData);
    MakeFft(pInputData);
    float binSquared;
    for (unsigned int fourierIndex = 0; fourierIndex < Audio::kTransformSize; fourierIndex++)
    {
        binSquared = m_pFourierOut[fourierIndex][0] * m_pFourierOut[fourierIndex][0] + m_pFourierOut[fourierIndex][1] * m_pFourierOut[fourierIndex][1];
        m_pAmplitudeSpectrum[fourierIndex] = GetSqrRoot(binSquared);
    }
    memcpy(pOutputData, m_pAmplitudeSpectrum, sizeof(float) * Audio::kTransformSize);
}

/*
================
Fourier::MakeFft

Copies 256 input samples into m_pFourierIn, clears m_pFourierOut, and executes the FFTW plan
================
*/
void Fourier::MakeFft(const float *pInputData)
{
    ASSERT(124, m_initialised);
    ASSERT(125, pInputData);
    memcpy(m_pFourierIn, pInputData, sizeof(float) * Audio::kTransformSize);
    memset(m_pFourierOut, 0, sizeof(fftwf_complex) * Audio::kTransformSize);
    fftwf_execute(m_plan);
}

/*
================
Fourier::GetSqrRoot

Approximates the square root of factor using the 10000-entry lookup table and linear interpolation.
Values below 1 give zero, [9999.5, 10000) gives 100, and larger inputs use sqrtf.
================
*/
float Fourier::GetSqrRoot(float factor)
{
    ASSERT(136, factor >= 0.0f);
    ASSERT(137, m_initialised);
    ASSERT(138, m_pSqrtEntries);
    float thisSqrRoot = 0.0f;
    if (factor < 1.0f)
    {
        thisSqrRoot = 0.0f;
    }
    else if (factor == 1.0f)
    {
        thisSqrRoot = 1.0f;
    }
    else if (factor >= 10000.0f)
    {
        thisSqrRoot = sqrtf(factor);
    }
    else if (factor + 0.5f >= 10000.0f)
    {
        thisSqrRoot = 100.0f;
    }
    else
    {
        float fraction = factor - (int) factor;
        if (fraction == 0.0f)
        {
            thisSqrRoot = m_pSqrtEntries[(int) factor];
        }
        else
        {
            bool interpDown = true;
            int factorRounded = (int) (factor + 0.5f);
            if (factor < factorRounded)
            {
                interpDown = false;
            }
            thisSqrRoot = m_pSqrtEntries[factorRounded];
            float lerpResult = 0.0f;
            // BUG: interpDown is set backwards and lerpResult is always added to thisSqrRoot, so values
            // that round up overshoot above sqrt(factorRounded) instead of interpolating downward.
            if (interpDown)
            {
                lerpResult = Lerp(thisSqrRoot, m_pSqrtEntries[factorRounded - 1], fraction);
            }
            else
            {
                int nextSgr = factorRounded + 1;
                if (nextSgr < 10000)
                {
                    lerpResult = Lerp(m_pSqrtEntries[nextSgr], thisSqrRoot, fraction);
                }
                else
                {
                    lerpResult = Lerp(100.0f, thisSqrRoot, fraction);
                }
            }
            thisSqrRoot += lerpResult;
        }
    }
    return thisSqrRoot;
}

/*
================
Fourier::Lerp

Returns the linear interpolation offset x * (max - min) for a fraction x strictly between 0 and 1
================
*/
float Fourier::Lerp(float max, float min, float x)
{
    ASSERT(189, x);
    ASSERT(190, max > 0.0f);
    ASSERT(191, min >= 0.0f);
    ASSERT(192, max > min);
    ASSERT(193, ( x > 0.0f ) && ( x < 1.0f ));
    return x * (max - min);
}
