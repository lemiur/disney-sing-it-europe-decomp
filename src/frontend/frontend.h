// frontend.h -- inline accessors of the front end: skins, screens, game input, scene worlds, message box, background mode and menu state

#include "game.h"

namespace Frontend
{
/*
================
Frontend::GetSkin
================
*/
inline Data::FrontendSkin *Frontend::GetSkin() const
{
    return m_frontendSkin;
}

/*
================
Frontend::GetGameSkin
================
*/
inline GameSkin *Frontend::GetGameSkin()
{
    return &m_gameSkin;
}

/*
================
Frontend::GetScreenManager
================
*/
inline ScreenManager *Frontend::GetScreenManager()
{
    return &m_screens;
}

/*
================
Frontend::GetGameIO
================
*/
inline GameIO *Frontend::GetGameIO()
{
    return &m_io;
}

/*
================
Frontend::GetGameInput
================
*/
inline GameInput *Frontend::GetGameInput()
{
    return &m_io.m_in;
}

/*
================
Frontend::UseTextureBackground
================
*/
inline void Frontend::UseTextureBackground()
{
    SetBackground(true);
}

/*
================
Frontend::UseVideoBackground
================
*/
inline void Frontend::UseVideoBackground()
{
    SetBackground(false);
}

/*
================
Frontend::GetSkinWorld
================
*/
inline glScene::World *Frontend::GetSkinWorld()
{
    return m_skinWorld;
}

/*
================
Frontend::GetSharedWorld
================
*/
inline glScene::World *Frontend::GetSharedWorld()
{
    return m_sharedWorld;
}

/*
================
Frontend::GetMessageBox
================
*/
inline MessageBox *Frontend::GetMessageBox()
{
    return m_pMessageBox;
}

/*
================
Frontend::IsInGame
================
*/
inline bool Frontend::IsInGame()
{
    return m_inGame;
}

/*
================
Frontend::SetInGame
================
*/
inline void Frontend::SetInGame(bool to)
{
    m_inGame = to;
}

/*
================
Frontend::SetLastMenuScreen
================
*/
inline void Frontend::SetLastMenuScreen(MenuScreen *menu)
{
    m_lastMenuScreen = menu;
}

/*
================
Frontend::GetLastMenuScreen
================
*/
inline MenuScreen *Frontend::GetLastMenuScreen()
{
    return m_lastMenuScreen;
}
}
