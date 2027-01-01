// ScoreNameEntry.h -- inline accessors for score name entry: enabled state, name text, arrow sprites, and input completion

#include "game.h"

namespace Frontend
{
/*
================
ScoreNameEntry::GetEnabled
================
*/
inline bool ScoreNameEntry::GetEnabled()
{
    return m_enabled;
}

/*
================
ScoreNameEntry::SetNameText

Sets the scene text object for the entered name
================
*/
inline void ScoreNameEntry::SetNameText(glScene::Text *text)
{
    m_nameText = text;
}

/*
================
ScoreNameEntry::SetSprite

Assigns the arrow sprite for the given position and state
================
*/
inline void ScoreNameEntry::SetSprite(int pos, int state, glScene::Sprite *sprite)
{
    m_arrows[pos][state] = sprite;
}

/*
================
ScoreNameEntry::GetInputFinished
================
*/
inline bool ScoreNameEntry::GetInputFinished()
{
    return m_finishedInput;
}

/*
================
ScoreNameEntry::SetInputFinished
================
*/
inline void ScoreNameEntry::SetInputFinished(bool inputFinished)
{
    m_finishedInput = inputFinished;
}
}
