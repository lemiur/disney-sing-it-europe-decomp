// TextEntry.h -- inline accessors for entering a player profile name

#include "game.h"

namespace Frontend
{
/*
================
TextEntry::GetEnabled
================
*/
inline bool TextEntry::GetEnabled()
{
    return m_enabled;
}

/*
================
TextEntry::SetNameText

Sets the scene text that displays the entered profile name
================
*/
inline void TextEntry::SetNameText(glScene::Text *text)
{
    m_nameText = text;
}

/*
================
TextEntry::SetSprite

Sets one of the arrow sprites by position and state
================
*/
inline void TextEntry::SetSprite(int pos, int state, glScene::Sprite *sprite)
{
    m_arrows[pos][state] = sprite;
}
}
