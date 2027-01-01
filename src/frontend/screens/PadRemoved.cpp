// PadRemoved.cpp -- watches for a disconnected controller or microphone and pauses the game with a message box

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
static float g_timer = 0.0f;
bool PadRemovedScreen::g_justExitedMessageBox = false;
}

namespace Frontend
{
/*
================
PadRemovedScreen::PadRemovedScreen

Initialises the disconnect warning screen as disabled and inactive with short transitions
================
*/
PadRemovedScreen::PadRemovedScreen(const std::string &name)
{
    m_name = name;
    m_transitionOnTime = 0.1f;
    m_transitionOffTime = 0.1f;
    m_missingPad = false;
    m_missingMic0 = false;
    m_missingMic1 = false;
    m_bActive = false;
    m_enabled = false;
}

/*
================
PadRemovedScreen::~PadRemovedScreen
================
*/
PadRemovedScreen::~PadRemovedScreen()
{
}

/*
================
PadRemovedScreen::JustExitedMessageBox
================
*/
bool PadRemovedScreen::JustExitedMessageBox()
{
    return PadRemovedScreen::g_justExitedMessageBox;
}

/*
================
PadRemovedScreen::JustExitedMessageBox
================
*/
void PadRemovedScreen::JustExitedMessageBox(bool valIn)
{
    PadRemovedScreen::g_justExitedMessageBox = valIn;
}

/*
================
PadRemovedScreen::MsgBoxCallbackMaybeExit

Option 1 requests a quit. Otherwise flags a missing microphone if play requires one, or clears both flags and records dismissal.
================
*/
void PadRemovedScreen::MsgBoxCallbackMaybeExit(void *pParam, int result)
{
    if (result == 1)
    {
        PadRemovedScreen *screen = (PadRemovedScreen *) pParam;
        screen->ExitToMenuScreen();
    }
    else
    {
        unsigned int mics = Frontend::CountConnectedMics();
        bool isInVideoScreen = dynamic_cast<VideoScreen *>(g_FE->GetScreenManager()->GetActiveScreen()) != NULL;
        if (g_FE->IsInGame() && !g_FE->GetGameIO()->m_in.m_attractMode && !isInVideoScreen)
        {
            GameInput::GameMode mode = g_FE->GetGameIO()->m_in.m_gameMode;
            if (mode == GameInput::kDuet || mode == GameInput::kVersus || mode == GameInput::kTeamVersus || mode == GameInput::kTeamDuet)
            {
                if (mics < 2)
                {
                    ((PadRemovedScreen *) pParam)->m_missingMic1 = true;
                    return;
                }
            }
            else if (mics == 0 || Frontend::GetMic(0) == NULL)
            {
                ((PadRemovedScreen *) pParam)->m_missingMic0 = true;
                return;
            }
        }
        ((PadRemovedScreen *) pParam)->m_missingMic0 = false;
        ((PadRemovedScreen *) pParam)->m_missingMic1 = false;
        PadRemovedScreen::g_justExitedMessageBox = true;
    }
}

/*
================
PadRemovedScreen::ExitToMenuScreen

If the game screen is registered, requests a quit, disables microphone checks and clears the microphone warnings
================
*/
void PadRemovedScreen::ExitToMenuScreen()
{
    SingItGameScreen *gameScreen = (SingItGameScreen *) g_FE->GetScreenManager()->GetScreen("SingItGame");
    if (gameScreen != NULL)
    {
        gameScreen->ForceGameToQuit();
        SetEnabled(false);
        m_missingMic0 = false;
        m_missingMic1 = false;
    }
}

/*
================
PadRemovedScreen::UpdateInput

Updates message box input while active and clears the just-exited flag if the box stays open
================
*/
void PadRemovedScreen::UpdateInput()
{
    if (!m_bActive)
    {
        return;
    }
    MessageBox::UpdateInput();
    if (m_bActive && PadRemovedScreen::g_justExitedMessageBox)
    {
        PadRemovedScreen::g_justExitedMessageBox = false;
    }
}

/*
================
PadRemovedScreen::Draw

Draws the disconnect message box when active
================
*/
void PadRemovedScreen::Draw()
{
    if (!m_bActive)
    {
        return;
    }
    MessageBox::Draw();
}

/*
================
PadRemovedScreen::CheckForPadRemoval

Checks controller 0 after a two-second grace period and updates the warning box even when microphone checks are disabled.
When enabled, pauses the game or video for a new controller loss outside attract mode and checks the microphones during play.
================
*/
void PadRemovedScreen::CheckForPadRemoval(const float elapsed)
{
    g_timer += elapsed;
    bool controllerConnected = g_FE->GetController(0)->IsConnected();
    unsigned int mics = Frontend::CountConnectedMics();
    const float GRACE_PERIOD = 2.0f;
    if (g_timer < GRACE_PERIOD)
    {
        controllerConnected = true;
    }
    bool bPauseGame = false;
    if (m_missingPad && controllerConnected)
    {
        m_missingPad = false;
        Deactivate();
    }
    if (!controllerConnected && !m_missingPad)
    {
        m_missingPad = true;
        if (!g_FE->GetGameIO()->m_in.m_attractMode)
        {
            bPauseGame = true;
        }
        Activate(Language::GetStringPlatform("FRONTEND_PadLost"), NULL, this);
    }
    if (m_bActive)
    {
        if (!m_missingMic0 && !m_missingMic1 && !m_missingPad)
        {
            Deactivate();
        }
        UpdateInput();
    }
    if (!m_enabled)
    {
        return;
    }
    bool isInVideoScreen = dynamic_cast<VideoScreen *>(g_FE->GetScreenManager()->GetActiveScreen()) != NULL;
    if (g_FE->IsInGame() && !g_FE->GetGameIO()->m_in.m_attractMode && !isInVideoScreen && m_enabled)
    {
        GameInput::GameMode mode = g_FE->GetGameIO()->m_in.m_gameMode;
        if (mode == GameInput::kDuet || mode == GameInput::kVersus || mode == GameInput::kTeamVersus || mode == GameInput::kTeamDuet)
        {
            if (Frontend::GetMic(0) == NULL)
            {
                m_missingMic0 = true;
            }
            else
            {
                m_missingMic0 = false;
            }
            if (Frontend::GetMic(1) == NULL)
            {
                m_missingMic1 = true;
            }
            else
            {
                m_missingMic1 = false;
            }
            if (m_missingMic0 || m_missingMic1)
            {
                bPauseGame = true;
            }
        }
        else
        {
            m_missingMic1 = false;
            if (Frontend::GetMic(0) == NULL)
            {
                m_missingMic0 = true;
                bPauseGame = true;
            }
            else
            {
                m_missingMic0 = false;
            }
        }
    }
    if (bPauseGame)
    {
        Audio::GetNewMicFactory().Update(0.0f);
        Screen *screen = g_FE->GetScreenManager()->GetActiveScreen();
        SingItGameScreen *gameScreen = dynamic_cast<SingItGameScreen *>(screen);
        if (gameScreen != NULL)
        {
            gameScreen->PauseGame();
        }
        else
        {
            VideoScreen *videoScreen = dynamic_cast<VideoScreen *>(screen);
            if (videoScreen != NULL)
            {
                videoScreen->PauseGame();
            }
        }
    }
    if (!m_bActive && g_FE->IsInGame() && !g_FE->GetGameIO()->m_in.m_attractMode && !isInVideoScreen)
    {
        if (m_missingMic1)
        {
            Activate(Language::GetStringPlatform("FRONTEND_InsertMic1"), NULL, this);
        }
        else if (m_missingMic0)
        {
            Activate(Language::GetStringPlatform("FRONTEND_InsertMic1"), NULL, this);
        }
    }
}

/*
================
PadRemovedScreen::SetEnabled

Enables or disables microphone removal checks; must only be called while the warning box is inactive
================
*/
void PadRemovedScreen::SetEnabled(bool val)
{
    ASSERT(373, !m_bActive);
    m_enabled = val;
}

/*
================
PadRemovedScreen::ResetGracePeriod
================
*/
void PadRemovedScreen::ResetGracePeriod()
{
    g_timer = 0.0f;
}
}
