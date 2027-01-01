// SingItGenericMenu.h -- front-end menus and scrolling list menus backed by a glScene world

#include "game.h"

namespace Frontend
{
/*
================
SingItGenericMenu::SetWorld

Sets the scene world that holds this menu's visual nodes
================
*/
inline void SingItGenericMenu::SetWorld(glScene::World *world)
{
    m_world = world;
}

/*
================
SingItGenericMenu::SetTransitioningBack

Marks the menu as leaving back to the previous screen
================
*/
inline void SingItGenericMenu::SetTransitioningBack()
{
    m_transitioningBack = true;
}

/*
================
SingItGenericMenu::SetFocus
================
*/
inline void SingItGenericMenu::SetFocus(bool state)
{
    m_focus = state;
}

/*
================
SingItGenericMenu::IsFocused
================
*/
inline bool SingItGenericMenu::IsFocused() const
{
    return m_focus;
}

/*
================
SingItGenericMenu::SetSelectedButtonVisible

Shows or hides the currently selected button node
================
*/
inline void SingItGenericMenu::SetSelectedButtonVisible(bool val)
{
    m_selectedButton->m_visible = val;
}

/*
================
ScrollingGenericMenu::IsFull

Returns true once the virtual entry list has reached its maximum size
================
*/
inline bool ScrollingGenericMenu::IsFull()
{
    return (int) m_virtualButtonNames.size() >= m_virtualButtonMax;
}

/*
================
ScrollingGenericMenu::IsEmpty

Returns true when the menu has no virtual entries
================
*/
inline bool ScrollingGenericMenu::IsEmpty()
{
    return m_virtualButtonNames.size() == 0;
}

/*
================
ScrollingGenericMenu::GetCurrentVirtualEntryNum

Returns the number of virtual entries currently in the list
================
*/
inline int ScrollingGenericMenu::GetCurrentVirtualEntryNum()
{
    return m_virtualButtonNames.size();
}

/*
================
ScrollingGenericMenu::SetSelectionCB

Sets the callback and caller context invoked when a virtual entry is chosen
================
*/
inline void ScrollingGenericMenu::SetSelectionCB(void (*val)(void *, int), void *context)
{
    m_selectionCB = val;
    m_context = context;
}

/*
================
ScrollingGenericMenu::GetVirtualScroll

Returns the current scroll offset into the virtual entry list
================
*/
inline int ScrollingGenericMenu::GetVirtualScroll() const
{
    return m_virtualScroll;
}

/*
================
ScrollingGenericMenu::GetVirtualButtonNames
================
*/
inline const std::vector<std::string> &ScrollingGenericMenu::GetVirtualButtonNames()
{
    return m_virtualButtonNames;
}

/*
================
ScrollingGenericMenu::SetActivePlayer

Sets which player (0 or 1) controls this menu
================
*/
inline void ScrollingGenericMenu::SetActivePlayer(int val)
{
    m_activePlayer = val;
    ASSERT(146, m_activePlayer>=0 && m_activePlayer < 2);
}
}
