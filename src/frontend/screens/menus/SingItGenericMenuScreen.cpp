// SingItGenericMenuScreen.cpp -- base screen that hosts and updates a generic Sing It menu

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
/*
================
SingItGenericMenuScreen::SingItGenericMenuScreen

Creates the generic menu with the supplied name
================
*/
SingItGenericMenuScreen::SingItGenericMenuScreen(const std::string &name)
    : m_menu(name)
{
}

/*
================
SingItGenericMenuScreen::~SingItGenericMenuScreen
================
*/
SingItGenericMenuScreen::~SingItGenericMenuScreen()
{
}

/*
================
SingItGenericMenuScreen::Update

Updates the screen and advances the generic menu's transition
================
*/
void SingItGenericMenuScreen::Update(const float elapsed)
{
    Screen::Update(elapsed);
    m_menu.UpdateTransition(elapsed, TRANSITION_ON);
}

/*
================
SingItGenericMenuScreen::UpdateActive

Updates the screen and its generic menu while the screen is active
================
*/
void SingItGenericMenuScreen::UpdateActive(const float elapsed)
{
    Screen::UpdateActive(elapsed);
    m_menu.Update(elapsed);
}

/*
================
SingItGenericMenuScreen::OnEnter

Enters the screen with menu controls disabled until the screen becomes active
================
*/
void SingItGenericMenuScreen::OnEnter()
{
    Screen::OnEnter();
    m_menu.EnableControls(false);
}

/*
================
SingItGenericMenuScreen::OnExit
================
*/
void SingItGenericMenuScreen::OnExit()
{
    Screen::OnExit();
}

/*
================
SingItGenericMenuScreen::OnActive

Activates the generic menu and enables player input once the screen becomes active
================
*/
void SingItGenericMenuScreen::OnActive()
{
    m_menu.OnActive();
    m_menu.EnableControls(true);
    Screen::OnActive();
}

/*
================
SingItGenericMenuScreen::OnDeactive

Deactivates the generic menu and disables player input when the screen stops being active
================
*/
void SingItGenericMenuScreen::OnDeactive()
{
    m_menu.OnDeactive();
    m_menu.EnableControls(false);
    Screen::OnDeactive();
}
}
