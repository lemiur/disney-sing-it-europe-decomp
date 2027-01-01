// SetupGameAction.cpp -- Academy action that applies prepared game settings to the front end

#include "game.h"
#include "zoeMath.h"

namespace Academy
{
/*
================
SetupGameAction::SetupGameAction

Stores the game settings to apply when the action runs
================
*/
SetupGameAction::SetupGameAction(const GameIO &io)
    : m_io(io)
{
}

/*
================
SetupGameAction::~SetupGameAction
================
*/
SetupGameAction::~SetupGameAction()
{
}

/*
================
SetupGameAction::Perform

Replaces the front end's game settings with the copy stored in this action
================
*/
void SetupGameAction::Perform()
{
    GameIO *g_io = Frontend::g_FE->GetGameIO();
    *g_io = m_io;
}
}

