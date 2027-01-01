// AcademyWarmUp.cpp -- the Sing It Academy warm-up screen

#include "game.h"
#include "zoeMath.h"

static unsigned int RED = Frontend::RED_MASK | Frontend::ALPHA_MASK;

namespace Frontend
{
/*
================
WarmUpScreen::WarmUpScreen

Names the warm-up screen and clears its transition times so it appears and disappears at once
================
*/
WarmUpScreen::WarmUpScreen(const std::string &name)
{
    m_name = name;
    m_transitionOnTime = 0.0f;
    m_transitionOffTime = 0.0f;
}

/*
================
WarmUpScreen::~WarmUpScreen
================
*/
WarmUpScreen::~WarmUpScreen()
{
}

/*
================
WarmUpScreen::Update
================
*/
void WarmUpScreen::Update(const float elapsed)
{
    Screen::Update(elapsed);
}

/*
================
WarmUpScreen::UpdateTransition
================
*/
bool WarmUpScreen::UpdateTransition(const float elapsed, float time, int direction)
{
    return Screen::UpdateTransition(elapsed, time, direction);
}

/*
================
WarmUpScreen::UpdateInput

Returns to the previous screen when player 1 presses Back
================
*/
void WarmUpScreen::UpdateInput()
{
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        if (pad->IsPressed(zoePad::Pad::kBack, 0))
        {
            TransitionBack();
        }
    }
}

/*
================
WarmUpScreen::UpdatActive

Forwards the active-state update to the base screen
================
*/
void WarmUpScreen::UpdatActive(const float elapsed)
{
    // BUG: misspelled; declares a new virtual function instead of overriding Screen::UpdateActive
    Screen::UpdateActive(elapsed);
}

/*
================
WarmUpScreen::Draw

Fills the screen with cream before drawing the base screen
================
*/
void WarmUpScreen::Draw()
{
    zoeGlColor(NICE_CREME);
    zoeGlDrawQuadTL(0.0f, 0.0f, 0.0f, xPos(1.0f), yPos(1.0f));
    Screen::Draw();
}

/*
================
WarmUpScreen::OnEnter

Selects exercise zero and clears the second-attempt flag, marks the warm-up finished for the current player, and unlocks the pitch lesson
================
*/
void WarmUpScreen::OnEnter()
{
    Screen::OnEnter();
    m_Exercise = 0;
    m_2ndAttempt = false;
    Academy::GetPlayerDataManager()->GetCurrPlayerData()->WarmUp()->SetFinished();
    Academy::GetPlayerDataManager()->GetCurrPlayerData()->Pitch()->Unlock();
}

/*
================
WarmUpScreen::OnExit
================
*/
void WarmUpScreen::OnExit()
{
    Screen::OnExit();
}

/*
================
WarmUpScreen::OnActive
================
*/
void WarmUpScreen::OnActive()
{
}

/*
================
WarmUpScreen::OnDeactive
================
*/
void WarmUpScreen::OnDeactive()
{
}

/*
================
WarmUpScreen::LoadAssets
================
*/
void WarmUpScreen::LoadAssets()
{
}

/*
================
WarmUpScreen::UnloadAssets
================
*/
void WarmUpScreen::UnloadAssets()
{
}
}
