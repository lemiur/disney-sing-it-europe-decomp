// MicrophoneDetectionPS2.cpp -- PS2 startup screen that checks for a microphone before opening the title screen

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
/*
================
MicrophoneDetectionPS2Screen::MicrophoneDetectionPS2Screen

Names the screen and sets its transition times to zero so it switches without fading
================
*/
MicrophoneDetectionPS2Screen::MicrophoneDetectionPS2Screen(const std::string &name)
{
    m_name = name;
    m_transitionOnTime = 0.0f;
    m_transitionOffTime = 0.0f;
}

/*
================
MicrophoneDetectionPS2Screen::~MicrophoneDetectionPS2Screen
================
*/
MicrophoneDetectionPS2Screen::~MicrophoneDetectionPS2Screen()
{
}

/*
================
MicrophoneDetectionPS2Screen::UpdateInput

Polls the message box and the microphone factory, and reopens the prompt if the player dismissed it without connecting a microphone
================
*/
void MicrophoneDetectionPS2Screen::UpdateInput()
{
    m_messageBox.UpdateInput();
    Audio::GetNewMicFactory().Update(0.0f);
    if (!m_messageBox.IsActive() && m_screenState != Screen_TransitionOff)
    {
        ShowInsertMicrophoneMessageBox();
    }
}

/*
================
MicrophoneDetectionPS2Screen::UpdateActive
================
*/
void MicrophoneDetectionPS2Screen::UpdateActive(const float elapsed)
{
    Screen::UpdateActive(elapsed);
}

/*
================
MicrophoneDetectionPS2Screen::Draw

Draws the screen and its microphone prompt message box
================
*/
void MicrophoneDetectionPS2Screen::Draw()
{
    Screen::Draw();
    m_messageBox.Draw();
}

/*
================
MicrophoneDetectionPS2Screen::OnEnter

Updates the PS2 microphone factory and checks for a connected microphone. Moves straight to the title screen if one is found, or shows the
insert-microphone prompt otherwise.
================
*/
void MicrophoneDetectionPS2Screen::OnEnter()
{
    Screen::OnEnter();
    Audio::GetNewMicFactory().Update(0.0f);
    Audio::NewMicFactory &micFactory = Audio::GetNewMicFactory();
    Audio::MicFactoryPS2 *m = dynamic_cast<Audio::MicFactoryPS2 *>(&micFactory);
    ASSERT(97, m);
    if (m != NULL)
    {
        if (m->CheckConnection())
        {
            TransitionTo("TitleScreen");
        }
        else
        {
            ShowInsertMicrophoneMessageBox();
        }
    }
}

/*
================
MicrophoneDetectionPS2Screen::ShowInsertMicrophoneMessageBox

Opens the insert-microphone prompt message box with a single option button (ID 325)
================
*/
void MicrophoneDetectionPS2Screen::ShowInsertMicrophoneMessageBox()
{
    m_messageBox.Activate(Language::GetStringPlatform("FRONTEND_InsertMic1"), 325, MicrophoneDetectionPS2Screen::MsgBoxCallback, this);
}

/*
================
MicrophoneDetectionPS2Screen::OnExit

Applies the current profile settings, enables the frontend video background, and requests a long transition on the title screen
================
*/
void MicrophoneDetectionPS2Screen::OnExit()
{
    Screen::OnExit();
    Profile_Space::getProfile()->ApplySettings();
    g_FE->SetDrawBackground(true);
    g_FE->UseVideoBackground();
    TitleScreen *titlescreen = (TitleScreen *) g_FE->GetScreenManager()->GetScreen("TitleScreen");
    titlescreen->SetLongTransition();
}

/*
================
MicrophoneDetectionPS2Screen::OnActive
================
*/
void MicrophoneDetectionPS2Screen::OnActive()
{
    Screen::OnActive();
}

/*
================
MicrophoneDetectionPS2Screen::OnDeactive
================
*/
void MicrophoneDetectionPS2Screen::OnDeactive()
{
    Screen::OnDeactive();
}

/*
================
MicrophoneDetectionPS2Screen::UnloadAssets
================
*/
void MicrophoneDetectionPS2Screen::UnloadAssets()
{
}

/*
================
MicrophoneDetectionPS2Screen::LoadAssets
================
*/
void MicrophoneDetectionPS2Screen::LoadAssets()
{
}

/*
================
MicrophoneDetectionPS2Screen::MsgBoxCallback

Called when the player dismisses the insert-microphone message box. When the first option (result 0) is chosen, rechecks the PS2 microphone
connection and transitions to the title screen if a microphone is now attached.
================
*/
void MicrophoneDetectionPS2Screen::MsgBoxCallback(void *pParam, int result)
{
    if (result == 0)
    {
        MicrophoneDetectionPS2Screen *pMicScreen = (MicrophoneDetectionPS2Screen *) pParam;
        Audio::NewMicFactory &micFactory = Audio::GetNewMicFactory();
        Audio::MicFactoryPS2 *m = dynamic_cast<Audio::MicFactoryPS2 *>(&micFactory);
        ASSERT(192, m);
        if (m != NULL)
        {
            if (m->CheckConnection())
            {
                pMicScreen->TransitionTo("TitleScreen");
            }
        }
    }
}
}
