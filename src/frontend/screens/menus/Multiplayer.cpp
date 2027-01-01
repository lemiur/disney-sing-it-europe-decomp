// Multiplayer.cpp -- multiplayer mode menu: chooses between Duet, Versus, Gig Mode, and Team Play

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
/*
================
MultiplayerScreen::MultiplayerScreen

Sets up the multiplayer menu screen using the multiplayer scene script and zero transition times.
Creates the four mode buttons for Duet, Versus, Gig Mode, and Team Play and highlights the first one.
================
*/
MultiplayerScreen::MultiplayerScreen(const std::string &name)
    : SingItGenericMenuScreen(name)
{
    m_name = name;
    m_transitionOnTime = 0.0f;
    m_transitionOffTime = 0.0f;
    m_worldHelper.m_scriptName = "scripts/multip.lua";
    for (int num = 0; num < 4; num++)
    {
        m_menu.AddItem(new glSceneButtonMenuItem);
    }
    m_menu.SetSelectedItemNum(0);
    m_nextScreen[0] = "SongSelectDuet";
    m_nextScreen[1] = "SongSelectVersus";
    m_nextScreen[2] = "GigModeMulti";
    m_nextScreen[3] = "TeamPlay";
}

/*
================
MultiplayerScreen::~MultiplayerScreen
================
*/
MultiplayerScreen::~MultiplayerScreen()
{
}

/*
================
MultiplayerScreen::UpdateInput

Go sets the player count to two and opens the selected mode. Back returns to the main menu.
================
*/
void MultiplayerScreen::UpdateInput()
{
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        int selectedButtonNum = m_menu.GetSelectedItemNum();
        if (pad->IsPressed(zoePad::Pad::kGo, 0))
        {
            GameInput *input = g_FE->GetGameInput();
            ASSERT(67, input);
            input->m_numPlayers = 2;
            if (selectedButtonNum == 0)
            {
                TransitionTo(m_nextScreen[0]);
            }
            else if (selectedButtonNum == 1)
            {
                TransitionTo(m_nextScreen[1]);
            }
            else if (selectedButtonNum == 2)
            {
                TransitionTo(m_nextScreen[2]);
            }
            else if (selectedButtonNum == 3)
            {
                TransitionTo(m_nextScreen[3]);
            }
        }
        else if (pad->IsPressed(zoePad::Pad::kBack, 0))
        {
            m_menu.SetTransitioningBack();
            TransitionTo("MainMenu");
        }
    }
}

/*
================
MultiplayerScreen::UpdateActive
================
*/
void MultiplayerScreen::UpdateActive(const float elapsed)
{
    SingItGenericMenuScreen::UpdateActive(elapsed);
}

/*
================
MultiplayerScreen::Draw
================
*/
void MultiplayerScreen::Draw()
{
    Screen::Draw();
}

/*
================
MultiplayerScreen::OnEnter

Attaches the menu to the screen's scene world and enters it, resetting the selection to the first item unless transitioning back
================
*/
void MultiplayerScreen::OnEnter()
{
    SingItGenericMenuScreen::OnEnter();
    m_menu.SetWorld(m_worldHelper.m_world);
    m_menu.OnEnter(true);
    if (!m_transitionBack)
    {
        m_menu.SetSelectedItemNum(0);
    }
}

/*
================
MultiplayerScreen::OnExit

Exits the base menu screen and records this screen as the front end's last visited menu screen
================
*/
void MultiplayerScreen::OnExit()
{
    SingItGenericMenuScreen::OnExit();
    g_FE->SetLastMenuScreen((MenuScreen *) this);
}

/*
================
MultiplayerScreen::UnloadAssets
================
*/
void MultiplayerScreen::UnloadAssets()
{
}

/*
================
MultiplayerScreen::LoadAssets
================
*/
void MultiplayerScreen::LoadAssets()
{
}
}
