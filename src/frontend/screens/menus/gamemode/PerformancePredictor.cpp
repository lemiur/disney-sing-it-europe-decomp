// PerformancePredictor.cpp -- placeholder screen for the performance predictor

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
/*
================
PerformancePredictorScreen::PerformancePredictorScreen

Stores the screen name and sets instant entry and exit transitions
================
*/
PerformancePredictorScreen::PerformancePredictorScreen(const std::string &name)
{
    m_name = name;
    m_transitionOnTime = 0.0f;
    m_transitionOffTime = 0.0f;
}

/*
================
PerformancePredictorScreen::~PerformancePredictorScreen
================
*/
PerformancePredictorScreen::~PerformancePredictorScreen()
{
}

/*
================
PerformancePredictorScreen::UpdateInput

Returns to the previous screen when Back is pressed on controller 0. Pressing Go does nothing and returns early.
================
*/
void PerformancePredictorScreen::UpdateInput()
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
PerformancePredictorScreen::UpdateActive
================
*/
void PerformancePredictorScreen::UpdateActive(const float elapsed)
{
    Screen::UpdateActive(elapsed);
}

/*
================
PerformancePredictorScreen::Draw
================
*/
void PerformancePredictorScreen::Draw()
{
    Screen::Draw();
}

/*
================
PerformancePredictorScreen::OnEnter
================
*/
void PerformancePredictorScreen::OnEnter()
{
    Screen::OnEnter();
}

/*
================
PerformancePredictorScreen::OnExit
================
*/
void PerformancePredictorScreen::OnExit()
{
    Screen::OnExit();
}

/*
================
PerformancePredictorScreen::OnActive
================
*/
void PerformancePredictorScreen::OnActive()
{
    Screen::OnActive();
}

/*
================
PerformancePredictorScreen::OnDeactive
================
*/
void PerformancePredictorScreen::OnDeactive()
{
    Screen::OnDeactive();
}

/*
================
PerformancePredictorScreen::UnloadAssets
================
*/
void PerformancePredictorScreen::UnloadAssets()
{
}

/*
================
PerformancePredictorScreen::LoadAssets
================
*/
void PerformancePredictorScreen::LoadAssets()
{
}
}
