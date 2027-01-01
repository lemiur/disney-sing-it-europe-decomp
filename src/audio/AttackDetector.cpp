// AttackDetector.cpp -- detects sound onsets (attacks) when an audio source becomes noisy after silence

#include "game.h"

namespace Audio
{
static const bool VERBOSE = false;
static const float SILENCE_DURATION = 0.3f;
static const float ATTACK_DURATION = 0.1f;

/*
================
AttackDetector::AttackDetector

Binds the detector to an audio source with both timers cleared
================
*/
AttackDetector::AttackDetector(AudioSource &child)
    : m_source(child), m_silenceTimer(0.0f), m_attackTimer(0.0f)
{
}

/*
================
AttackDetector::~AttackDetector
================
*/
AttackDetector::~AttackDetector()
{
}

/*
================
AttackDetector::Update

Starts a 0.1 second attack when noise follows more than 0.3 seconds of silence. Otherwise an active attack counts down by the elapsed seconds.
================
*/
void AttackDetector::Update(float time)
{
    bool noise = Noise();
    bool previouslySilent = m_silenceTimer > SILENCE_DURATION;
    if (noise)
    {
        m_silenceTimer = 0.0f;
    }
    else
    {
        m_silenceTimer += time;
    }
    if (IsAttack())
    {
        m_attackTimer -= time;
        if (!IsAttack() && VERBOSE)
        {
            // guess: printed that the attack is over. The text isn't in the executable.
        }
    }
    bool attack = previouslySilent && noise;
    if (attack)
    {
        m_attackTimer = ATTACK_DURATION;
    }
}

/*
================
AttackDetector::Noise

Tests whether the mean square of every eighth sample, starting at sample zero, exceeds 0.0025
================
*/
bool AttackDetector::Noise() const
{
    unsigned int num = m_source.NumValues();
    const float *values = m_source.GetValues();
    float accumulator = 0.0f;
    unsigned int count = 0;
    unsigned int stride = 8;
    for (unsigned int i = 0; i < num; i += stride)
    {
        float f = values[i];
        f *= f;
        accumulator += f;
        count++;
    }
    // BUG: without samples this divides zero by zero. The PS2 gives the largest float for it, so an empty buffer counts as noise.
    float average = accumulator / count;
    const float THRESHOLD = 0.0025f;
    bool noise = average > THRESHOLD;
    return noise;
}
}
