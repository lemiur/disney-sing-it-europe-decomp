// Node.h -- inline functions of the scene node

#ifndef ENGINE_GLSCENE_NODE_H
#define ENGINE_GLSCENE_NODE_H

#include "game.h"

namespace glScene
{

/*
================
Node::SetAlphaFloat

Clamps the value to 0..1 and writes it into the low byte of the colour
================
*/
inline void Node::SetAlphaFloat(float a)
{
    a = a < 1.0f ? a : 1.0f;
    a = a > 0.0f ? a : 0.0f;
    unsigned int u = (unsigned int)(a * 255.0f);
    m_color &= 0xFFFFFF00;
    m_color |= u;
}

}

#endif
