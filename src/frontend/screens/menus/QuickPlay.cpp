// QuickPlay.cpp -- quick play menu screen for choosing solo, versus or duet mode

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
/*
================
QuickPlayScreen::QuickPlayScreen

Sets up the quick play screen with its scene script and three buttons leading to
solo, versus and duet song selection
================
*/
QuickPlayScreen::QuickPlayScreen(const std::string &name)
    : SingItGenericMenuScreen(name)
{
    m_name = name;
    m_transitionOnTime = 0.0f;
    m_transitionOffTime = 0.0f;
    m_worldHelper.m_scriptName = "scripts/quick.lua";
    for (int num = 0; num < 3; num++)
    {
        m_menu.AddItem(new glSceneButtonMenuItem);
    }
    m_menu.SetSelectedItemNum(0);
    m_nextScreen[0] = "SongSelectSolo";
    m_nextScreen[1] = "SongSelectVersus";
    m_nextScreen[2] = "SongSelectDuet";
}

/*
================
QuickPlayScreen::~QuickPlayScreen
================
*/
QuickPlayScreen::~QuickPlayScreen()
{
}

/*
================
QuickPlayScreen::UpdateInput

Handles confirm and back input from the first controller. Confirming sets the
player count to one for solo or two for versus and duet, then opens that mode's
song select screen. Pressing back returns to the main menu.
================
*/
void QuickPlayScreen::UpdateInput()
{
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        int selectedButtonNum = m_menu.GetSelectedItemNum();
        if (pad->IsPressed(zoePad::Pad::kGo, 0))
        {
            GameInput *input = g_FE->GetGameInput();
            ASSERT(65, input);
            if (selectedButtonNum == 0)
            {
                input->m_numPlayers = 1;
                TransitionTo(m_nextScreen[0]);
            }
            else if (selectedButtonNum == 2)
            {
                input->m_numPlayers = 2;
                TransitionTo(m_nextScreen[2]);
            }
            else if (selectedButtonNum == 1)
            {
                input->m_numPlayers = 2;
                TransitionTo(m_nextScreen[1]);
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
QuickPlayScreen::UpdateActive
================
*/
void QuickPlayScreen::UpdateActive(const float elapsed)
{
    SingItGenericMenuScreen::UpdateActive(elapsed);
}

/*
================
QuickPlayScreen::Draw
================
*/
void QuickPlayScreen::Draw()
{
    Screen::Draw();
}

/*
================
QuickPlayScreen::OnEnter

Binds the scene world to the menu, enters it and turns on the frontend
background. Resets the highlight to the first button unless returning from a
later screen.
================
*/
void QuickPlayScreen::OnEnter()
{
    SingItGenericMenuScreen::OnEnter();
    m_menu.SetWorld(m_worldHelper.m_world);
    m_menu.OnEnter(true);
    if (!m_transitionBack)
    {
        m_menu.SetSelectedItemNum(0);
    }
    g_FE->SetDrawBackground(true);
}

/*
================
QuickPlayScreen::OnExit

Exits the generic menu screen and records this screen as the last visited menu
================
*/
void QuickPlayScreen::OnExit()
{
    SingItGenericMenuScreen::OnExit();
    g_FE->SetLastMenuScreen((MenuScreen *) this);
}

/*
================
QuickPlayScreen::UnloadAssets
================
*/
void QuickPlayScreen::UnloadAssets()
{
}

/*
================
QuickPlayScreen::LoadAssets
================
*/
void QuickPlayScreen::LoadAssets()
{
}
}
