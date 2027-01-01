// SinglePlayer.cpp -- the single-player menu screen for choosing solo play, academy, challenge, or gig mode

#include "game.h"
#include "zoeMath.h"

static unsigned int RED = Frontend::RED_MASK | Frontend::ALPHA_MASK;

namespace Frontend
{
/*
================
SinglePlayerScreen::SinglePlayerScreen

Sets up the single-player menu scene and its four mode buttons for solo play, academy, challenge, and gig mode
================
*/
SinglePlayerScreen::SinglePlayerScreen(const std::string &name)
    : SingItGenericMenuScreen(name)
{
    m_name = name;
    m_transitionOnTime = 0.0f;
    m_transitionOffTime = 0.0f;
    m_worldHelper.m_scriptName = "scripts/singlep.lua";
    for (int num = 0; num < 4; num++)
    {
        m_menu.AddItem(new glSceneButtonMenuItem);
    }
    m_menu.SetSelectedItemNum(0);
    m_nextScreen[0] = "SongSelectSolo";
    m_nextScreen[1] = "AcademyIntro";
    m_nextScreen[2] = "ChallengeMode";
    m_nextScreen[3] = "GigModeSingle";
}

/*
================
SinglePlayerScreen::~SinglePlayerScreen
================
*/
SinglePlayerScreen::~SinglePlayerScreen()
{
}

/*
================
SinglePlayerScreen::UpdateInput

Reads the first controller to launch the chosen single-player mode or return to the main menu.
Sets the player count to one before entering a mode; the challenge button goes directly to solo challenge song select.
================
*/
void SinglePlayerScreen::UpdateInput()
{
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        int selectedButtonNum = m_menu.GetSelectedItemNum();
        if (pad->IsPressed(zoePad::Pad::kGo, 0))
        {
            GameInput *input = g_FE->GetGameInput();
            ASSERT(69, input);
            input->m_numPlayers = 1;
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
                TransitionTo("SongSelectChallengeOnYourOwn");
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
SinglePlayerScreen::UpdateActive
================
*/
void SinglePlayerScreen::UpdateActive(const float elapsed)
{
    SingItGenericMenuScreen::UpdateActive(elapsed);
}

/*
================
SinglePlayerScreen::Draw

Uses the transition alpha for a black overlay during long transitions in either direction
================
*/
void SinglePlayerScreen::Draw()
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
SinglePlayerScreen::OnActive

Activates the menu and clears the long-transition flag once the screen finishes entering
================
*/
void SinglePlayerScreen::OnActive()
{
    SingItGenericMenuScreen::OnActive();
    m_longTransition = false;
}

/*
================
SinglePlayerScreen::OnEnter

Binds the menu to the loaded scene, enables the background, and uses a 0.3-second fade-in when a long transition is requested.
Resets the highlighted option to the first button unless returning from a child screen.
================
*/
void SinglePlayerScreen::OnEnter()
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
    if (!m_transitionBack)
    {
        m_menu.SetSelectedItemNum(0);
    }
    g_FE->SetDrawBackground(true);
}

/*
================
SinglePlayerScreen::OnExit

Exits the menu, clears the long-transition flag, and records this screen as the last visited menu
================
*/
void SinglePlayerScreen::OnExit()
{
    SingItGenericMenuScreen::OnExit();
    m_longTransition = false;
    g_FE->SetLastMenuScreen((MenuScreen *) this);
}

/*
================
SinglePlayerScreen::UnloadAssets
================
*/
void SinglePlayerScreen::UnloadAssets()
{
}

/*
================
SinglePlayerScreen::LoadAssets
================
*/
void SinglePlayerScreen::LoadAssets()
{
}
}
