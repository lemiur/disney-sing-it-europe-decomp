// MidiInfo.h -- inline accessors for a MIDI note's name, frequency, and number, and for the lowest and highest notes

#include "game.h"

/*
================
MidiInfo::MidiNoteInfo::GetNoteName
================
*/
inline const char *MidiInfo::MidiNoteInfo::GetNoteName() const
{
    return m_pNoteName;
}

/*
================
MidiInfo::MidiNoteInfo::GetFrequency
================
*/
inline float MidiInfo::MidiNoteInfo::GetFrequency() const
{
    return m_frequency;
}

/*
================
MidiInfo::MidiNoteInfo::GetMidiNote
================
*/
inline unsigned int MidiInfo::MidiNoteInfo::GetMidiNote() const
{
    return m_midiNote;
}

/*
================
MidiInfo::GetMidiNoteMin

Returns the lowest note entry in the MIDI table
================
*/
inline const MidiInfo::MidiNoteInfo *MidiInfo::GetMidiNoteMin() const
{
    return m_pMidiNoteInfo[0];
}

/*
================
MidiInfo::GetMidiNoteMax

Returns the highest note entry, the last of the 106 entries in the MIDI table
================
*/
inline const MidiInfo::MidiNoteInfo *MidiInfo::GetMidiNoteMax() const
{
    return m_pMidiNoteInfo[kMidiNoteNum - 1];
}
