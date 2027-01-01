// GigMode.cpp -- gig mode menu screen that launches a test set list

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
/*
================
GigModeScreen::GigModeScreen

Sets the screen name, mode, and 0.3-second transition times, and logs the screen name
================
*/
GigModeScreen::GigModeScreen(const std::string &name, int screenMode)
    : m_screenMode(screenMode)
{
    zoePrintf("gig mode screen %s\n", name.c_str());
    m_name = name;
    m_transitionOnTime = 0.3f;
    m_transitionOffTime = 0.3f;
}

/*
================
GigModeScreen::~GigModeScreen
================
*/
GigModeScreen::~GigModeScreen()
{
}

/*
================
GigModeScreen::UpdateInput

On the first controller, Go prepares a test gig and Back returns to the previous screen
================
*/
void GigModeScreen::UpdateInput()
{
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        if (pad->IsPressed(zoePad::Pad::kGo, 0))
        {
            SetupWithTestData();
        }
        else if (pad->IsPressed(zoePad::Pad::kBack, 0))
        {
            TransitionBack();
        }
    }
}

/*
================
GigModeScreen::UpdateActive
================
*/
void GigModeScreen::UpdateActive(const float elapsed)
{
    Screen::UpdateActive(elapsed);
}

/*
================
GigModeScreen::Draw
================
*/
void GigModeScreen::Draw()
{
    Screen::Draw();
}

/*
================
GigModeScreen::OnEnter
================
*/
void GigModeScreen::OnEnter()
{
    Screen::OnEnter();
}

/*
================
GigModeScreen::OnExit

Leaves the screen and turns off the frontend background
================
*/
void GigModeScreen::OnExit()
{
    Screen::OnExit();
    g_FE->SetDrawBackground(false);
}

/*
================
GigModeScreen::UnloadAssets
================
*/
void GigModeScreen::UnloadAssets()
{
}

/*
================
GigModeScreen::LoadAssets
================
*/
void GigModeScreen::LoadAssets()
{
}

/*
================
GigModeScreen::SetupWithTestData

Adds five songs to the set list and goes to the screen returned by PrepareGig
================
*/
void GigModeScreen::SetupWithTestData()
{
    // BUG: doesn't clear the set list first. On a second visit it is full and the ASSERT in AddSong fails.
    m_setList.AddSong("25");
    m_setList.AddSong("6");
    m_setList.AddSong("24");
    m_setList.AddSong("4");
    m_setList.AddSong("34");
    std::string nextScreen = m_setList.PrepareGig();
    TransitionTo(nextScreen);
}
}
