// PageData.h -- inline accessors for a page of a song: note range, spoken state and microphone assignment

#include "game.h"

namespace SongData
{
/*
================
Page::GetLowestNote
================
*/
inline unsigned int Page::GetLowestNote()
{
    return m_LowestNote;
}

/*
================
Page::GetHighestNote
================
*/
inline unsigned int Page::GetHighestNote()
{
    return m_HighestNote;
}

/*
================
Page::GetSpoken

Always returns false, ignoring the page's spoken flag
================
*/
inline bool Page::GetSpoken()
{
    return false;
}

/*
================
Page::GetMicrophone

Returns which player or players sing the page
================
*/
inline Player::PlayerMicHolder Page::GetMicrophone()
{
    return m_MicHolder;
}
}
