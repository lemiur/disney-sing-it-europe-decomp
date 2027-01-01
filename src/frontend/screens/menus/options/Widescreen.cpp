// Widescreen.cpp -- the options screen for choosing between 4:3 and 16:9 display

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
/*
================
WidescreenScreen::WidescreenScreen

Names the screen, disables transition fades, and assigns the widescreen scene script
================
*/
WidescreenScreen::WidescreenScreen(const std::string &name)
{
    m_name = name;
    m_transitionOnTime = 0.0f;
    m_transitionOffTime = 0.0f;
    m_worldHelper.m_scriptName = "scripts/wide.lua";
}

/*
================
WidescreenScreen::~WidescreenScreen
================
*/
WidescreenScreen::~WidescreenScreen()
{
}

/*
================
WidescreenScreen::UpdateInput

Up and down toggle between 4:3 and 16:9 immediately and move the highlight.
Go saves the choice to the profile and leaves the screen, while back restores the saved setting and leaves.
================
*/
void WidescreenScreen::UpdateInput()
{
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        if (pad->IsPressed(zoePad::Pad::kGo, 0))
        {
            Profile_Space::getProfile()->SetWideScreen(m_ScreenAspect);
            AutoSave::Save();
            TransitionBack();
        }
        else if (pad->IsPressed(zoePad::Pad::kBack, 0))
        {
            Profile_Space::getProfile()->GetWideScreen(m_ScreenAspect);
            SetWideScreen(m_ScreenAspect != 0);
            TransitionBack();
        }
        else
        {
            if (!pad->IsPressed(zoePad::Pad::kUp, 0) && !pad->IsPressed(zoePad::Pad::kDown, 0))
            {
                return;
            }
            m_ScreenAspect = !m_ScreenAspect;
            SetWideScreen(m_ScreenAspect != 0);
            if (m_ScreenAspect != 0)
            {
                m_LetterBoxHighlight->m_visible = false;
                m_WidescreenHighlight->m_visible = true;
            }
            else
            {
                m_LetterBoxHighlight->m_visible = true;
                m_WidescreenHighlight->m_visible = false;
            }
        }
    }
}

/*
================
WidescreenScreen::UpdateActive
================
*/
void WidescreenScreen::UpdateActive(const float elapsed)
{
    Screen::UpdateActive(elapsed);
}

/*
================
WidescreenScreen::Draw
================
*/
void WidescreenScreen::Draw()
{
    Screen::Draw();
}

/*
================
WidescreenScreen::OnEnter

Loads the saved aspect ratio from the profile and shows the matching 4:3 or 16:9 highlight in the scene
================
*/
void WidescreenScreen::OnEnter()
{
    Screen::OnEnter();
    Profile_Space::getProfile()->GetWideScreen(m_ScreenAspect);
    m_LetterBoxHighlight = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "screen_pos_4_3_selected");
    ASSERT(122, m_LetterBoxHighlight);
    m_LetterBoxHighlight->m_visible = false;
    m_WidescreenHighlight = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "screen_pos_16_9_selected");
    ASSERT(127, m_WidescreenHighlight);
    m_WidescreenHighlight->m_visible = false;
    if (m_ScreenAspect != 0)
    {
        m_WidescreenHighlight->m_visible = true;
    }
    else
    {
        m_LetterBoxHighlight->m_visible = true;
    }
}

/*
================
WidescreenScreen::OnExit
================
*/
void WidescreenScreen::OnExit()
{
    Screen::OnExit();
}

/*
================
WidescreenScreen::OnActive
================
*/
void WidescreenScreen::OnActive()
{
    Screen::OnActive();
}

/*
================
WidescreenScreen::OnDeactive
================
*/
void WidescreenScreen::OnDeactive()
{
    Screen::OnDeactive();
}

/*
================
WidescreenScreen::UnloadAssets
================
*/
void WidescreenScreen::UnloadAssets()
{
}

/*
================
WidescreenScreen::LoadAssets
================
*/
void WidescreenScreen::LoadAssets()
{
}
}
