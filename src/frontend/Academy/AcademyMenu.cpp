// AcademyMenu.cpp -- the Sing It Pro academy menu screen for choosing a vocal lesson

#include "game.h"
#include "zoeMath.h"

static unsigned int RED = Frontend::RED_MASK | Frontend::ALPHA_MASK;

namespace Frontend
{
/*
================
AcademyMenuScreen::AcademyMenuScreen

Sets up the five lesson buttons, leaving only the first (warm-up) enabled until progress is checked on entry
================
*/
AcademyMenuScreen::AcademyMenuScreen(const std::string &name)
    : SingItGenericMenuScreen(name)
{
    m_name = name;
    m_worldHelper.m_scriptName = "scripts/Acad_MM.lua";
    for (int num = 0; num < SingItGenericMenu::MAX_BUTTONS; num++)
    {
        MenuItem *item = new glSceneButtonMenuItem;
        item->Disable();
        m_menu.AddItem(item);
    }
    m_menu.GetMenuItem(0)->Enable();
    m_transitionOnTime = 0.5f;
    m_transitionOffTime = 0.5f;
    m_microphonesOK = false;
    m_justExitedMessageBox = false;
}

/*
================
AcademyMenuScreen::~AcademyMenuScreen
================
*/
AcademyMenuScreen::~AcademyMenuScreen()
{
}

/*
================
AcademyMenuScreen::UpdateInput

Skips one input update after dismissing the microphone prompt. With microphones ready, Back returns to SinglePlayer,
Go starts the lesson with a 15-minute sleep timeout and any other button sets five minutes.
================
*/
void AcademyMenuScreen::UpdateInput()
{
    if (m_justExitedMessageBox)
    {
        m_justExitedMessageBox = false;
        return;
    }

    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL && m_microphonesOK)
    {
        int selectedButtonNum = m_menu.GetSelectedItemNum();

        if (pad->IsPressed(zoePad::Pad::kBack, 0))
        {
            TransitionTo("SinglePlayer");
        }
        else if (pad->IsPressed(zoePad::Pad::kGo, 0))
        {
            zoePad::PadManager::SetAutoSleepTime(15);
            switch (selectedButtonNum)
            {
            case 0:
                TransitionTo("WarmUpEx1Intro");
                break;
            case 1:
                TransitionTo("PitchIntro");
                break;
            case 2:
                TransitionTo("AccuracyIntro");
                break;
            case 3:
                TransitionTo("BreathingIntro");
                break;
            case 4:
                TransitionTo("HarmonyIntro");
                break;
            default:
                ASSERT(113, 0);
                break;
            }
        }
        else if (pad->IsAnyButtonPressed())
        {
            zoePad::PadManager::SetAutoSleepTime(5);
        }
    }
}

/*
================
AcademyMenuScreen::UpdateActive

Updates the menu and shows an insert-microphone message box if no microphone is connected
================
*/
void AcademyMenuScreen::UpdateActive(const float elapsed)
{
    SingItGenericMenuScreen::UpdateActive(elapsed);
    unsigned int micCount = Frontend::CountConnectedMics();
    m_microphonesOK = micCount != 0;
    if (!m_microphonesOK)
    {
        g_FE->GetMessageBox()->Activate(Language::GetStringPlatform("FRONTEND_InsertMic1"), 329, 326, AcademyMenuScreen::MsgBoxCallbackMaybeExit, this);
    }
}

/*
================
AcademyMenuScreen::MsgBoxCallbackMaybeExit

Exits back to the previous menu when the second message-box option is chosen, otherwise suppresses input for one frame
================
*/
void AcademyMenuScreen::MsgBoxCallbackMaybeExit(void *pParam, int result)
{
    ASSERT(149, pParam);
    if (result == 1)
    {
        ((AcademyMenuScreen *) pParam)->ExitToMenuScreen();
    }
    else
    {
        ((AcademyMenuScreen *) pParam)->m_justExitedMessageBox = true;
    }
}

/*
================
AcademyMenuScreen::ExitToMenuScreen
================
*/
void AcademyMenuScreen::ExitToMenuScreen()
{
    TransitionTo(g_FE->GetLastMenuScreen()->GetName());
}

/*
================
AcademyMenuScreen::Draw

Draws the screen and fades it to black while transitioning on or off
================
*/
void AcademyMenuScreen::Draw()
{
    Screen::Draw();
    if (m_screenState == Screen_TransitionOn || m_screenState == Screen_TransitionOff)
    {
        unsigned int alpha = GetTransitionAlpha();
        g_FE->GetScreenManager()->FadeBackBufferToColour(alpha, BLACK);
    }
}

/*
================
AcademyMenuScreen::OnEnter

Sets up the academy menu scene and enables each unlocked lesson button. The furthest unlocked lesson is worked out,
but the warm-up is always selected. Resets the controller auto-sleep timeout to 5 minutes and turns on the video background.
================
*/
void AcademyMenuScreen::OnEnter()
{
    SingItGenericMenuScreen::OnEnter();
    m_menu.SetWorld(m_worldHelper.m_world);
    m_menu.OnEnter(true);
    m_justExitedMessageBox = false;
    zoePad::PadManager::SetAutoSleepTime(5);
    Academy::PlayerData *data = Academy::GetPlayerDataManager()->GetCurrPlayerData();
    int nextSelectedButton = 0;
    if (!data->Pitch()->IsLocked())
    {
        m_menu.GetMenuItem(1)->Enable();
        nextSelectedButton = 1;
    }
    if (!data->Accuracy()->IsLocked())
    {
        m_menu.GetMenuItem(2)->Enable();
        nextSelectedButton = 2;
    }
    if (!data->Breathing()->IsLocked())
    {
        m_menu.GetMenuItem(3)->Enable();
        nextSelectedButton = 3;
    }
    if (!data->Harmony()->IsLocked())
    {
        m_menu.GetMenuItem(4)->Enable();
        nextSelectedButton = 4;
    }
    nextSelectedButton = 0;
    m_menu.SetSelectedItemNum(nextSelectedButton);
    g_FE->UseVideoBackground();
    g_FE->SetDrawBackground(true);
}

/*
================
AcademyMenuScreen::OnExit

Restores the default video, long transition and MainMenu link for SinglePlayer.
For other destinations, hides the background unless exiting to the main menu.
================
*/
void AcademyMenuScreen::OnExit()
{
    SingItGenericMenuScreen::OnExit();
    SinglePlayerScreen *screen = (SinglePlayerScreen *) g_FE->GetScreenManager()->GetScreen("SinglePlayer");
    if (screen == m_pNextScreen)
    {
        g_FE->RevertDefaultBackgroundVideo();
        screen->SetLongTransition();
        MainMenuScreen *mm_Screen = (MainMenuScreen *) g_FE->GetScreenManager()->GetScreen("MainMenu");
        m_pNextScreen->SetPreviousScreen(mm_Screen);
    }
    else if (!m_exitToMainMenuScreen)
    {
        g_FE->SetDrawBackground(false);
    }
}

/*
================
AcademyMenuScreen::OnActive
================
*/
void AcademyMenuScreen::OnActive()
{
    SingItGenericMenuScreen::OnActive();
}

/*
================
AcademyMenuScreen::OnDeactive
================
*/
void AcademyMenuScreen::OnDeactive()
{
    SingItGenericMenuScreen::OnDeactive();
}

/*
================
AcademyMenuScreen::LoadAssets
================
*/
void AcademyMenuScreen::LoadAssets()
{
}

/*
================
AcademyMenuScreen::UnloadAssets
================
*/
void AcademyMenuScreen::UnloadAssets()
{
}
}
