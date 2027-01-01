// Backplate.h -- inline state functions for the song renderer's bar backplate

#include "game.h"

namespace SongRenderer
{
/*
================
Backplate::IsOpen

Returns true while the bar backplate is fully open and idling
================
*/
inline const bool Backplate::IsOpen() const
{
    return m_eBarBackgroudState == kIdle;
}

/*
================
Backplate::Close

Starts closing the bar backplate
================
*/
inline void Backplate::Close()
{
    m_eBarBackgroudState = kClose;
}
}
