// ProfileScreen.cpp -- profile menu screen with no options of its own, stepping back when Back is pressed

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
/*
================
ProfileScreen::ProfileScreen

Names the screen and starts it with instant transitions on and off
================
*/
ProfileScreen::ProfileScreen(const std::string &name)
{
    m_name = name;
    m_transitionOnTime = 0.0f;
    m_transitionOffTime = 0.0f;
}

/*
================
ProfileScreen::~ProfileScreen
================
*/
ProfileScreen::~ProfileScreen()
{
}

/*
================
ProfileScreen::UpdateInput

Back returns to the previous screen unless Go was pressed on the same frame
================
*/
void ProfileScreen::UpdateInput()
{
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        if (pad->IsPressed(zoePad::Pad::kGo, 0))
        {
            return;
        }
        if (pad->IsPressed(zoePad::Pad::kBack, 0))
        {
            TransitionBack();
        }
    }
}

/*
================
ProfileScreen::UpdateActive
================
*/
void ProfileScreen::UpdateActive(const float elapsed)
{
    Screen::UpdateActive(elapsed);
}

/*
================
ProfileScreen::Draw
================
*/
void ProfileScreen::Draw()
{
    Screen::Draw();
}

/*
================
ProfileScreen::OnEnter
================
*/
void ProfileScreen::OnEnter()
{
    Screen::OnEnter();
}

/*
================
ProfileScreen::OnExit
================
*/
void ProfileScreen::OnExit()
{
    Screen::OnExit();
}

/*
================
ProfileScreen::OnActive
================
*/
void ProfileScreen::OnActive()
{
    Screen::OnActive();
}

/*
================
ProfileScreen::OnDeactive
================
*/
void ProfileScreen::OnDeactive()
{
    Screen::OnDeactive();
}

/*
================
ProfileScreen::UnloadAssets
================
*/
void ProfileScreen::UnloadAssets()
{
}

/*
================
ProfileScreen::LoadAssets
================
*/
void ProfileScreen::LoadAssets()
{
}
}
