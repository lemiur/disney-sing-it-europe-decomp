// HighScores.h -- inline functions of the high scores screen

#include "game.h"

namespace Frontend
{
/*
================
HighScores::SetNextScreen

Sets the name of the screen to transition to next
================
*/
inline void HighScores::SetNextScreen(std::string next)
{
    m_nextScreen = next;
}
}
