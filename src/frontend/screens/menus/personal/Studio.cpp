// Studio.cpp -- the studio screen, an empty screen that only returns to the previous screen

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
/*
================
StudioScreen::StudioScreen

Creates the studio screen with the given name and zero transition times
================
*/
StudioScreen::StudioScreen(const std::string &name)
{
    m_name = name;
    m_transitionOnTime = 0.0f;
    m_transitionOffTime = 0.0f;
}

/*
================
StudioScreen::~StudioScreen
================
*/
StudioScreen::~StudioScreen()
{
}

/*
================
StudioScreen::UpdateInput

Back returns to the previous screen unless Go was pressed on the same frame
================
*/
void StudioScreen::UpdateInput()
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
StudioScreen::UpdateActive
================
*/
void StudioScreen::UpdateActive(const float elapsed)
{
    Screen::UpdateActive(elapsed);
}

/*
================
StudioScreen::Draw
================
*/
void StudioScreen::Draw()
{
    Screen::Draw();
}

/*
================
StudioScreen::OnEnter
================
*/
void StudioScreen::OnEnter()
{
    Screen::OnEnter();
}

/*
================
StudioScreen::OnExit
================
*/
void StudioScreen::OnExit()
{
    Screen::OnExit();
}

/*
================
StudioScreen::OnActive
================
*/
void StudioScreen::OnActive()
{
    Screen::OnActive();
}

/*
================
StudioScreen::OnDeactive
================
*/
void StudioScreen::OnDeactive()
{
    Screen::OnDeactive();
}

/*
================
StudioScreen::UnloadAssets
================
*/
void StudioScreen::UnloadAssets()
{
}

/*
================
StudioScreen::LoadAssets
================
*/
void StudioScreen::LoadAssets()
{
}
}
