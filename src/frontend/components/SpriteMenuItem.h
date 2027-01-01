// SpriteMenuItem.h -- inline accessors of a menu item drawn as a textured sprite

#include "game.h"

namespace Frontend
{
/*
================
SpriteMenuItem::SetTexture
================
*/
inline void SpriteMenuItem::SetTexture(unsigned int *t)
{
    m_texture = t;
}

/*
================
SpriteMenuItem::GetNormalCol

Returns the color used when the item does not have the focus
================
*/
inline unsigned int SpriteMenuItem::GetNormalCol() const
{
    return m_normalCol;
}

/*
================
SpriteMenuItem::GetFocusCol

Returns the color used when the item has the focus
================
*/
inline unsigned int SpriteMenuItem::GetFocusCol() const
{
    return m_focusCol;
}

/*
================
SpriteMenuItem::Color

Returns the focus color when the item has the focus, otherwise the normal color
================
*/
inline unsigned int SpriteMenuItem::Color() const
{
    return HasFocus() ? GetFocusCol() : GetNormalCol();
}
}

