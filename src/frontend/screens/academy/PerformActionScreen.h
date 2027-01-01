// PerformActionScreen.h -- a screen that performs an Action, and its Action base

#include "game.h"

namespace Frontend
{
/*
================
PerformActionScreen::Action::~Action
================
*/
inline PerformActionScreen::Action::~Action()
{
}

/*
================
PerformActionScreen::GetAction
================
*/
inline PerformActionScreen::Action *PerformActionScreen::GetAction() const
{
    return m_action;
}
}
