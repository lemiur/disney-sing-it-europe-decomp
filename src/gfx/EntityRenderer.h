// EntityRenderer.h -- base renderer for screen entities: holds the pivot point

#include "game.h"

/*
================
EntityRenderer::SetPivotPoint

Sets the pivot point used when rendering the entity
================
*/
inline void EntityRenderer::SetPivotPoint(const float x, const float y)
{
    m_pivotPointX = x;
    m_pivotPointY = y;
}

/*
================
EntityRenderer::EntityRenderer

Starts with the pivot point at the origin
================
*/
inline EntityRenderer::EntityRenderer()
    : m_pivotPointX(0.0f), m_pivotPointY(0.0f)
{
}

/*
================
EntityRenderer::~EntityRenderer
================
*/
inline EntityRenderer::~EntityRenderer()
{
}

/*
================
EntityRenderer::GetPivotX
================
*/
inline const float EntityRenderer::GetPivotX() const
{
    return m_pivotPointX;
}

/*
================
EntityRenderer::GetPivotY
================
*/
inline const float EntityRenderer::GetPivotY() const
{
    return m_pivotPointY;
}
