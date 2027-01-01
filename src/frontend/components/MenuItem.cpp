// MenuItem.cpp -- an entry of a menu: place, size, scale, and whether it has the focus and can be chosen

#include "game.h"

namespace Frontend
{
/*
================
MenuItem::MenuItem

An entry starts at the origin with size 100 by 50 and scale 1, enabled and without the focus
================
*/
MenuItem::MenuItem()
    : m_pos_x(0.0f), m_pos_y(0.0f), m_width(100.0f), m_height(50.0f), m_scale_x(1.0f), m_scale_y(1.0f), m_focus(false), m_enabled(true)
{
}

/*
================
MenuItem::SetPos

Places the item on the screen
================
*/
void MenuItem::SetPos(const float x, const float y)
{
    m_pos_x = x;
    m_pos_y = y;
}

/*
================
MenuItem::SetSize

Sets the item's size before scaling
================
*/
void MenuItem::SetSize(const float w, const float h)
{
    m_width = w;
    m_height = h;
}

/*
================
MenuItem::SetScale

Stretches the item; 1 is its own size
================
*/
void MenuItem::SetScale(const float x, const float y)
{
    m_scale_x = x;
    m_scale_y = y;
}

/*
================
MenuItem::SetFocus
================
*/
void MenuItem::SetFocus(const bool b)
{
    m_focus = b;
}

/*
================
MenuItem::SetEnabled
================
*/
void MenuItem::SetEnabled(const bool enable)
{
    m_enabled = enable;
}
}
