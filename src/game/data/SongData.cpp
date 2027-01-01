// SongData.cpp -- a song's lyric pages and overall note range

#include "game.h"

namespace SongData
{
/*
================
Song::Song

Starts with no pages and an inverted range (80 to 0), which UpdateNoteRange widens
================
*/
Song::Song()
    : m_LowestNote(80), m_HighestNote(0)
{
}

/*
================
Song::~Song

Clears the song's pages and releases the page vector's memory
================
*/
Song::~Song()
{
    m_pages.clear();
    std::vector<Page>(m_pages).swap(m_pages);
}

/*
================
Song::UpdateNoteRange

Widens the range to the notes of all pages. A lowest note of 36 is ignored; that page's highest note still counts.
Then adds one note at each end.
================
*/
void Song::UpdateNoteRange()
{
    std::vector<Page>::iterator i;
    for (i = m_pages.begin(); i != m_pages.end(); ++i)
    {
        if (i->GetLowestNote() != 36 && i->GetLowestNote() < m_LowestNote)
        {
            m_LowestNote = i->GetLowestNote();
        }
        if (i->GetHighestNote() > m_HighestNote)
        {
            m_HighestNote = i->GetHighestNote();
        }
    }
    m_LowestNote--;
    m_HighestNote++;
}

/*
================
Song::GetLowestNote
================
*/
const unsigned int Song::GetLowestNote() const
{
    return m_LowestNote;
}

/*
================
Song::GetHighestNote
================
*/
const unsigned int Song::GetHighestNote() const
{
    return m_HighestNote;
}
}
