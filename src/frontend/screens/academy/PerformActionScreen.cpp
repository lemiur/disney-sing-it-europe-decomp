// PerformActionScreen.cpp -- a screen that runs an action on entry and transitions to the next screen

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
/*
================
PerformActionScreen::PerformActionScreen

Sets the screen's name and takes ownership of the action to run on entry.
The screen deletes the action when it is replaced or destroyed.
================
*/
PerformActionScreen::PerformActionScreen(const std::string &name, PerformActionScreen::Action *action)
    : m_action(action)
{
    m_name = name;
}

/*
================
PerformActionScreen::~PerformActionScreen

Deletes the owned action
================
*/
PerformActionScreen::~PerformActionScreen()
{
    delete m_action;
}

/*
================
PerformActionScreen::SetAction

Replaces the screen's action, deleting any previous one and taking ownership of the new one
================
*/
void PerformActionScreen::SetAction(PerformActionScreen::Action *action)
{
    delete m_action;
    m_action = action;
}

/*
================
PerformActionScreen::SetNextScreen

Sets the name of the screen to transition to after the action runs
================
*/
void PerformActionScreen::SetNextScreen(const std::string &nextScreen)
{
    m_nextScreen = nextScreen;
}

/*
================
PerformActionScreen::OnEnter

Runs the screen's action and immediately transitions to the next screen.
Both the action and next screen name must be set before entering the screen.
================
*/
void PerformActionScreen::OnEnter()
{
    ASSERT(35, m_action);
    ASSERT(36, !m_nextScreen.empty());
    Screen::OnEnter();
    m_action->Perform();
    TransitionTo(m_nextScreen);
}
}
