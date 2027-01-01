// ZoeModeLogoScreen.cpp -- intro screen that plays the Zoe Mode logo video and overlays the build timestamp

#include "game.h"
#include "zoeMath.h"

static unsigned int RED = Frontend::RED_MASK | Frontend::ALPHA_MASK;

namespace Frontend
{
static void RenderTimeStamp();

/*
================
ZoeModeLogoScreen::ZoeModeLogoScreen

Creates the Zoe Mode logo intro screen, which transitions straight into the Disney logo screen
================
*/
ZoeModeLogoScreen::ZoeModeLogoScreen(const std::string &name)
{
    m_name = name;
    m_transitionOnTime = 0.0f;
    m_transitionOffTime = 0.0f;
    m_nextScreen = "DisneyLogo";
    m_video = NULL;
}

/*
================
ZoeModeLogoScreen::~ZoeModeLogoScreen
================
*/
ZoeModeLogoScreen::~ZoeModeLogoScreen()
{
}

/*
================
ZoeModeLogoScreen::UpdateInput

Allows the player to skip to the next screen with Start or Go once the logo has been on screen for a second
================
*/
void ZoeModeLogoScreen::UpdateInput()
{
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        static const float minHoldTime = 1.0f;
        if (m_ScreenDisplayForTime > minHoldTime)
        {
            if (pad->IsPressed(zoePad::Pad::kStart, 0) || pad->IsPressed(zoePad::Pad::kGo, 0))
            {
                TransitionTo(m_nextScreen);
            }
        }
    }
}

/*
================
ZoeModeLogoScreen::UpdateActive

Tracks how long the logo has been shown and transitions to the next screen once the video finishes
================
*/
void ZoeModeLogoScreen::UpdateActive(const float elapsed)
{
    m_ScreenDisplayForTime += elapsed;
    if (m_video->IsFinishedPlaying())
    {
        TransitionTo(m_nextScreen);
    }
}

/*
================
ZoeModeLogoScreen::Update

Advances transitions. While active, checks for the end of the video and polls for skip input.
================
*/
void ZoeModeLogoScreen::Update(const float elapsed)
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
ZoeModeLogoScreen::Draw

Draws the Zoe Mode logo video full-screen and overlays the build timestamp
================
*/
void ZoeModeLogoScreen::Draw()
{
    m_video->Render(0.0f, 0.0f, g_kGameWidth, g_kGameHeight);
    RenderTimeStamp();
}

/*
================
RenderTimeStamp

Prints the build timestamp over the logo
================
*/
static void RenderTimeStamp()
{
    zoeFont::Font f;
    f.SetSize(48.0f);
    f.SetColor(0x000000FF);
    float w = g_kGameWidth;
    float h = 1000.0f;
    float x = 0.0f;
    float y = 50.0f;
    float z = 0.0f;
    int flags = zoeFont::CENTER_X_ALIGN;
    char buf[1024];
    sprintf(buf, "Version: %s", g_singBuildTimestamp);
    zoeFont::PrintText(x, y, z, w, h, buf, f, flags);
}

/*
================
ZoeModeLogoScreen::OnEnter

Resets the display timer, loads the Zoe Mode logo video streamed with sound, and starts playback
================
*/
void ZoeModeLogoScreen::OnEnter()
{
    m_ScreenDisplayForTime = 0.0f;
    std::string video_filename("frontend/common/videos/zoeLogo/zoeLogo.vid");
    m_video = g_videoSystem->CreateVideo(video_filename, VIDEO_USE_SOUND | VIDEO_STREAM_FROM_DISK);
    ASSERT(164, m_video);
    m_video->Play();
}

/*
================
ZoeModeLogoScreen::OnExit

Removes and clears the Zoe Mode logo video when leaving the screen
================
*/
void ZoeModeLogoScreen::OnExit()
{
    g_videoSystem->RemoveVideo(m_video);
    m_video = NULL;
}

/*
================
ZoeModeLogoScreen::OnActive
================
*/
void ZoeModeLogoScreen::OnActive()
{
}

/*
================
ZoeModeLogoScreen::OnDeactive
================
*/
void ZoeModeLogoScreen::OnDeactive()
{
}

/*
================
ZoeModeLogoScreen::UnloadAssets
================
*/
void ZoeModeLogoScreen::UnloadAssets()
{
}

/*
================
ZoeModeLogoScreen::LoadAssets
================
*/
void ZoeModeLogoScreen::LoadAssets()
{
}
}
