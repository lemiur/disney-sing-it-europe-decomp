// ChallengeMode.cpp -- stub screen for Challenge Mode; only lets the player go back

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
/*
================
ChallengeModeScreen::ChallengeModeScreen

Names the screen and sets its enter and exit transition times to 0.3 seconds
================
*/
ChallengeModeScreen::ChallengeModeScreen(const std::string &name)
{
    m_name = name;
    m_transitionOnTime = 0.3f;
    m_transitionOffTime = 0.3f;
}

/*
================
ChallengeModeScreen::~ChallengeModeScreen
================
*/
ChallengeModeScreen::~ChallengeModeScreen()
{
}

/*
================
ChallengeModeScreen::UpdateInput

Returns to the previous screen when player 1 presses Back. Pressing Go does nothing and skips the Back check.
================
*/
void ChallengeModeScreen::UpdateInput()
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
ChallengeModeScreen::UpdateActive
================
*/
void ChallengeModeScreen::UpdateActive(const float elapsed)
{
    Screen::UpdateActive(elapsed);
}

/*
================
ChallengeModeScreen::Draw
================
*/
void ChallengeModeScreen::Draw()
{
    Screen::Draw();
}

/*
================
ChallengeModeScreen::OnEnter
================
*/
void ChallengeModeScreen::OnEnter()
{
    Screen::OnEnter();
}

/*
================
ChallengeModeScreen::OnExit
================
*/
void ChallengeModeScreen::OnExit()
{
    Screen::OnExit();
}

/*
================
ChallengeModeScreen::UnloadAssets
================
*/
void ChallengeModeScreen::UnloadAssets()
{
}

/*
================
ChallengeModeScreen::LoadAssets
================
*/
void ChallengeModeScreen::LoadAssets()
{
}
}
