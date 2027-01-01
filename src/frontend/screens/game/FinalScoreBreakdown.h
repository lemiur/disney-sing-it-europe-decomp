// FinalScoreBreakdown.h -- inline methods of the final score breakdown screen

#include "game.h"

namespace Frontend
{
/*
================
FinalScoreBreakdown::SetNextScreen
================
*/
inline void FinalScoreBreakdown::SetNextScreen(const std::string &nextScreen)
{
    m_nextScreen = nextScreen;
}
}
