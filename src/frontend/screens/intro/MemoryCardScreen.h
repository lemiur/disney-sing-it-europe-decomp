// MemoryCardScreen.h -- startup memory card screen: inline new-profile state

#include "game.h"

namespace Frontend
{
/*
================
MemoryCardScreen::GetCreatedNewProfile

Returns true when no existing profile was loaded and the new profile has not yet been handled
================
*/
inline bool MemoryCardScreen::GetCreatedNewProfile() const
{
    return !m_bWasProfileLoaded;
}

/*
================
MemoryCardScreen::HandledCreatedNewProfile

Marks the newly created profile as handled
================
*/
inline void MemoryCardScreen::HandledCreatedNewProfile()
{
    m_bWasProfileLoaded = true;
}
}
