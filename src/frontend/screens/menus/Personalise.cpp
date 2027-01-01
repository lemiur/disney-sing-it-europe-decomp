// Personalise.cpp -- the personalise menu screen, choosing between skins and barrel selection

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
/*
================
PersonaliseScreen::PersonaliseScreen

Sets up the personalise menu with its scene script and its two entries for the Skin and BarrelSelect screens
================
*/
PersonaliseScreen::PersonaliseScreen(const std::string &name)
    : SingItGenericMenuScreen(name)
{
    m_name = name;
    m_transitionOnTime = 0.0f;
    m_transitionOffTime = 0.0f;
    m_worldHelper.m_scriptName = "scripts/personal.lua";
    for (int num = 0; num < 2; num++)
    {
        m_menu.AddItem(new glSceneButtonMenuItem);
    }
    m_menu.SetSelectedItemNum(0);
    m_nextScreen[0] = "Skin";
    m_nextScreen[1] = "BarrelSelect";
    m_msgBoxShown = E_MBS_INACTIVE;
}

/*
================
PersonaliseScreen::~PersonaliseScreen
================
*/
PersonaliseScreen::~PersonaliseScreen()
{
}

/*
================
PersonaliseScreen::UpdateInput

Go and Back work only while the message box is inactive. A waiting box becomes inactive after the input check.
================
*/
void PersonaliseScreen::UpdateInput()
{
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL && m_msgBoxShown == E_MBS_INACTIVE)
    {
        int selectedButtonNum = m_menu.GetSelectedItemNum();
        if (pad->IsPressed(zoePad::Pad::kGo, 0))
        {
            switch (selectedButtonNum)
            {
            case 0:
                TransitionTo(m_nextScreen[0]);
                break;
            case 1:
                TransitionTo(m_nextScreen[1]);
                break;
            }
        }
        else if (pad->IsPressed(zoePad::Pad::kBack, 0))
        {
            m_menu.SetTransitioningBack();
            TransitionBack();
        }
    }
    if (m_msgBoxShown == E_MBS_WAITING)
    {
        m_msgBoxShown = E_MBS_INACTIVE;
    }
}

/*
================
PersonaliseScreen::UpdateActive
================
*/
void PersonaliseScreen::UpdateActive(const float elapsed)
{
    SingItGenericMenuScreen::UpdateActive(elapsed);
}

/*
================
PersonaliseScreen::Draw
================
*/
void PersonaliseScreen::Draw()
{
    Screen::Draw();
}

/*
================
PersonaliseScreen::OnEnter

Binds the scene to the menu and resets the selection unless returning from a child screen.
Hides the unused leaderboard button, text and icon.
================
*/
void PersonaliseScreen::OnEnter()
{
    SingItGenericMenuScreen::OnEnter();
    m_menu.SetWorld(m_worldHelper.m_world);
    m_menu.OnEnter(true);
    if (!m_transitionBack)
    {
        m_menu.SetSelectedItemNum(0);
    }
    glScene::NodeGroup *lederboard_clip = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "Personalise_button03");
    ASSERT(185, lederboard_clip);
    lederboard_clip->m_visible = false;
    lederboard_clip = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "Personalise_Leaderboard360_text");
    ASSERT(190, lederboard_clip);
    lederboard_clip->m_visible = false;
    lederboard_clip = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "Personalise_Leaderboard360_icon");
    ASSERT(195, lederboard_clip);
    lederboard_clip->m_visible = false;
}

/*
================
PersonaliseScreen::OnExit
================
*/
void PersonaliseScreen::OnExit()
{
    SingItGenericMenuScreen::OnExit();
}

/*
================
PersonaliseScreen::UnloadAssets
================
*/
void PersonaliseScreen::UnloadAssets()
{
}

/*
================
PersonaliseScreen::LoadAssets
================
*/
void PersonaliseScreen::LoadAssets()
{
}
}
