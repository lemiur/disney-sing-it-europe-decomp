// AudioSource.cpp -- audio sample source base and filter stages (accumulating buffer, pitch shift, RMS report and auto-gain)

#include "game.h"

namespace Audio
{
static const bool AUTOGAIN_PRINT = false;

/*
================
AudioSource::~AudioSource
================
*/
AudioSource::~AudioSource()
{
}

/*
================
AudioFilterSource::AudioFilterSource

Wraps a child audio source and takes ownership of it
================
*/
AudioFilterSource::AudioFilterSource(AudioSource &child)
    : m_child(child)
{
}

/*
================
AudioFilterSource::~AudioFilterSource

Deletes the wrapped child audio source
================
*/
AudioFilterSource::~AudioFilterSource()
{
    AudioSource *child_p = &m_child;
    delete child_p;
    child_p = NULL;
}

/*
================
AudioFilterSource::Update

Forwards the per-frame update to the child audio source
================
*/
void AudioFilterSource::Update(float f)
{
    m_child.Update(f);
}

/*
================
AudioFilterSource::NumValues

Returns the number of samples currently held by the child audio source
================
*/
unsigned int AudioFilterSource::NumValues() const
{
    unsigned int num = m_child.NumValues();
    return num;
}

/*
================
AudioFilterSource::GetValues

Returns the child audio source's current sample buffer
================
*/
const float *AudioFilterSource::GetValues() const
{
    const float *values = m_child.GetValues();
    return values;
}

/*
================
AccumulatingSource::AccumulatingSource

Wraps a child audio source with a zero-filled rolling buffer of the given sample capacity
================
*/
AccumulatingSource::AccumulatingSource(AudioSource &child, unsigned int size)
    : AudioFilterSource(child), m_capacity(size), m_buffer(new float[size]), m_totalCopied(0)
{
    for (unsigned int i = 0; i < m_capacity; i++)
    {
        m_buffer[i] = 0.0f;
    }
}

/*
================
AccumulatingSource::~AccumulatingSource

Frees the accumulating sample buffer
================
*/
AccumulatingSource::~AccumulatingSource()
{
    // BUG: m_buffer was allocated with new float[size]; should be delete[] m_buffer
    delete m_buffer;
    m_buffer = NULL;
}

/*
================
AccumulatingSource::Update

Updates the child source and appends its new samples to the rolling buffer, dropping the oldest samples
================
*/
void AccumulatingSource::Update(float f)
{
    AudioFilterSource::Update(f);
    ScopedProfilerSegment gold(0xCC9900FF);
    unsigned int num = m_child.NumValues();
    ShuffleOldDown(num);
    CopyNewIn(num);
}

/*
================
AccumulatingSource::NumValues

Returns the fixed capacity of the rolling sample buffer
================
*/
unsigned int AccumulatingSource::NumValues() const
{
    return m_capacity;
}

/*
================
AccumulatingSource::GetValues

Returns the rolling sample buffer
================
*/
const float *AccumulatingSource::GetValues() const
{
    return m_buffer;
}

/*
================
AccumulatingSource::ShuffleOldDown

Shifts existing samples toward the start of the buffer to make room for new samples
================
*/
void AccumulatingSource::ShuffleOldDown(unsigned int num)
{
    ASSERT(89, num <= m_capacity);
    const float *source = &m_buffer[num];
    float *dest = m_buffer;
    unsigned int moveFloats = m_capacity - num;
    unsigned int moveBytes = moveFloats * sizeof(float);
    memmove(dest, source, moveBytes);
}

/*
================
AccumulatingSource::CopyNewIn

Copies new samples from the child source into the tail of the buffer
================
*/
void AccumulatingSource::CopyNewIn(unsigned int num)
{
    ASSERT(102, num <= m_capacity);
    unsigned int index = m_capacity - num;
    ASSERT(104, index <= m_capacity);
    float *dest = &m_buffer[index];
    const float *source = m_child.GetValues();
    unsigned int numBytes = num * sizeof(float);
    memcpy(dest, source, numBytes);
    m_totalCopied += num;
}

/*
================
PitchUpSource::PitchUpSource

Allocates a resampling buffer of the given capacity and sets the pitch-shift step factor
================
*/
PitchUpSource::PitchUpSource(AudioSource &child, unsigned int cap, float factor)
    : AudioFilterSource(child), m_factor(factor), m_capacity(cap), m_size(0), m_buffer(new float[cap]), m_f(factor)
{
}

/*
================
PitchUpSource::~PitchUpSource

Frees the resampled audio buffer
================
*/
PitchUpSource::~PitchUpSource()
{
    // BUG: m_buffer was allocated with new float[cap]; should be delete[] m_buffer
    delete m_buffer;
    m_buffer = NULL;
}

/*
================
PitchUpSource::Update

Takes one sample of the child for every m_factor, without interpolation. Only the fraction of a step is kept for the next update.
================
*/
void PitchUpSource::Update(float time)
{
    AudioFilterSource::Update(time);
    unsigned int destIndex = 0;
    unsigned int sourceIndex = 0;
    const float *source = m_child.GetValues();
    float *dest = m_buffer;
    unsigned int sourceSize = m_child.NumValues();
    unsigned int destSize = m_capacity;
    ScopedProfilerSegment pink(0xFF1CAEFF);
    while (true)
    {
        while (m_f > 0.0f)
        {
            sourceIndex++;
            m_f -= 1.0f;
        }
        if (sourceIndex >= sourceSize)
        {
            // BUG: the whole samples stepped past the end are forgotten, so the next update starts too early and
            // the result has slightly more samples than the factor asks for.
            break;
        }
        if (destIndex >= destSize)
        {
            break;
        }
        dest[destIndex] = source[sourceIndex];
        destIndex++;
        m_f += m_factor;
    }
    m_size = destIndex;
    ASSERT(165, m_size <= m_capacity);
}

/*
================
PitchUpSource::NumValues

Returns the number of resampled values produced by the last update
================
*/
unsigned int PitchUpSource::NumValues() const
{
    unsigned int num = m_size;
    ASSERT(172, num <= m_capacity);
    return num;
}

/*
================
PitchUpSource::GetValues

Returns the buffer of resampled values from the last update
================
*/
const float *PitchUpSource::GetValues() const
{
    return m_buffer;
}

/*
================
ReportSource::ReportSource

Wraps a child audio source so each update reports its RMS level
================
*/
ReportSource::ReportSource(AudioSource &child)
    : AudioFilterSource(child)
{
}

/*
================
ReportSource::Update

Prints the root mean square in sample units or reports an empty buffer
================
*/
void ReportSource::Update(float time)
{
    AudioFilterSource::Update(time);
    float meanSq = 0.0f;
    unsigned int num = NumValues();
    if (num == 0)
    {
        zoePrintf("RMS: 0 values\n");
        return;
    }
    const float *values = GetValues();
    for (unsigned int i = 0; i < num; i++)
    {
        const float &f = values[i];
        meanSq += f * f;
    }
    ASSERT(208, num != 0);
    meanSq /= num;
    float rms = sqrtf(meanSq);
    zoePrintf("RMS: %f over %d values\n", rms, num);
}

/*
================
AutoGainSource::AutoGainSource

Wraps a child audio source with an auto-gain sample buffer of the given capacity and unit initial gain
================
*/
AutoGainSource::AutoGainSource(AudioSource &child, unsigned int size)
    : AudioFilterSource(child), m_buf(new float[size]), m_capacity(size), m_size(0), m_quietCounter(0.0f), m_gain(1.0f)
{
}

/*
================
AutoGainSource::~AutoGainSource

Frees the auto-gain sample buffer and clears its capacity and size
================
*/
AutoGainSource::~AutoGainSource()
{
    ASSERT(232, m_buf);
    // BUG: m_buf was allocated with new float[size]; should be delete[] m_buf
    delete m_buf;
    m_buf = NULL;
    m_capacity = 0;
    m_size = 0;
}

/*
================
AutoGainSource::Update

Updates the child source, copies its samples with the current gain applied, and adjusts the gain for the next frame
================
*/
void AutoGainSource::Update(float time)
{
    ScopedProfilerSegment black(0x000000FF);
    AudioFilterSource::Update(time);
    Copy();
    AdjustGain(time);
}

/*
================
AutoGainSource::Copy

Applies gain to at most m_capacity samples and clips them to [-1, 1]. An empty buffer leaves the previous mean square unchanged.
================
*/
void AutoGainSource::Copy()
{
    unsigned int num = m_child.NumValues();
    num = std::min(num, m_capacity);
    if (num != 0)
    {
        m_loudness = 0.0f;
    }
    const float *source = m_child.GetValues();
    for (unsigned int i = 0; i < num; i++)
    {
        float f = source[i];
        f *= m_gain;
        f = std::min(1.0f, f);
        f = std::max(-1.0f, f);
        m_loudness += f * f;
        m_buf[i] = f;
    }
    m_size = num;
    if (num != 0)
    {
        m_loudness /= num;
    }
}

/*
================
AutoGainSource::AdjustGain

Raises gain after sustained quiet and reduces it on loud frames, using the clipped output level
================
*/
void AutoGainSource::AdjustGain(float time)
{
    float vol = GetVol();
    IncreaseIfQuiet(vol, time);
    DecreaseIfLoud(vol);
}

/*
================
AutoGainSource::GetVol

Estimates the current buffer's mean-square volume by sampling every eighth value
================
*/
float AutoGainSource::GetVol()
{
    float total = 0.0f;
    unsigned int numSamples = 0;
    unsigned int stride = 8;
    for (unsigned int i = 0; i < m_size; i += stride)
    {
        float f = m_buf[i];
        f *= f;
        total += f;
        numSamples++;
    }
    float average = total / numSamples;
    return average;
}

/*
================
AutoGainSource::IncreaseIfQuiet

Tracks how long the input stays below the quiet threshold and ramps the gain up toward the maximum once the quiet period is sustained
================
*/
void AutoGainSource::IncreaseIfQuiet(float vol, float time)
{
    bool quiet = vol < QUIET_THRESHOLD;
    if (quiet)
    {
        if (m_quietCounter < QUIET_TIME)
        {
            m_quietCounter += time;
        }
    }
    else
    {
        m_quietCounter = 0.0f;
    }
    bool sustained = m_quietCounter >= QUIET_TIME;
    if (sustained)
    {
        float prev = m_gain;
        m_gain += QUIET_INCREASE * time;
        m_gain = std::min(m_gain, MAX_GAIN);
        if (AUTOGAIN_PRINT)
        {
            // guess: printed prev and m_gain. The text isn't in the executable.
        }
    }
}

/*
================
AutoGainSource::DecreaseIfLoud

Reduces the gain by ten percent whenever the volume exceeds the loud threshold, without dropping below unit gain
================
*/
void AutoGainSource::DecreaseIfLoud(float vol)
{
    bool loud = vol > LOUD_THRESHOLD;
    if (loud)
    {
        float prev = m_gain;
        m_gain *= 0.9f;
        m_gain = std::max(m_gain, 1.0f);
        if (AUTOGAIN_PRINT)
        {
            // guess: printed prev and m_gain. The text isn't in the executable.
        }
    }
}

/*
================
AutoGainSource::NumValues

Returns the number of gain-adjusted samples from the last update
================
*/
unsigned int AutoGainSource::NumValues() const
{
    return m_size;
}

/*
================
AutoGainSource::GetValues

Returns the buffer of gain-adjusted samples from the last update
================
*/
const float *AutoGainSource::GetValues() const
{
    ASSERT(352, m_buf);
    return m_buf;
}

const float AutoGainSource::QUIET_THRESHOLD = 0.1f;
const float AutoGainSource::QUIET_TIME = 0.01f;
const float AutoGainSource::QUIET_INCREASE = 5.0f;
const float AutoGainSource::MAX_GAIN = 8.0f;
const float AutoGainSource::LOUD_THRESHOLD = 0.6f;
}
