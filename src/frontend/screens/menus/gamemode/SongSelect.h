// SongSelect.h -- inline helpers of the song selection screen: transition length, gig mode check, and active player toggle

#include "game.h"

namespace Frontend
{
/*
================
SongSelectScreen::SetLongTransition

Requests the long transition for the song selection screen
================
*/
inline void SongSelectScreen::SetLongTransition()
{
    m_longTransition = true;
}

/*
================
SongSelectScreen::IsGigMode

Returns true when the screen is in single-player or multiplayer gig mode
================
*/
inline bool SongSelectScreen::IsGigMode()
{
    return m_screenMode == SCREEN_MODE_GIG_SINGLE || m_screenMode == SCREEN_MODE_GIG_MULTI;
}

/*
================
SongSelectScreen::ToggleActivePlayer

Switches the active player between player 1 (0) and player 2 (1) when not in a single-player mode
================
*/
inline void SongSelectScreen::ToggleActivePlayer()
{
    if (!IsSinglePlayerGameMode())
    {
        m_activePlayer = (m_activePlayer == 0);
    }
}
}
