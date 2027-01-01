// glSceneButtonMenuItem.h -- inline accessors of a menu button backed by glScene nodes

#include "game.h"

namespace Frontend
{
/*
================
glSceneButtonMenuItem::GetNode
================
*/
inline glScene::Node *glSceneButtonMenuItem::GetNode() const
{
    return m_node;
}

/*
================
glSceneButtonMenuItem::SetNode
================
*/
inline void glSceneButtonMenuItem::SetNode(glScene::Node *val)
{
    m_node = val;
}

/*
================
glSceneButtonMenuItem::SetTextNode
================
*/
inline void glSceneButtonMenuItem::SetTextNode(glScene::Node *val)
{
    m_textNode = val;
}

/*
================
glSceneButtonMenuItem::SetEnabledColouring

guess: Controls whether the button changes colour when enabled or disabled
================
*/
inline void glSceneButtonMenuItem::SetEnabledColouring(bool val)
{
    m_enabledColouring = val;
}
}
