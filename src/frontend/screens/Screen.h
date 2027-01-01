// Screen.h -- inline default hooks, screen links, and transition flags of a front-end screen

#include "game.h"

namespace Frontend
{
/*
================
Screen::OnLostDevice

Default hook called when the graphics device is lost; does nothing unless overridden
================
*/
inline void Screen::OnLostDevice()
{
}

/*
================
Screen::OnRestoreDevice

Default hook called when the graphics device is restored; does nothing unless overridden
================
*/
inline void Screen::OnRestoreDevice()
{
}

/*
================
Screen::LoadAssets

Default hook for loading a screen's assets; does nothing unless overridden
================
*/
inline void Screen::LoadAssets()
{
}

/*
================
Screen::UnloadAssets

Default hook for unloading a screen's assets; does nothing unless overridden
================
*/
inline void Screen::UnloadAssets()
{
}

/*
================
Screen::SetNextScreen
================
*/
inline void Screen::SetNextScreen(Screen *screen)
{
    m_pNextScreen = screen;
}

/*
================
Screen::GetNextScreen
================
*/
inline Screen *Screen::GetNextScreen() const
{
    return m_pNextScreen;
}

/*
================
Screen::SetPreviousScreen
================
*/
inline void Screen::SetPreviousScreen(Screen *screen)
{
    m_pPrevScreen = screen;
}

/*
================
Screen::GetPreviousScreen
================
*/
inline Screen *Screen::GetPreviousScreen() const
{
    return m_pPrevScreen;
}

/*
================
Screen::SetTransitionedToScreen

Marks this screen as entered via a forward transition
================
*/
inline void Screen::SetTransitionedToScreen()
{
    m_transitionBack = false;
}

/*
================
Screen::SetTransitionedBackToScreen

Marks this screen as entered by returning from a later screen
================
*/
inline void Screen::SetTransitionedBackToScreen()
{
    m_transitionBack = true;
}

/*
================
Screen::HaveTransitionedBack

Returns whether this screen was entered by transitioning back
================
*/
inline bool Screen::HaveTransitionedBack()
{
    return m_transitionBack;
}

/*
================
Screen::GetName
================
*/
inline const std::string &Screen::GetName() const
{
    return m_name;
}
}
