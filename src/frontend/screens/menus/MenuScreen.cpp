// MenuScreen.cpp -- base screen that holds a menu and enables its controls while active

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
/*
================
MenuScreen::MenuScreen

Creates the screen's menu with the given name
================
*/
MenuScreen::MenuScreen(const std::string &name)
    : m_menu(name)
{
}

/*
================
MenuScreen::~MenuScreen
================
*/
MenuScreen::~MenuScreen()
{
}

/*
================
MenuScreen::UpdateInput
================
*/
void MenuScreen::UpdateInput()
{
    Screen::UpdateInput();
}

/*
================
MenuScreen::UpdateActive

Updates the screen and its menu each frame while the screen is active
================
*/
void MenuScreen::UpdateActive(const float elapsed)
{
    Screen::UpdateActive(elapsed);
    m_menu.Update(elapsed);
}

/*
================
MenuScreen::Draw
================
*/
void MenuScreen::Draw()
{
    Screen::Draw();
}

/*
================
MenuScreen::OnEnter

Enters the screen and keeps menu controls disabled until the screen becomes active
================
*/
void MenuScreen::OnEnter()
{
    Screen::OnEnter();
    m_menu.EnableControls(false);
}

/*
================
MenuScreen::OnExit
================
*/
void MenuScreen::OnExit()
{
    Screen::OnExit();
}

/*
================
MenuScreen::OnActive

Activates the screen and enables menu controls so the player can navigate the menu
================
*/
void MenuScreen::OnActive()
{
    Screen::OnActive();
    m_menu.EnableControls(true);
}

/*
================
MenuScreen::OnDeactive

Deactivates the screen and disables menu controls
================
*/
void MenuScreen::OnDeactive()
{
    Screen::OnDeactive();
    m_menu.EnableControls(false);
}

/*
================
MenuScreen::UnloadAssets
================
*/
void MenuScreen::UnloadAssets()
{
    Screen::UnloadAssets();
}

/*
================
MenuScreen::LoadAssets
================
*/
void MenuScreen::LoadAssets()
{
    Screen::LoadAssets();
}
}
