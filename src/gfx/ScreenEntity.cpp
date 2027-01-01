// ScreenEntity.cpp -- a drawable screen object with position, size, orientation, pivot and renderer

#include "game.h"
#include "zoeMath.h"

/*
================
ScreenEntity::ScreenEntity

Creates an entity at the origin with zero orientation and pivot, taking ownership of the renderer
================
*/
ScreenEntity::ScreenEntity(EntityRenderer *renderer, const float width, const float height, const bool centred)
    : m_pos(0.0f, 0.0f, 0.0f), m_width(width), m_height(height), m_orientation(0.0f), m_pivotX(0.0f), m_pivotY(0.0f), m_centred(centred), m_renderer(renderer)
{
}

/*
================
ScreenEntity::~ScreenEntity

Destroys the entity and deletes its renderer
================
*/
ScreenEntity::~ScreenEntity()
{
    delete m_renderer;
}

/*
================
ScreenEntity::GetPos
================
*/
const zoeMath::vector3 &ScreenEntity::GetPos() const
{
    return m_pos;
}

/*
================
ScreenEntity::SetPos
================
*/
void ScreenEntity::SetPos(zoeMath::vector3 &pos)
{
    m_pos = pos;
}

/*
================
ScreenEntity::Move

Shifts the entity's position by the given offset
================
*/
void ScreenEntity::Move(zoeMath::vector3 &trans)
{
    zoeMath::Add(m_pos, m_pos, trans);
}

/*
================
ScreenEntity::GetOrientation
================
*/
const float ScreenEntity::GetOrientation() const
{
    return m_orientation;
}

/*
================
ScreenEntity::SetOrientation
================
*/
void ScreenEntity::SetOrientation(const float orientation)
{
    m_orientation = orientation;
}

/*
================
ScreenEntity::GetWidth
================
*/
const float ScreenEntity::GetWidth() const
{
    return m_width;
}

/*
================
ScreenEntity::GetHeight
================
*/
const float ScreenEntity::GetHeight() const
{
    return m_height;
}

/*
================
ScreenEntity::SetDimensions

Sets the entity's width and height on screen
================
*/
void ScreenEntity::SetDimensions(const float width, const float height)
{
    m_width = width;
    m_height = height;
}

/*
================
ScreenEntity::Scale

Multiplies the entity's current width and height by the given factor
================
*/
void ScreenEntity::Scale(const float scaleFactor)
{
    m_width *= scaleFactor;
    m_height *= scaleFactor;
}

/*
================
ScreenEntity::SetPivotPoint

Sets the pivot point as fractions of the entity's width and height
================
*/
void ScreenEntity::SetPivotPoint(const float x, const float y)
{
    m_pivotX = x;
    m_pivotY = y;
}

/*
================
ScreenEntity::Render

Updates the renderer's scaled pivot point and draws the entity when a renderer is attached
================
*/
void ScreenEntity::Render() const
{
    if (m_renderer != NULL)
    {
        m_renderer->SetPivotPoint(m_pivotX * m_width, m_pivotY * m_height);
        m_renderer->Render(m_pos.GetX(), m_pos.GetY(), m_pos.GetZ(), GetWidth(), GetHeight(), m_orientation, m_centred);
    }
}
