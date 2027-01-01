// Screen.cpp -- base class of front-end screens: state transitions, scene lifecycle, and screen navigation

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
/*
================
Screen::Screen

Starts the screen hidden with no name, no neighbouring screens, zero transition times, and no exit callback
================
*/
Screen::Screen()
    : m_worldHelper(*g_FE),
      m_name(""),
      m_pNextScreen(NULL),
      m_pPrevScreen(NULL),
      m_transitionBack(false),
      m_exitToMainMenuScreen(false),
      m_transitionOnTime(0.0f),
      m_transitionOffTime(0.0f),
      m_transitionPos(0.0f)
{
    m_screenState = Screen_Hidden;
    m_ExitCallback = NULL;
}

/*
================
Screen::~Screen
================
*/
Screen::~Screen()
{
}

/*
================
Screen::ExitToMainMenuScreen

Transitions to the main menu and restores the default background video
================
*/
void Screen::ExitToMainMenuScreen()
{
    TransitionTo("MainMenu");
    g_FE->SetDrawBackground(false);
    g_FE->UseVideoBackground();
    g_FE->SetDrawBackground(true);
    g_FE->RevertDefaultBackgroundVideo();
}

/*
================
Screen::ExitToTitleScreen

Transitions to the title screen and restores the default background video
================
*/
void Screen::ExitToTitleScreen()
{
    TransitionTo("TitleScreen");
    g_FE->SetDrawBackground(false);
    g_FE->UseVideoBackground();
    g_FE->SetDrawBackground(true);
    g_FE->RevertDefaultBackgroundVideo();
}

/*
================
Screen::TransitionTo

Starts transitioning off toward the named screen and notes whether the destination is the main menu
================
*/
void Screen::TransitionTo(const std::string &screen_name)
{
    m_transitionBack = false;
    if (screen_name == "MainMenu")
    {
        m_exitToMainMenuScreen = true;
    }
    else
    {
        m_exitToMainMenuScreen = false;
    }
    m_pNextScreen = g_FE->GetScreenManager()->GetScreen(std::string(screen_name));
    SetScreenState(Screen_TransitionOff);
}

/*
================
Screen::TransitionBack

Starts transitioning off to return to the previous screen
================
*/
void Screen::TransitionBack()
{
    m_transitionBack = true;
    m_exitToMainMenuScreen = false;
    SetScreenState(Screen_TransitionOff);
}

/*
================
Screen::Update

Advances the screen's scene and drives its transition or active update each frame.
Transitions wait for both the timer and any "OnEnter" or "OnExit" scene command before completing.
================
*/
void Screen::Update(const float elapsed)
{
    m_worldHelper.Update(elapsed);
    if (m_screenState == Screen_TransitionOff)
    {
        if (m_worldHelper.m_world->CommandExists("OnExit"))
        {
            if (!UpdateTransition(elapsed, m_transitionOffTime, TRANSITION_OFF))
            {
                if (!m_worldHelper.m_world->IsCommandRunning("OnExit"))
                {
                    TransitionOffFinished();
                }
            }
        }
        else if (!UpdateTransition(elapsed, m_transitionOffTime, TRANSITION_OFF))
        {
            TransitionOffFinished();
        }
    }
    else if (m_screenState == Screen_TransitionOn)
    {
        if (m_worldHelper.m_world->CommandExists("OnEnter"))
        {
            if (!UpdateTransition(elapsed, m_transitionOnTime, TRANSITION_ON))
            {
                if (!m_worldHelper.m_world->IsCommandRunning("OnEnter"))
                {
                    TransitionOnFinished();
                }
            }
        }
        else if (!UpdateTransition(elapsed, m_transitionOnTime, TRANSITION_ON))
        {
            TransitionOnFinished();
        }
    }
    else if (m_screenState == Screen_Active)
    {
        UpdateActive(elapsed);
        UpdateInput();
        m_screenAdjuster.UpdateInput();
    }
}

/*
================
Screen::TransitionOnFinished

Marks the screen active once its enter transition finishes
================
*/
void Screen::TransitionOnFinished()
{
    SetScreenState(Screen_Active);
}

/*
================
Screen::TransitionOffFinished

Hands control to the previous screen or the chosen next screen once the exit transition finishes
================
*/
void Screen::TransitionOffFinished()
{
    if (m_transitionBack)
    {
        g_FE->GetScreenManager()->GoToPreviousScreen();
    }
    else
    {
        g_FE->GetScreenManager()->GoToScreen(m_pNextScreen);
    }
}

/*
================
Screen::UpdateTransition

Advances the transition progress in the given direction (1 for entering, -1 for leaving) and clamps it to 0..1.
Returns true while the transition is still running, or false once it reaches the end.
================
*/
bool Screen::UpdateTransition(const float elapsed, float transitionTime, int direction)
{
    if (transitionTime == 0.0f)
    {
        if (direction == TRANSITION_ON)
        {
            m_transitionPos = 1.0f;
        }
        else if (direction == TRANSITION_OFF)
        {
            m_transitionPos = 0.0f;
        }
        return false;
    }
    float transitionDelta = elapsed / transitionTime;
    m_transitionPos += direction * transitionDelta;
    if (m_transitionPos <= 0.0f || m_transitionPos >= 1.0f)
    {
        if (m_transitionPos > 1.0f)
        {
            m_transitionPos = 1.0f;
        }
        else if (m_transitionPos < 0.0f)
        {
            m_transitionPos = 0.0f;
        }
        return false;
    }
    else
    {
        return true;
    }
}

/*
================
Screen::UpdateInput

Virtual hook overridden by screens to read controller input while active
================
*/
void Screen::UpdateInput()
{
}

/*
================
Screen::UpdateActive

Virtual hook overridden by screens for per-frame logic while active
================
*/
void Screen::UpdateActive(const float elapsed)
{
}

/*
================
Screen::Draw

Renders the screen's scene
================
*/
void Screen::Draw()
{
    m_worldHelper.Render();
}

/*
================
Screen::OnEnter

Notifies the scene helper that the screen is entering and attaches the layout adjuster to its world
================
*/
void Screen::OnEnter()
{
    m_worldHelper.OnEnter();
    m_screenAdjuster.OnEnter(m_worldHelper.m_world);
}

/*
================
Screen::OnExit

Detaches the layout adjuster, notifies the scene helper of exit, and invokes the exit callback if set
================
*/
void Screen::OnExit()
{
    m_screenAdjuster.Detach();
    m_worldHelper.OnExit();
    if (m_ExitCallback != NULL)
    {
        m_ExitCallback();
    }
}

/*
================
Screen::OnActive

Notifies the scene helper that the screen has become active
================
*/
void Screen::OnActive()
{
    m_worldHelper.OnActive();
}

/*
================
Screen::OnDeactive

Notifies the scene helper that the screen is no longer active
================
*/
void Screen::OnDeactive()
{
    m_worldHelper.OnDeactive();
}

/*
================
Screen::SetScreenState

Changes the screen's state, resets transition progress when starting a transition, and invokes the matching lifecycle callback
================
*/
void Screen::SetScreenState(ScreenState state)
{
    if (m_screenState != state)
    {
        m_screenState = state;
        if (m_screenState == Screen_TransitionOn)
        {
            m_transitionPos = 0.0f;
            OnEnter();
        }
        else if (m_screenState == Screen_TransitionOff)
        {
            m_transitionPos = 1.0f;
            OnDeactive();
        }
        else if (m_screenState == Screen_Hidden)
        {
            OnExit();
        }
        else if (m_screenState == Screen_Active)
        {
            OnActive();
        }
    }
}

/*
================
Screen::GetTransitionOnTime
================
*/
float Screen::GetTransitionOnTime() const
{
    return m_transitionOnTime;
}

/*
================
Screen::GetTransitionOffTime
================
*/
float Screen::GetTransitionOffTime() const
{
    return m_transitionOffTime;
}

/*
================
Screen::GetTransitionPos
================
*/
float Screen::GetTransitionPos() const
{
    return m_transitionPos;
}

/*
================
Screen::GetTransitionAlpha

Returns the fade overlay alpha (0 to 255) from the current transition position, where 255 is fully hidden and 0 is fully shown
================
*/
unsigned int Screen::GetTransitionAlpha() const
{
    unsigned int alpha = 255.0f - m_transitionPos * 255.0f;
    return alpha;
}

/*
================
GetNextComponent

Logs names until it finds the component, then steps forward or backward with wraparound.
If the component is absent, it steps from the first entry and returns the second or the last.
================
*/
glScene::Component *GetNextComponent(std::list<glScene::Component *> &list, glScene::Component *in, bool forwards)
{
    ASSERT(393, list.size() >1);
    std::list<glScene::Component *>::iterator it = list.begin();
    while (it != list.end())
    {
        glScene::Component *c = *it;
        zoePrintf("%s\n", c->m_name.c_str());
        if (c == in)
        {
            break;
        }
        ++it;
    }
    if (it == list.end())
    {
        it = list.begin();
    }
    if (forwards)
    {
        ++it;
        if (it == list.end())
        {
            it = list.begin();
        }
    }
    else
    {
        if (it == list.begin())
        {
            it = list.end();
        }
        --it;
    }
    return *it;
}

/*
================
ScreenAdjuster::UpdateInput

Select pressed while Start is held toggles the layout display. While it is on, the shoulder buttons cycle through sprites, so the world must contain one.
The directional buttons move the chosen sprite while m_scaleMode is set and resize it otherwise. kTwo switches between the two.
================
*/
void ScreenAdjuster::UpdateInput()
{
    zoePad::Pad *pad = g_FE->GetController(0);
    ASSERT(433, pad);
    if (pad->IsHeld(zoePad::Pad::kStart) && pad->IsPressed(zoePad::Pad::kSelect, 0))
    {
        m_active = !m_active;
    }
    if (!m_active)
    {
        if (m_text != NULL)
        {
            m_text->m_text = "";
        }
    }
    else
    {
        if (m_focus != NULL)
        {
            if (m_scaleMode)
            {
                if (pad->IsHeld(zoePad::Pad::kRight))
                {
                    m_focus->m_position.SetX(m_focus->m_position.GetX() + 1.0f);
                }
                if (pad->IsHeld(zoePad::Pad::kLeft))
                {
                    m_focus->m_position.SetX(m_focus->m_position.GetX() - 1.0f);
                }
                if (pad->IsHeld(zoePad::Pad::kUp))
                {
                    m_focus->m_position.SetY(m_focus->m_position.GetY() - 1.0f);
                }
                if (pad->IsHeld(zoePad::Pad::kDown))
                {
                    m_focus->m_position.SetY(m_focus->m_position.GetY() + 1.0f);
                }
            }
            else
            {
                if (pad->IsHeld(zoePad::Pad::kRight))
                {
                    m_focus->m_size.SetX(m_focus->m_size.GetX() + 1.0f);
                }
                if (pad->IsHeld(zoePad::Pad::kLeft))
                {
                    m_focus->m_size.SetX(m_focus->m_size.GetX() - 1.0f);
                }
                if (pad->IsHeld(zoePad::Pad::kUp))
                {
                    m_focus->m_size.SetY(m_focus->m_size.GetY() - 1.0f);
                }
                if (pad->IsHeld(zoePad::Pad::kDown))
                {
                    m_focus->m_size.SetY(m_focus->m_size.GetY() + 1.0f);
                }
            }
        }
        if (pad->IsPressed(zoePad::Pad::kLShoulder1, 0) || pad->IsPressed(zoePad::Pad::kRShoulder1, 0))
        {
            bool forwards = pad->IsPressed(zoePad::Pad::kLShoulder1, 0);
            glScene::Component *runner = m_focus;
            m_focus = NULL;
            while (m_focus == NULL)
            {
                runner = GetNextComponent(m_world->m_components, runner, forwards);
                m_focus = dynamic_cast<glScene::Sprite *>(runner);
            }
        }
        if (pad->IsPressed(zoePad::Pad::kTwo, 0))
        {
            m_scaleMode = !m_scaleMode;
        }
        if (m_text != NULL && m_focus != NULL)
        {
            char buffer[256];
            sprintf(buffer, "%s [%.1f,%.1f] [%.1f,%.1f] <%d>", m_focus->m_name.c_str(),
                m_focus->m_position.GetX(), m_focus->m_position.GetY(), m_focus->m_size.GetX(), m_focus->m_size.GetY(), m_scaleMode);
            m_text->m_text = buffer;
        }
    }
}

/*
================
ScreenAdjuster::OnEnter

Adds a text label to the world and attaches it to the root group for the layout display
================
*/
void ScreenAdjuster::OnEnter(glScene::World *world)
{
    m_world = world;
    m_focus = NULL;
    m_text = new glScene::Text;
    m_world->m_components.push_back(m_text);
    m_text->m_visible = true;
    m_text->m_position.SetXYZ(500.0f, 100.0f, 0.0f);
    m_text->m_size = 50.0f;
    m_text->m_text = "";
    m_text->m_scale.SetXYZ(1.0f, 1.0f, 1.0f);
    m_text->m_bounds.SetXYZ(50.0f, 500.0f, 1.0f);
    glScene::Component *cmp = glScene::CmpListFindByName(m_world->m_components, "root");
    glScene::NodeGroup *parentNG = dynamic_cast<glScene::NodeGroup *>(cmp);
    ASSERT(545, parentNG);
    parentNG->m_children.push_back(m_text);
}

/*
================
ScreenAdjuster::Detach

Clears references to the current scene world, debug text, and focused sprite when leaving a screen
================
*/
void ScreenAdjuster::Detach()
{
    m_world = NULL;
    m_text = NULL;
    m_focus = NULL;
}

/*
================
ScreenAdjuster::ScreenAdjuster

Starts the layout adjuster inactive with no scene world, debug text, or focused sprite
================
*/
ScreenAdjuster::ScreenAdjuster()
    : m_active(false)
{
    m_focus = NULL;
    m_text = NULL;
    m_world = NULL;
}
}
