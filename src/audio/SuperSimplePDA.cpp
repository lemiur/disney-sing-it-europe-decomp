// SuperSimplePDA.cpp -- simple pitch detector that compares spectrum bins and substitutes the target pitch during attacks

#include "game.h"

namespace Audio
{
static bool Better(float f, unsigned int i, float best, unsigned int bestI);

/*
================
SuperSimplePDA::SuperSimplePDA

Sets up the pitch detector for an amplitude spectrum spanning a positive timespan, with an attack detector on the microphone.
The detected frequency starts at 0 and the target frequency at -1.
================
*/
SuperSimplePDA::SuperSimplePDA(NewMic &mic, const float *amplitudes, unsigned int num, float timespan)
    : PDA(amplitudes), m_amplitudes(amplitudes), m_num(num), m_timespan(timespan), m_freq(0.0f), m_adaptor(&mic), m_attack(m_adaptor), m_target(-1.0f)
{
    ASSERT(55, timespan > 0);
}

/*
================
SuperSimplePDA::Calculate

Selects a bin with Better and divides its refined index by the window duration in seconds to get Hz. Updates the microphone attack timer.
================
*/
void SuperSimplePDA::Calculate()
{
    float best = 0.0f;
    unsigned int index = 0;
    float average = 0.0f;
    for (unsigned int i = 0; i < m_num; i++)
    {
        float f = m_amplitudes[i];
        if (Better(f, i, best, index))
        {
            best = f;
            index = i;
        }
        average += f;
    }
    average /= m_num;
    float f = IndexNear(index);
    m_freq = f / m_timespan;
    float time = GetPrevFrameTime();
    m_attack.Update(time);
}

/*
================
SuperSimplePDA::GetFundamentalFrequency

Returns the target in Hz during an attack and the last calculated frequency in Hz otherwise
================
*/
float SuperSimplePDA::GetFundamentalFrequency() const
{
    float freq = 0.0f;
    if (m_attack.IsAttack())
    {
        freq = m_target;
    }
    else
    {
        freq = m_freq;
    }
    return freq;
}

/*
================
SuperSimplePDA::IndexNear

Moves an endpoint one bin inward, then weights the bin with its stronger neighbour, choosing the right on a tie.
Returns the lower bin index when the pair's combined amplitude is below float epsilon.
================
*/
float SuperSimplePDA::IndexNear(unsigned int i) const
{
    if (i == 0)
    {
        i++;
    }
    if (i >= m_num - 1)
    {
        i--;
    }
    unsigned int a = i - 1;
    unsigned int b = i + 1;
    unsigned int lo = a;
    unsigned int hi = b;
    if (m_amplitudes[a] > m_amplitudes[b])
    {
        hi = i;
    }
    else
    {
        lo = i;
    }
    float total = m_amplitudes[lo] + m_amplitudes[hi];
    bool silent = total < 1.1920929e-07f;
    float fraction = silent ? 0.0f : m_amplitudes[hi] / total;
    float f = lo + fraction;
    return f;
}

/*
================
Better

Returns whether amplitude f at bin i improves on the current best peak at bestI.
Rejects peaks at bins more than 10% higher whose amplitude is less than 20% stronger than the current best, treating them as harmonics.
================
*/
static bool Better(float f, unsigned int i, float best, unsigned int bestI)
{
    bool better = false;
    if (f > best)
    {
        better = true;
        bool distant = i > bestI * 1.1f;
        bool similarMag = best * 1.2f > f;
        bool harmonic = distant && similarMag;
        if (harmonic)
        {
            better = false;
        }
    }
    return better;
}
}
