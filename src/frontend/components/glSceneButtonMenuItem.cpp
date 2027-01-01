// glSceneButtonMenuItem.cpp -- a menu item backed by a scene node, with hit box, colour tinting and event callbacks

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
static void DefaultEvent();

/*
================
DefaultEvent

Does nothing; used as the initial callback for button focus and enable events
================
*/
static void DefaultEvent()
{
    int a = 0;
}

/*
================
glSceneButtonMenuItem::glSceneButtonMenuItem

Initialises the button with no scene nodes, tinting off and no-op event handlers
================
*/
glSceneButtonMenuItem::glSceneButtonMenuItem()
{
    m_eventHandler_OnFocus = DefaultEvent;
    m_eventHandler_OnDefocus = DefaultEvent;
    m_eventHandler_OnEnable = DefaultEvent;
    m_eventHandler_OnDisable = DefaultEvent;
    m_node = NULL;
    m_textNode = NULL;
    m_enabledColouring = false;
}

/*
================
glSceneButtonMenuItem::~glSceneButtonMenuItem
================
*/
glSceneButtonMenuItem::~glSceneButtonMenuItem()
{
}

/*
================
glSceneButtonMenuItem::CalculateButtonExtents

Computes the button's hit box from the bounding box of the given scene node
================
*/
void glSceneButtonMenuItem::CalculateButtonExtents(glScene::Node &node)
{
    node.GetAABBox(m_hitBox);
}

/*
================
glSceneButtonMenuItem::IsInside

Returns whether the given point lies inside the button's hit box
================
*/
bool glSceneButtonMenuItem::IsInside(const zoeMath::vector3 kPos)
{
    return m_hitBox.Contains(kPos);
}

/*
================
glSceneButtonMenuItem::SetFocus

Calls the focus or defocus event handler according to whether the button has focus
================
*/
void glSceneButtonMenuItem::SetFocus(const bool f)
{
    if (f == true)
    {
        m_eventHandler_OnFocus();
    }
    else
    {
        m_eventHandler_OnDefocus();
    }
}

/*
================
glSceneButtonMenuItem::SetEnabled

Enables or disables the button, updating its node colours when tinting is active and
firing the matching event handler. Disabled buttons fade the button node's alpha and
dim the text node to grey.
================
*/
void glSceneButtonMenuItem::SetEnabled(const bool enable)
{
    MenuItem::SetEnabled(enable);
    if (enable == true)
    {
        if (m_enabledColouring)
        {
            if (m_node != NULL)
            {
                m_node->m_color = 0xFFFFFFFF;
            }
            if (m_textNode != NULL)
            {
                m_textNode->m_color = 0xFFFFFFFF;
            }
        }
        m_eventHandler_OnEnable();
    }
    else
    {
        if (m_enabledColouring)
        {
            if (m_node != NULL)
            {
                m_node->m_color = 0xFFFFFF77;
            }
            if (m_textNode != NULL)
            {
                m_textNode->m_color = 0x777777FF;
            }
        }
        m_eventHandler_OnDisable();
    }
}
}
