// PageData.cpp -- a page of notes and lyrics in a song: its timing span and note range

#include "game.h"

namespace SongData
{
/*
================
Page::Page

Creates a page with its ID, whether it is spoken, and which microphone sings it.
The note range is not set until CalculateNoteRange is called.
================
*/
Page::Page(unsigned int id, bool spoken, Player::PlayerMicHolder micHolder)
    : m_id(id), m_spoken(spoken), m_MicHolder(micHolder)
{
}

/*
================
Page::GetStartTime

Returns the start time of the first note on the page. The page must contain at least one note.
================
*/
float Page::GetStartTime() const
{
    ASSERT(33, !m_notes.empty());
    return m_notes[0].GetStartTime();
}

/*
================
Page::GetEndTime

Returns the end time of the last note on the page. The page must contain at least one note.
================
*/
float Page::GetEndTime() const
{
    ASSERT(44, !m_notes.empty());
    m_notes.back().GetStartTime(); // return value is unused
    return m_notes.back().GetEndTime();
}

/*
================
Page::GetPageTime

Returns the duration of the page from its first note's start time to its last note's end time
================
*/
float Page::GetPageTime() const
{
    float startPageTime = GetStartTime();
    float endPageTime = GetEndTime();
    float PageTime = endPageTime - startPageTime;
    return PageTime;
}

/*
================
Page::CalculateNoteRange

Finds the lowest and highest note values across the page's notes.
If the page has no notes, defaults the range to 37 through 70.
================
*/
void Page::CalculateNoteRange()
{
    if (m_notes.empty())
    {
        m_LowestNote = 37;
        m_HighestNote = 70;
    }
    else
    {
        std::vector<Note>::iterator it = m_notes.begin();
        m_LowestNote = m_notes[0].GetNote();
        m_HighestNote = m_notes[0].GetNote();
        ++it;
        for (; it != m_notes.end(); ++it)
        {
            if (it->GetNote() < m_LowestNote)
            {
                m_LowestNote = it->GetNote();
            }
            else if (it->GetNote() > m_HighestNote)
            {
                m_HighestNote = it->GetNote();
            }
        }
    }
}
}
