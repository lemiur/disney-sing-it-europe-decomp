// MainMenu.cpp -- main menu screen for choosing a game mode, personalisation, or options

#include "game.h"
#include "zoeMath.h"

static unsigned int RED = Frontend::RED_MASK | Frontend::ALPHA_MASK;

namespace Frontend
{
/*
================
MainMenuScreen::MainMenuScreen

Sets up the main menu script, creates its five menu buttons, and maps them to QuickPlay, SinglePlayer, Multiplayer, Personalise, and Options
================
*/
MainMenuScreen::MainMenuScreen(const std::string &name)
    : SingItGenericMenuScreen(name), m_longTransition(false)
{
    m_name = name;
    m_transitionOnTime = 0.0f;
    m_transitionOffTime = 0.0f;
    m_worldHelper.m_scriptName = "scripts/mainmenu.lua";
    for (int num = 0; num < 5; num++)
    {
        m_menu.AddItem(new glSceneButtonMenuItem);
    }
    m_menu.SetSelectedItemNum(0);
    m_nextScreen[0] = "QuickPlay";
    m_nextScreen[1] = "SinglePlayer";
    m_nextScreen[2] = "Multiplayer";
    m_nextScreen[3] = "Personalise";
    m_nextScreen[4] = "Options";
}

/*
================
MainMenuScreen::~MainMenuScreen
================
*/
MainMenuScreen::~MainMenuScreen()
{
}

/*
================
MainMenuScreen::UpdateInput

Opens the selected screen when Go is pressed, setting the player count to one or two for SinglePlayer and Multiplayer.
Returns to the title screen when Back is pressed.
================
*/
void MainMenuScreen::UpdateInput()
{
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        int selectedButtonNum = m_menu.GetSelectedItemNum();
        if (pad->IsPressed(zoePad::Pad::kGo, 0))
        {
            GameInput *input = g_FE->GetGameInput();
            ASSERT(75, input);
            if (selectedButtonNum == 0)
            {
                TransitionTo(m_nextScreen[0]);
            }
            else if (selectedButtonNum == 1)
            {
                input->m_numPlayers = 1;
                TransitionTo(m_nextScreen[1]);
            }
            else if (selectedButtonNum == 2)
            {
                input->m_numPlayers = 2;
                TransitionTo(m_nextScreen[2]);
            }
            else if (selectedButtonNum == 3)
            {
                TransitionTo(m_nextScreen[3]);
            }
            else if (selectedButtonNum == 4)
            {
                TransitionTo(m_nextScreen[4]);
            }
        }
        else if (pad->IsPressed(zoePad::Pad::kBack, 0))
        {
            TransitionTo("TitleScreen");
        }
    }
}

/*
================
MainMenuScreen::UpdateActive
================
*/
void MainMenuScreen::UpdateActive(const float elapsed)
{
    SingItGenericMenuScreen::UpdateActive(elapsed);
}

/*
================
MainMenuScreen::Draw

Draws the menu screen and fades it in from black during a long transition
================
*/
void MainMenuScreen::Draw()
{
    Screen::Draw();
    if (m_screenState == Screen_TransitionOn && m_longTransition)
    {
        unsigned int alpha = GetTransitionAlpha();
        g_FE->GetScreenManager()->FadeBackBufferToColour(alpha, BLACK);
    }
}

/*
================
MainMenuScreen::OnActive

Clears the long-transition flag before activating the menu
================
*/
void MainMenuScreen::OnActive()
{
    m_longTransition = false;
    SingItGenericMenuScreen::OnActive();
}

/*
================
MainMenuScreen::OnEnter

Sets the transition-in time (0.3 seconds for a long transition, instant otherwise), attaches the menu to the scene, and clears cheat mode.
Resets the selection to the first item unless returning back or coming from QuickPlay, SinglePlayer, or Multiplayer.
================
*/
void MainMenuScreen::OnEnter()
{
    SingItGenericMenuScreen::OnEnter();
    if (m_longTransition)
    {
        m_transitionOnTime = 0.3f;
    }
    else
    {
        m_transitionOnTime = 0.0f;
    }
    m_menu.SetWorld(m_worldHelper.m_world);
    m_menu.OnEnter(true);
    if (!m_transitionBack && m_pPrevScreen->GetName() != "QuickPlay"
        && m_pPrevScreen->GetName() != "SinglePlayer" && m_pPrevScreen->GetName() != "Multiplayer")
    {
        m_menu.SetSelectedItemNum(0);
    }
    g_FE->GetGameInput()->m_cheatMode = false;
}

/*
================
MainMenuScreen::OnExit
================
*/
void MainMenuScreen::OnExit()
{
    SingItGenericMenuScreen::OnExit();
}

/*
================
MainMenuScreen::UnloadAssets
================
*/
void MainMenuScreen::UnloadAssets()
{
}

/*
================
MainMenuScreen::LoadAssets
================
*/
void MainMenuScreen::LoadAssets()
{
}
}
