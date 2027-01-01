// RetryGame.cpp -- a transient screen that passes the cheat-mode flag to the game and transitions straight to the next screen

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
/*
================
RetryGameScreen::RetryGameScreen

Creates the retry screen with the given name, cheat mode disabled, and instant transitions
================
*/
RetryGameScreen::RetryGameScreen(const std::string &name)
    : m_cheatMode(false)
{
    m_name = name;
    m_transitionOnTime = 0.0f;
    m_transitionOffTime = 0.0f;
}

/*
================
RetryGameScreen::~RetryGameScreen
================
*/
RetryGameScreen::~RetryGameScreen()
{
}

/*
================
RetryGameScreen::UpdateInput
================
*/
void RetryGameScreen::UpdateInput()
{
}

/*
================
RetryGameScreen::UpdateActive

Applies the screen's cheat-mode setting to the game input and immediately transitions to the next screen
================
*/
void RetryGameScreen::UpdateActive(const float elapsed)
{
    g_FE->GetGameIO()->m_in.m_cheatMode = m_cheatMode;
    TransitionTo(GetNextScreen()->GetName());
}

/*
================
RetryGameScreen::Update

Advances the screen's transition state, or runs active update and input handling once active
================
*/
void RetryGameScreen::Update(const float elapsed)
{
    if (m_screenState == Screen_TransitionOff)
    {
        if (!UpdateTransition(elapsed, m_transitionOffTime, TRANSITION_OFF))
        {
            TransitionOffFinished();
        }
    }
    else if (m_screenState == Screen_TransitionOn)
    {
        if (!UpdateTransition(elapsed, m_transitionOnTime, TRANSITION_ON))
        {
            TransitionOnFinished();
        }
    }
    else if (m_screenState == Screen_Active)
    {
        UpdateActive(elapsed);
        UpdateInput();
    }
}

/*
================
RetryGameScreen::Draw
================
*/
void RetryGameScreen::Draw()
{
}

/*
================
RetryGameScreen::OnEnter
================
*/
void RetryGameScreen::OnEnter()
{
}

/*
================
RetryGameScreen::OnExit
================
*/
void RetryGameScreen::OnExit()
{
}

/*
================
RetryGameScreen::OnActive
================
*/
void RetryGameScreen::OnActive()
{
}

/*
================
RetryGameScreen::OnDeactive
================
*/
void RetryGameScreen::OnDeactive()
{
}

/*
================
RetryGameScreen::UnloadAssets
================
*/
void RetryGameScreen::UnloadAssets()
{
}

/*
================
RetryGameScreen::LoadAssets
================
*/
void RetryGameScreen::LoadAssets()
{
}
}
