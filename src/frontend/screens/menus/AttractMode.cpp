// AttractMode.cpp -- screen that launches and manages attract mode song demos when the game sits idle

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
static float STARTUP_TIME = 30.0f;
}

namespace Frontend
{
/*
================
AttractModeScreen::AttractModeScreen

Sets up the attract mode screen with the idle timeout and binds the demo game screen to return here when a song finishes
================
*/
AttractModeScreen::AttractModeScreen(const std::string &name, Screen *gameScreen)
{
    m_name = name;
    m_transitionOnTime = 0.1f;
    m_transitionOffTime = 0.1f;
    m_Enabled = false;
    m_Running = false;
    m_StartupTime = STARTUP_TIME;
    m_RemainingTime = STARTUP_TIME;
    m_demoed_last = false;
    ASSERT(50, gameScreen != NULL);
    m_demoScreen = gameScreen;
    SingItGameScreen *s = (SingItGameScreen *) gameScreen;
    s->SetSuccessScreen(m_name);
    s->SetFailureScreen(m_name);
}

/*
================
AttractModeScreen::~AttractModeScreen
================
*/
AttractModeScreen::~AttractModeScreen()
{
}

/*
================
AttractModeScreen::OnEnter

Returns to the title screen unless a demo is starting. Picks a song different from the last one, so the list needs at least two entries.
================
*/
void AttractModeScreen::OnEnter()
{
    Screen::OnEnter();

    GameInput *input = g_FE->GetGameInput();

    if (!m_Running || m_demoed_last)
    {
        input->m_attractMode = false;
        input->m_cheatMode = false;

        TransitionTo("TitleScreen");
        g_FE->UseVideoBackground();
        g_FE->FadeToVideoBackground(0.0f);
        m_demoed_last = false;

        TitleScreen *titlescreen = (TitleScreen *) g_FE->GetScreenManager()->GetScreen("TitleScreen");
        titlescreen->SetLongTransition();

        m_Running = false;
        return;
    }
    else
    {
        static unsigned int lastSonPlayed = 2000000; // sentinel larger than any song index
        const unsigned int sNum = g_contentPack->m_attractModeSongs.size();
        unsigned int sIdx = 0;

        do
        {
            sIdx = rand() % sNum;
        }
        while (sIdx == lastSonPlayed);

        lastSonPlayed = sIdx;
        Data::Song *song = g_contentPack->GetSong(g_contentPack->m_attractModeSongs[sIdx]);

        input->m_attractMode = true;
        input->m_cheatMode = true;

        input->m_gameMode = GameInput::kSingle;
        input->m_numPlayers = 1;
        input->m_difficultyLevel[0] = GameInput::kEasy;
        input->m_hideOSD = false;

        input->m_songId = song->GetID();
        input->m_videoFilename = song->GetAV()->GetVideoFilename();
        input->m_songPlayer[0] = song->GetSongPartData(0)->GetFilename();

        TransitionTo(m_demoScreen->GetName());
        g_FE->SetDrawBackground(false);
        m_demoed_last = true;
    }
}

/*
================
AttractModeScreen::OnExit
================
*/
void AttractModeScreen::OnExit()
{
    Screen::OnExit();
}

/*
================
AttractModeScreen::Enable

Enables attract mode and resets the idle countdown to the startup timeout
================
*/
void AttractModeScreen::Enable()
{
    m_Enabled = true;
    m_RemainingTime = m_StartupTime;
}

/*
================
AttractModeScreen::Disable
================
*/
void AttractModeScreen::Disable()
{
    m_Enabled = false;
}

/*
================
AttractModeScreen::UpdateStartup

Starts a demo on timeout or when no pad is connected. Start or Go resets the countdown or ends the demo through this screen.
================
*/
void AttractModeScreen::UpdateStartup(float dTime)
{
    if (!m_Enabled && !m_Running)
    {
        return;
    }
    if (!m_Running)
    {
        m_RemainingTime -= dTime;
        if (m_RemainingTime <= 0.0f || !IsPadConnected())
        {
            Start();
        }
    }
    if (Exit())
    {
        if (!m_Running)
        {
            m_RemainingTime = m_StartupTime;
        }
        else
        {
            SingItGameScreen *s = (SingItGameScreen *) m_demoScreen;
            s->ExitAttractMode();
            m_Running = false;
            Screen *activeScreen = g_FE->GetScreenManager()->GetActiveScreen();
            activeScreen->TransitionTo(m_name);
            TitleScreen *titlescreen = (TitleScreen *) g_FE->GetScreenManager()->GetScreen("TitleScreen");
            titlescreen->SetLongTransition();
        }
    }
}

/*
================
AttractModeScreen::Start

Starts attract mode by transitioning from the active screen to this screen and setting a long transition on the title screen
================
*/
void AttractModeScreen::Start()
{
    m_Running = true;
    m_demoed_last = false;
    Screen *activeScreen = g_FE->GetScreenManager()->GetActiveScreen();
    activeScreen->TransitionTo(m_name);
    TitleScreen *titlescreen = (TitleScreen *) g_FE->GetScreenManager()->GetScreen("TitleScreen");
    titlescreen->SetLongTransition();
}

/*
================
AttractModeScreen::Exit

Returns true if Start or Go is pressed on any of the four controllers
================
*/
bool AttractModeScreen::Exit() const
{
    for (int i = 0; i < MAX_PLAYERS; i++)
    {
        zoePad::Pad *pad = zoePad::PadManager::GetPad(i);
        if (pad != NULL)
        {
            if (pad->IsPressed(zoePad::Pad::kStart, 0) || pad->IsPressed(zoePad::Pad::kGo, 0))
            {
                return true;
            }
        }
    }
    return false;
}

/*
================
AttractModeScreen::IsPadConnected

Always returns true
================
*/
bool AttractModeScreen::IsPadConnected() const
{
    return true;
}
}
