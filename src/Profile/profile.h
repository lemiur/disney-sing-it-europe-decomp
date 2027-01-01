// profile.h -- inline methods of the player profile and its song score table

#include "game.h"

namespace Profile_Space
{
/*
================
Profile::ScoreTable::ScoreTable

Starts a song's score table empty, with zero entries and zero plays. The duet and solo flags are left uninitialised.
================
*/
inline Profile::ScoreTable::ScoreTable()
{
    NumEntries = 0;
    TimesSung = 0;
}

/*
================
Profile::SetVirgin

guess: Marks whether the profile is still in its initial unused state
================
*/
inline void Profile::SetVirgin(bool bVirgin)
{
    m_VirginProfile = bVirgin;
}
}
