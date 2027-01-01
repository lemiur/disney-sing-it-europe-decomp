// TitleScreen.cpp -- the game's title screen: waits for Start or Go, animates the scene, and transitions to the main menu

#include "game.h"
#include "zoeMath.h"

static unsigned int RED = Frontend::RED_MASK | Frontend::ALPHA_MASK;

namespace Frontend
{
/*
================
TitleScreen::TitleScreen

Sets up the title screen with its scene script, transition times, and main menu target
================
*/
TitleScreen::TitleScreen(const std::string &name)
    : m_longTransition(false)
{
    m_name = name;
    m_transitionOnTime = 0.0f;
    m_transitionOffTime = 0.6f;
    m_worldHelper.m_scriptName = "scripts/title.lua";
    m_nextScreen[0] = "MainMenu";
}

/*
================
TitleScreen::~TitleScreen
================
*/
TitleScreen::~TitleScreen()
{
}

/*
================
TitleScreen::UpdateInput

On Start or Go, requests the main menu and stops both side animations.
The new profile flag is read, but its value is not used.
================
*/
void TitleScreen::UpdateInput()
{
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        if (pad->IsPressed(zoePad::Pad::kStart, 0) || pad->IsPressed(zoePad::Pad::kGo, 0))
        {
            MemoryCardScreen *memCard = (MemoryCardScreen *) g_FE->GetScreenManager()->GetScreen("MemoryCard");
            memCard->GetCreatedNewProfile();
            TransitionTo(m_nextScreen[0]);
            m_worldHelper.StopGlSceneScript("AnimateRightSide");
            m_worldHelper.StopGlSceneScript("AnimateLeftSide");
        }
    }
}

/*
================
TitleScreen::UpdateActive

Updates the screen and keeps the left and right side title animations running while active
================
*/
void TitleScreen::UpdateActive(const float elapsed)
{
    Screen::UpdateActive(elapsed);
    if (m_screenState == Screen_Active)
    {
        if (m_worldHelper.m_world->CommandExists("AnimateRightSide"))
        {
            if (!m_worldHelper.m_world->IsCommandRunning("AnimateRightSide"))
            {
                m_worldHelper.RunGlSceneScript("AnimateRightSide");
            }
        }
        if (m_worldHelper.m_world->CommandExists("AnimateLeftSide"))
        {
            if (!m_worldHelper.m_world->IsCommandRunning("AnimateLeftSide"))
            {
                m_worldHelper.RunGlSceneScript("AnimateLeftSide");
            }
        }
    }
}

/*
================
TitleScreen::Draw

Uses the transition alpha for a black overlay during long transitions in either direction
================
*/
void TitleScreen::Draw()
{
    Screen::Draw();
    if (m_screenState != Screen_TransitionOn && m_screenState != Screen_TransitionOff)
    {
        return;
    }
    if (m_longTransition)
    {
        unsigned int alpha = GetTransitionAlpha();
        g_FE->GetScreenManager()->FadeBackBufferToColour(alpha, BLACK);
    }
}

/*
================
TitleScreen::OnActive

Activates the screen and clears the long-transition fade flag
================
*/
void TitleScreen::OnActive()
{
    Screen::OnActive();
    m_longTransition = false;
}

/*
================
TitleScreen::OnDeactive
================
*/
void TitleScreen::OnDeactive()
{
    Screen::OnDeactive();
}

/*
================
TitleScreen::OnEnter

Sets the entry time and shows cursors. On a back transition or after MainMenu, shows the badge and sets the info bar to white.
Enables attract mode and background drawing and clears cheat mode.
================
*/
void TitleScreen::OnEnter()
{
    Screen::OnEnter();
    if (m_longTransition)
    {
        m_transitionOnTime = 0.3f;
    }
    else
    {
        m_transitionOnTime = 0.0f;
    }
    g_FE->SetAllCursorsHidden(false);
    zoeGlColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    zoeGlColor(0xFFFFFFFF);
    if (m_transitionBack || m_pPrevScreen->GetName() == "MainMenu")
    {
        glScene::NodeGroup *badge = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "TitleScreen_Badge");
        ASSERT(237, badge);
        badge->m_visible = true;
        glScene::NodeGroup *infoBar = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "TitleScreen_NodeGroup");
        ASSERT(244, infoBar);
        infoBar->m_color = 0xFFFFFFFF;
    }
    g_FE->EnableAttractMode(true);
    g_FE->SetDrawBackground(true);
    g_FE->GetGameInput()->m_cheatMode = false;
}

/*
================
TitleScreen::OnExit

Leaves the title screen, disables attract mode, and clears the long-transition flag
================
*/
void TitleScreen::OnExit()
{
    Screen::OnExit();
    g_FE->EnableAttractMode(false);
    m_longTransition = false;
}

/*
================
TitleScreen::UnloadAssets
================
*/
void TitleScreen::UnloadAssets()
{
}

/*
================
TitleScreen::LoadAssets
================
*/
void TitleScreen::LoadAssets()
{
}

/*
================
TitleScreen::PlaySound

Plays a front-end sound event by its FrontEndSounds index if the event is loaded
================
*/
void TitleScreen::PlaySound(int kEventId)
{
    Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent((FrontEndSounds) kEventId);
    if (pEvent != NULL)
    {
        StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
    }
}
}
