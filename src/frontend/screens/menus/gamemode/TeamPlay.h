// TeamPlay.h -- inline callback for the team play setup screen

#include "game.h"

namespace Frontend
{
/*
================
TeamPlayScreen::ScrollSelectionActionStatic

Forwards a scrolling menu selection callback to the TeamPlayScreen instance in context
================
*/
inline void TeamPlayScreen::ScrollSelectionActionStatic(void *context, int which)
{
    static_cast<TeamPlayScreen *>(context)->ScrollSelectionAction(which);
}
}

