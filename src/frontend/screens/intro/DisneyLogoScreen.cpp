// DisneyLogoScreen.cpp -- intro screen that plays the Disney logo video before the memory card check

#include "game.h"
#include "zoeMath.h"

static unsigned int RED = Frontend::RED_MASK | Frontend::ALPHA_MASK;

namespace Frontend
{
/*
================
DisneyLogoScreen::DisneyLogoScreen

Sets up the Disney logo intro screen with no fade transitions and the memory card screen as its target
================
*/
DisneyLogoScreen::DisneyLogoScreen(const std::string &name)
{
    m_name = name;
    m_transitionOnTime = 0.0f;
    m_transitionOffTime = 0.0f;
    m_nextScreen = "MemoryCard";
    m_video = NULL;
}

/*
================
DisneyLogoScreen::~DisneyLogoScreen
================
*/
DisneyLogoScreen::~DisneyLogoScreen()
{
}

/*
================
DisneyLogoScreen::UpdateInput

Lets player one skip the Disney logo with Start or Go once it has been shown for over a second
================
*/
void DisneyLogoScreen::UpdateInput()
{
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        static const float minHoldTime = 1.0f;
        if (m_ScreenDisplayForTime > minHoldTime)
        {
            if (pad->IsPressed(zoePad::Pad::kStart, 0) || pad->IsPressed(zoePad::Pad::kGo, 0))
            {
                Exit();
            }
        }
    }
}

/*
================
DisneyLogoScreen::UpdateActive

Tracks how long the logo has been on screen and exits once the video finishes playing
================
*/
void DisneyLogoScreen::UpdateActive(const float elapsed)
{
    m_ScreenDisplayForTime += elapsed;
    if (m_video->IsFinishedPlaying())
    {
        Exit();
    }
}

/*
================
DisneyLogoScreen::Update

Advances transitions. While active, checks for the end of the video and polls for skip input.
================
*/
void DisneyLogoScreen::Update(const float elapsed)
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
DisneyLogoScreen::Draw

Draws the Disney logo video across the full screen
================
*/
void DisneyLogoScreen::Draw()
{
    m_video->Render(0.0f, 0.0f, g_kGameWidth, g_kGameHeight);
}

/*
================
DisneyLogoScreen::OnEnter

Resets the display timer and starts streaming the Disney logo video with sound
================
*/
void DisneyLogoScreen::OnEnter()
{
    m_ScreenDisplayForTime = 0.0f;
    std::string video_filename("frontend/common/videos/disney/disney.vid");
    m_video = g_videoSystem->CreateVideo(video_filename, VIDEO_USE_SOUND | VIDEO_STREAM_FROM_DISK);
    ASSERT(151, m_video);
    m_video->Play();
}

/*
================
DisneyLogoScreen::OnExit

Releases the Disney logo video from the video system
================
*/
void DisneyLogoScreen::OnExit()
{
    g_videoSystem->RemoveVideo(m_video);
    m_video = NULL;
}

/*
================
DisneyLogoScreen::Exit
================
*/
void DisneyLogoScreen::Exit()
{
    TransitionTo(m_nextScreen);
}

/*
================
DisneyLogoScreen::OnActive
================
*/
void DisneyLogoScreen::OnActive()
{
}

/*
================
DisneyLogoScreen::OnDeactive
================
*/
void DisneyLogoScreen::OnDeactive()
{
}

/*
================
DisneyLogoScreen::UnloadAssets
================
*/
void DisneyLogoScreen::UnloadAssets()
{
}

/*
================
DisneyLogoScreen::LoadAssets
================
*/
void DisneyLogoScreen::LoadAssets()
{
}
}
