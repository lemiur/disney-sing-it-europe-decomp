// AcademyIntro.cpp -- intro screen shown before the Academy introductory video

#include "game.h"
#include "zoeMath.h"

static unsigned int RED = Frontend::RED_MASK | Frontend::ALPHA_MASK;

namespace Frontend
{
/*
================
AcademyIntroScreen::AcademyIntroScreen

Sets the screen's name, its scene script and the intro video screen that follows it
================
*/
AcademyIntroScreen::AcademyIntroScreen(const std::string &name)
{
    m_name = name;
    m_worldHelper.m_scriptName = "scripts/Acad_T.lua";
    m_nextScreen = "AcademyIntroVideo";
}

/*
================
AcademyIntroScreen::~AcademyIntroScreen
================
*/
AcademyIntroScreen::~AcademyIntroScreen()
{
}

/*
================
AcademyIntroScreen::UpdateInput

Advances to the intro video on Go or Start, or returns to the previous screen on Back, playing the outro sound either way
================
*/
void AcademyIntroScreen::UpdateInput()
{
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        if (pad->IsPressed(zoePad::Pad::kGo, 0) || pad->IsPressed(zoePad::Pad::kStart, 0))
        {
            TransitionTo(m_nextScreen);
            PlaySound(kFrontEndSound_SingitProOutro);
        }
        else if (pad->IsPressed(zoePad::Pad::kBack, 0))
        {
            TransitionBack();
            PlaySound(kFrontEndSound_SingitProOutro);
        }
    }
}

/*
================
AcademyIntroScreen::UpdateActive
================
*/
void AcademyIntroScreen::UpdateActive(const float elapsed)
{
    Screen::UpdateActive(elapsed);
}

/*
================
AcademyIntroScreen::Draw
================
*/
void AcademyIntroScreen::Draw()
{
    Screen::Draw();
}

/*
================
AcademyIntroScreen::OnEnter

Enables the shared Academy background video and plays the intro sound
================
*/
void AcademyIntroScreen::OnEnter()
{
    Screen::OnEnter();
    g_FE->SetDrawBackground(true);
    g_FE->SetBackgroundVideo("frontend/skins/shared/SAMenu.vid");
    PlaySound(kFrontEndSound_SingitProIntro);
}

/*
================
AcademyIntroScreen::OnExit

Restores the default background video when leaving backwards, or hides the background when continuing into the intro video
================
*/
void AcademyIntroScreen::OnExit()
{
    if (m_transitionBack)
    {
        g_FE->RevertDefaultBackgroundVideo();
    }
    else
    {
        g_FE->SetDrawBackground(false);
    }
    Screen::OnExit();
}

/*
================
AcademyIntroScreen::OnActive
================
*/
void AcademyIntroScreen::OnActive()
{
    Screen::OnActive();
}

/*
================
AcademyIntroScreen::OnDeactive
================
*/
void AcademyIntroScreen::OnDeactive()
{
    Screen::OnDeactive();
}

/*
================
AcademyIntroScreen::LoadAssets
================
*/
void AcademyIntroScreen::LoadAssets()
{
}

/*
================
AcademyIntroScreen::UnloadAssets
================
*/
void AcademyIntroScreen::UnloadAssets()
{
}

/*
================
AcademyIntroScreen::PlaySound

Plays the frontend sound event matching kEventId if one is available
================
*/
void AcademyIntroScreen::PlaySound(int kEventId)
{
    Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent((FrontEndSounds) kEventId);
    if (pEvent != NULL)
    {
        StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
    }
}
}
