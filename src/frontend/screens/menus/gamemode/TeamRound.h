// TeamRound.h -- inline helpers for the team round menu screen

#include "game.h"

namespace Frontend
{
/*
================
TeamRoundScreen::ScrollSelectionActionStatic

Forwards a scrolling menu selection callback to the team round screen
================
*/
inline void TeamRoundScreen::ScrollSelectionActionStatic(void *context, int which)
{
    static_cast<TeamRoundScreen *>(context)->ScrollSelectionAction(which);
}
}

