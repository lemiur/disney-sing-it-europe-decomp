// note.h -- a note in song data: pitch, special flag, time span, and whether its start and end are close to the target

#include "game.h"

namespace SongData
{
/*
================
Note::Note

Creates a note with the given pitch, special flag, and time span, marked close to the target at both ends
================
*/
inline Note::Note(const char note, const bool specialNote, const float startTime, const float endTime)
    : m_note(note), m_SpecialNote(specialNote), m_startTime(startTime), m_endTime(endTime), m_closeToTargetStart(true), m_closeToTargetEnd(true)
{
}

/*
================
Note::Note

Creates an empty note at pitch 0 and time 0, not special, marked close to the target at both ends
================
*/
inline Note::Note()
    : m_note(0), m_SpecialNote(false), m_startTime(0.0f), m_endTime(0.0f), m_closeToTargetStart(true), m_closeToTargetEnd(true)
{
}

/*
================
Note::GetNote
================
*/
inline char Note::GetNote() const
{
    return m_note;
}

/*
================
Note::GetStartTime
================
*/
inline float Note::GetStartTime() const
{
    return m_startTime;
}

/*
================
Note::GetEndTime
================
*/
inline float Note::GetEndTime() const
{
    return m_endTime;
}

/*
================
Note::SetEndTime
================
*/
inline void Note::SetEndTime(const float time)
{
    m_endTime = time;
}

/*
================
Note::GetLength

Returns the note's duration between its start and end times
================
*/
inline const float Note::GetLength() const
{
    return m_endTime - m_startTime;
}

/*
================
Note::CloseToTargetStart

Returns whether the note's start is marked close to the target
================
*/
inline const bool Note::CloseToTargetStart() const
{
    return m_closeToTargetStart;
}

/*
================
Note::CloseToTargetStart

Sets whether the note's start is close to the target
================
*/
inline void Note::CloseToTargetStart(const bool isClose)
{
    m_closeToTargetStart = isClose;
}

/*
================
Note::CloseToTargetEnd

Returns whether the note's end is marked close to the target
================
*/
inline const bool Note::CloseToTargetEnd() const
{
    return m_closeToTargetEnd;
}

/*
================
Note::CloseToTargetEnd

Sets whether the note's end is close to the target
================
*/
inline void Note::CloseToTargetEnd(const bool isClose)
{
    m_closeToTargetEnd = isClose;
}

/*
================
Note::operator=

Copies all fields from another note and returns this note
================
*/
inline const Note &Note::operator=(const Note &other)
{
    m_note = other.m_note;
    m_SpecialNote = other.m_SpecialNote;
    m_startTime = other.m_startTime;
    m_endTime = other.m_endTime;
    m_closeToTargetStart = other.m_closeToTargetStart;
    m_closeToTargetEnd = other.m_closeToTargetEnd;
    return *this;
}
}
