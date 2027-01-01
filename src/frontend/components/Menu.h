// Menu.h -- inline methods of a frontend menu: enabling controls and checking whether it is vertical

#include "game.h"

namespace Frontend
{
/*
================
Menu::EnableControls
================
*/
inline void Menu::EnableControls(bool bState)
{
    m_bEnableControls = bState;
}

/*
================
Menu::IsVerticalMenu
================
*/
inline bool Menu::IsVerticalMenu() const
{
    return m_verticalMenu;
}
}
