// Options.cpp -- the options menu screen for save data, microphone volume, credits and display settings

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
/*
================
OptionsScreen::OptionsScreen

Creates the five options menu buttons and maps them to the save data, microphone volume, credits, screen position and widescreen screens
================
*/
OptionsScreen::OptionsScreen(const std::string &name)
    : SingItGenericMenuScreen(name)
{
    m_name = name;
    m_transitionOnTime = 0.0f;
    m_transitionOffTime = 0.0f;
    m_worldHelper.m_scriptName = "scripts/options.lua";
    for (int num = 0; num < 5; num++)
    {
        m_menu.AddItem(new glSceneButtonMenuItem);
    }
    m_menu.SetSelectedItemNum(0);
    m_nextScreen[0] = "LoadSaveDelete";
    m_nextScreen[1] = "MicrophoneVolume";
    m_nextScreen[2] = "Credits";
    m_nextScreen[3] = "ScreenPosition";
    m_nextScreen[4] = "Widescreen";
}

/*
================
OptionsScreen::~OptionsScreen
================
*/
OptionsScreen::~OptionsScreen()
{
}

/*
================
OptionsScreen::UpdateInput

Opens the selected options sub-screen when the player presses confirm, or returns to the previous screen when the player presses back
================
*/
void OptionsScreen::UpdateInput()
{
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad)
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
            case 2:
                TransitionTo(m_nextScreen[2]);
                break;
            case 3:
                TransitionTo(m_nextScreen[3]);
                break;
            case 4:
                TransitionTo(m_nextScreen[4]);
                break;
            default:
                ASSERT(165, 0);
                break;
            }
        }
        else if (pad->IsPressed(zoePad::Pad::kBack, 0))
        {
            m_menu.SetTransitioningBack();
            TransitionBack();
        }
    }
}

/*
================
OptionsScreen::UpdateActive
================
*/
void OptionsScreen::UpdateActive(const float elapsed)
{
    SingItGenericMenuScreen::UpdateActive(elapsed);
}

/*
================
OptionsScreen::Draw
================
*/
void OptionsScreen::Draw()
{
    Screen::Draw();
}

/*
================
OptionsScreen::OnEnter

Attaches the menu and selects the first item unless going back. Makes both display buttons visible with their text and icons at zero alpha.
================
*/
void OptionsScreen::OnEnter()
{
    SingItGenericMenuScreen::OnEnter();
    m_menu.SetWorld(m_worldHelper.m_world);
    m_menu.OnEnter(true);
    if (!m_transitionBack)
    {
        m_menu.SetSelectedItemNum(0);
    }

    glScene::NodeGroup *button4 = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "Options_button04");
    ASSERT(291, button4);
    glScene::NodeGroup *text4 = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "Options_ScreenPos_text");
    ASSERT(295, text4);
    glScene::NodeGroup *icon4 = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "Options_ScreenPos_icon");
    ASSERT(299, icon4);
    glScene::NodeGroup *button5 = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "Options_button05");
    ASSERT(303, button5);
    glScene::NodeGroup *text5 = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "Options_Widescreen_text");
    ASSERT(307, text5);
    glScene::NodeGroup *icon5 = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "Options_Widescreen_icon");
    ASSERT(311, icon5);

    button4->m_visible = true;
    text4->m_visible = true;
    text4->m_color = 0xFFFFFF00;
    icon4->m_visible = true;
    icon4->m_color = 0xFFFFFF00;

    button5->m_visible = true;
    text5->m_visible = true;
    text5->m_color = 0xFFFFFF00;
    icon5->m_visible = true;
    icon5->m_color = 0xFFFFFF00;
}

/*
================
OptionsScreen::OnExit
================
*/
void OptionsScreen::OnExit()
{
    SingItGenericMenuScreen::OnExit();
}

/*
================
OptionsScreen::UnloadAssets
================
*/
void OptionsScreen::UnloadAssets()
{
}

/*
================
OptionsScreen::LoadAssets
================
*/
void OptionsScreen::LoadAssets()
{
}
}
