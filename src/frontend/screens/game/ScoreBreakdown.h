// ScoreBreakdown.h -- score breakdown screen: setting the screen that follows it

#include "game.h"

namespace Frontend
{
/*
================
ScoreBreakdown::SetNextScreen
================
*/
inline void ScoreBreakdown::SetNextScreen(const std::string &nextScreen)
{
    m_nextScreen = nextScreen;
}
}
