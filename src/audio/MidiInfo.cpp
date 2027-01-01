// MidiInfo.cpp -- lookup table between MIDI note numbers, note names, and frequencies

#include "game.h"

const char *MidiInfo::kNoteNames[12] = { "A", "A#", "B", "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#" };
const float MidiInfo::kMidiFloatScalar = 0.1f;
const float MidiInfo::kMiddleA = 440.0f;

/*
================
MidiInfo::MidiInfo

Starts uninitialised until Init builds the note table
================
*/
MidiInfo::MidiInfo()
    : m_initialised(false)
{
}

/*
================
MidiInfo::~MidiInfo
================
*/
MidiInfo::~MidiInfo()
{
}

/*
================
MidiInfo::MidiNoteInfo::MidiNoteInfo

Takes ownership of the name and stores the MIDI number and frequency in Hz
================
*/
MidiInfo::MidiNoteInfo::MidiNoteInfo(const char *pNoteName, unsigned int midiNote, float frequency)
    : m_pNoteName(pNoteName), m_midiNote(midiNote), m_frequency(frequency)
{
}

/*
================
MidiInfo::MidiNoteInfo::~MidiNoteInfo

Frees the note's name string
================
*/
MidiInfo::MidiNoteInfo::~MidiNoteInfo()
{
    delete[] m_pNoteName;
}

/*
================
MidiInfo::Init

Computes 440 Hz times two raised to the semitone distance from note 69 divided by twelve. Octave labels advance at A, starting with A0.
================
*/
void MidiInfo::Init()
{
    ASSERT(55, !m_initialised);
    float freqNominator = 0.0f;
    int octave = 0;
    unsigned int noteIndex = 0;
    char *pThisNote = NULL;
    float frequency = 0.0f;
    int thisMidiNote;
    for (unsigned int midiNote = kMidiNoteStart; midiNote <= kMidiNoteMax; midiNote++)
    {
        if (midiNote < kMiddleAMidiNote)
        {
            thisMidiNote = -(int) (kMiddleAMidiNote - midiNote);
        }
        else
        {
            thisMidiNote = midiNote - kMiddleAMidiNote;
        }
        freqNominator = thisMidiNote;
        frequency = pow(2.0, freqNominator / 12.0f) * kMiddleA;
        noteIndex = (midiNote - kMidiNoteStart) % kNoteNumber;
        if (noteIndex == 0 && midiNote != kMidiNoteStart)
        {
            octave++;
        }
        pThisNote = new char[4];
        sprintf(pThisNote, "%s%d", MidiInfo::kNoteNames[noteIndex], octave);
        // BUG: midiNote == 127 writes m_pMidiNoteInfo[106], past the 106-entry array and over m_initialised. The loop needs 107 slots.
        m_pMidiNoteInfo[midiNote - kMidiNoteStart] = new MidiInfo::MidiNoteInfo(pThisNote, midiNote, frequency);
        pThisNote = NULL;
    }
    m_initialised = true;
}

/*
================
MidiInfo::DeInit

Frees up to 106 entries and marks the table uninitialised
================
*/
void MidiInfo::DeInit()
{
    ASSERT(85, m_initialised);
    for (unsigned int midiNote = kMidiNoteStart; midiNote <= kMidiNoteMax; midiNote++)
    {
        unsigned int i = midiNote - kMidiNoteStart;
        if (i >= kMidiNoteNum)
        {
            break;
        }
        if (m_pMidiNoteInfo[i] != NULL)
        {
            delete m_pMidiNoteInfo[i];
            m_pMidiNoteInfo[i] = NULL;
        }
    }
    m_initialised = false;
}

/*
================
MidiInfo::GetNoteInfo

Chooses the lower note through the half-semitone boundary and the upper note above it. Input in Hz must lie strictly inside the table range.
================
*/
const MidiInfo::MidiNoteInfo *MidiInfo::GetNoteInfo(float frequency) const
{
    ASSERT(101, m_initialised);
    ASSERT(102, ( frequency > m_pMidiNoteInfo[0]->GetFrequency() ) && ( frequency < m_pMidiNoteInfo[kMidiNoteNum - 1]->GetFrequency() ));
    MidiInfo::MidiNoteInfo *pThisInfo = NULL;
    unsigned int midiNote = FindMidiNote(frequency);
    int midiIndex = midiNote - kMidiNoteStart;
    if (midiNote == 0)
    {
        // A zero result would put midiIndex 21 entries before the table.
        pThisInfo = m_pMidiNoteInfo[midiIndex];
    }
    else if (midiNote == kMidiNoteMax - 1)
    {
        pThisInfo = m_pMidiNoteInfo[kMidiNoteNum - 1];
    }
    else
    {
        float frequencyNominator = 0.0f;
        int thisMidiNote;
        if (midiNote < kMiddleAMidiNote)
        {
            thisMidiNote = -(int) (kMiddleAMidiNote - midiNote);
        }
        else
        {
            thisMidiNote = midiNote - kMiddleAMidiNote;
        }
        frequencyNominator = thisMidiNote + 0.5f;
        float midFrequency = pow(2.0, frequencyNominator / 12.0f) * kMiddleA;
        if (frequency <= midFrequency)
        {
            pThisInfo = m_pMidiNoteInfo[midiIndex];
        }
        else
        {
            pThisInfo = m_pMidiNoteInfo[midiIndex + 1];
        }
    }
    return pThisInfo;
}

/*
================
MidiInfo::GetNoteInfo

Returns the note entry for a MIDI note number
================
*/
const MidiInfo::MidiNoteInfo *MidiInfo::GetNoteInfo(unsigned int midiNote) const
{
    ASSERT(134, m_initialised);
    ASSERT(135, ( midiNote >= kMidiNoteStart ) && ( midiNote <= kMidiNoteMax ));
    int midiIndex = midiNote - kMidiNoteStart;
    return m_pMidiNoteInfo[midiIndex];
}

/*
================
MidiInfo::GetNoteInfo

Looks up an exact name such as "A4". A miss reaches the out-of-bounds entry for note 127 before it can return NULL.
================
*/
const MidiInfo::MidiNoteInfo *MidiInfo::GetNoteInfo(const char *pNoteName) const
{
    ASSERT(143, m_initialised);
    ASSERT(144, pNoteName);
    MidiInfo::MidiNoteInfo *pThisInfo = NULL;
    bool noteFound = false;
    int midiIndex;
    for (unsigned int midiNote = kMidiNoteStart; midiNote <= kMidiNoteMax && !noteFound; midiNote++)
    {
        midiIndex = midiNote - kMidiNoteStart;
        if (strcmp(pNoteName, m_pMidiNoteInfo[midiIndex]->GetNoteName()) == 0)
        {
            pThisInfo = m_pMidiNoteInfo[midiIndex];
            noteFound = true;
        }
    }
    return pThisInfo;
}

/*
================
MidiInfo::GetNoteName

Returns the nearest note name in semitones. GetNoteInfo excludes both endpoint frequencies in Hz.
================
*/
const char *MidiInfo::GetNoteName(float frequency) const
{
    ASSERT(163, m_initialised);
    ASSERT(164, ( frequency >= m_pMidiNoteInfo[0]->GetFrequency() ) && ( frequency <= m_pMidiNoteInfo[kMidiNoteNum - 1]->GetFrequency() ));
    const MidiInfo::MidiNoteInfo *pThisInfo = GetNoteInfo(frequency);
    return pThisInfo->GetNoteName();
}

/*
================
MidiInfo::GetNoteName

Returns the name of a MIDI note number
================
*/
const char *MidiInfo::GetNoteName(unsigned int midiNote) const
{
    ASSERT(172, m_initialised);
    ASSERT(173, ( midiNote >= kMidiNoteStart ) && ( midiNote <= kMidiNoteMax ));
    int midiIndex = midiNote - kMidiNoteStart;
    return m_pMidiNoteInfo[midiIndex]->GetNoteName();
}

/*
================
MidiInfo::GetFrequency

Returns the frequency in Hz for a MIDI note number
================
*/
float MidiInfo::GetFrequency(unsigned int midiNote) const
{
    ASSERT(180, m_initialised);
    ASSERT(181, ( midiNote >= kMidiNoteStart ) && ( midiNote <= kMidiNoteMax ));
    int midiIndex = midiNote - kMidiNoteStart;
    float thisFrequency = m_pMidiNoteInfo[midiIndex]->GetFrequency();
    return thisFrequency;
}

/*
================
MidiInfo::GetFrequency

Returns the frequency in Hz or zero if GetNoteInfo returns NULL. A missing name can overrun the table during lookup.
================
*/
float MidiInfo::GetFrequency(const char *pNoteName) const
{
    ASSERT(191, m_initialised);
    ASSERT(192, pNoteName);
    const MidiInfo::MidiNoteInfo *pThisInfo = GetNoteInfo(pNoteName);
    float thisFreq = 0.0f;
    if (pThisInfo != NULL)
    {
        thisFreq = pThisInfo->GetFrequency();
    }
    return thisFreq;
}

/*
================
MidiInfo::GetMidiNote

Steps up in tenths of a semitone until the computed frequency reaches the input in Hz. A search result of zero gives zero and note 105 gives 128.
================
*/
float MidiInfo::GetMidiNote(float frequency) const
{
    ASSERT(202, m_initialised);
    ASSERT(203, ( frequency >= m_pMidiNoteInfo[0]->GetFrequency() ) && ( frequency <= m_pMidiNoteInfo[kMidiNoteNum - 1]->GetFrequency() ));
    unsigned int midiNote = FindMidiNote(frequency);
    float finalMidiNote;
    if (midiNote == 0)
    {
        finalMidiNote = 0.0f;
    }
    else if (midiNote == kMidiNoteNum - 1)
    {
        // BUG: compares a MIDI number with the last array index, so a result of 105 is treated as out of range.
        finalMidiNote = 128.0f;
    }
    else
    {
        int thisMidiNote;
        float fractionAccumulator = 0.0f;
        float currentNoteFreq = m_pMidiNoteInfo[midiNote - kMidiNoteStart]->GetFrequency();
        float frequencyNominator = 0.0f;
        if (midiNote < kMiddleAMidiNote)
        {
            thisMidiNote = -(int) (kMiddleAMidiNote - midiNote);
        }
        else
        {
            thisMidiNote = midiNote - kMiddleAMidiNote;
        }
        frequencyNominator = thisMidiNote;
        float midFrequency = pow(2.0, (frequencyNominator + 0.5f) / 12.0f) * kMiddleA;
        if (frequency == midFrequency)
        {
            finalMidiNote = midiNote + 0.5f;
        }
        else if (frequency < midFrequency)
        {
            fractionAccumulator += kMidiFloatScalar;
            while (currentNoteFreq < frequency)
            {
                currentNoteFreq = pow(2.0, (frequencyNominator + fractionAccumulator) / 12.0f) * kMiddleA;
                fractionAccumulator = fractionAccumulator + kMidiFloatScalar;
            }
            finalMidiNote = midiNote + (fractionAccumulator - kMidiFloatScalar);
        }
        else
        {
            fractionAccumulator = 0.6f;
            while (currentNoteFreq < frequency)
            {
                currentNoteFreq = pow(2.0, (frequencyNominator + fractionAccumulator) / 12.0f) * kMiddleA;
                fractionAccumulator = fractionAccumulator + kMidiFloatScalar;
            }
            finalMidiNote = midiNote + (fractionAccumulator - kMidiFloatScalar);
        }
    }
    return finalMidiNote;
}

/*
================
MidiInfo::GetMidiNote

Returns the MIDI number or 128 if GetNoteInfo returns NULL. A missing name can overrun the table during lookup.
================
*/
unsigned int MidiInfo::GetMidiNote(const char *pNoteName) const
{
    ASSERT(255, m_initialised);
    unsigned int midiNote = 128;
    const MidiInfo::MidiNoteInfo *pThisInfo = GetNoteInfo(pNoteName);
    if (pThisInfo != NULL)
    {
        midiNote = pThisInfo->GetMidiNote();
    }
    return midiNote;
}

/*
================
MidiInfo::FindMidiNote

Searches for an interval containing the frequency in Hz and returns its lower MIDI number. Both ends are inclusive, so an exact note can select either interval.
================
*/
unsigned int MidiInfo::FindMidiNote(float frequency) const
{
    ASSERT(265, m_initialised);
    ASSERT(266, ( frequency > m_pMidiNoteInfo[0]->GetFrequency() ) && ( frequency < m_pMidiNoteInfo[kMidiNoteNum - 1]->GetFrequency() ));
    unsigned int midiNote = 0;
    int left = 0;
    int midpt = 0;
    // BUG: the upper bound permits reads beyond index 105. The last adjacent pair starts at 104.
    int right = kMidiNoteMax - 1;
    bool targetFound = false;
    float targetFrequency = 0.0f;
    while (left <= right && !targetFound)
    {
        midpt = (left + right) / 2;
        targetFrequency = m_pMidiNoteInfo[midpt]->GetFrequency();
        midiNote = m_pMidiNoteInfo[midpt]->GetMidiNote();
        if (frequency >= targetFrequency && frequency <= m_pMidiNoteInfo[midpt + 1]->GetFrequency())
        {
            targetFound = true;
        }
        else if (frequency > targetFrequency)
        {
            left = midpt + 1;
        }
        else
        {
            right = midpt - 1;
        }
    }
    return midiNote;
}
