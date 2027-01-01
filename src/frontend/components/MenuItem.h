// MenuItem.h -- inline methods of a menu entry: default hooks, focus, and enabled state

#include "game.h"

namespace Frontend
{
/*
================
MenuItem::~MenuItem

Does nothing on its own; exists so derived menu items destroy cleanly through a base pointer
================
*/
inline MenuItem::~MenuItem()
{
}

/*
================
MenuItem::Update

Does nothing by default; subclasses override it to update each frame
================
*/
inline void MenuItem::Update(const float elapsed)
{
}

/*
================
MenuItem::Render

Does nothing by default; subclasses override it to draw the item
================
*/
inline void MenuItem::Render() const
{
}

/*
================
MenuItem::Focus
================
*/
inline void MenuItem::Focus()
{
    SetFocus(true);
}

/*
================
MenuItem::Defocus
================
*/
inline void MenuItem::Defocus()
{
    SetFocus(false);
}

/*
================
MenuItem::HasFocus
================
*/
inline bool MenuItem::HasFocus() const
{
    return m_focus;
}

/*
================
MenuItem::IsEnabled
================
*/
inline bool MenuItem::IsEnabled() const
{
    return m_enabled;
}

/*
================
MenuItem::Enable
================
*/
inline void MenuItem::Enable()
{
    SetEnabled(true);
}

/*
================
MenuItem::Disable
================
*/
inline void MenuItem::Disable()
{
    SetEnabled(false);
}
}
