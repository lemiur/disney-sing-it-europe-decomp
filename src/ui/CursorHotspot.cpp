// CursorHotspot.cpp -- an on-screen region with a bounding box that tracks when a cursor is over it

#include "game.h"
#include "zoeMath.h"

/*
================
CursorHotspot::CursorHotspot

Builds a hotspot around a copy of an existing screen entity and computes its initial bounding box
================
*/
CursorHotspot::CursorHotspot(const ScreenEntity &screenEntity)
    : m_screenEntity(screenEntity), m_state(m_aabb)
{
    UpdateAABB();
}

/*
================
CursorHotspot::CursorHotspot

Builds a hotspot with a new screen entity of the given size and centering, and computes its initial bounding box
================
*/
CursorHotspot::CursorHotspot(EntityRenderer *renderer, const float width, const float height, const bool centred)
    : m_screenEntity(renderer, width, height, centred), m_state(m_aabb)
{
    UpdateAABB();
}

/*
================
CursorHotspot::~CursorHotspot
================
*/
CursorHotspot::~CursorHotspot()
{
}

/*
================
CursorHotspot::GetPos
================
*/
const zoeMath::vector3 &CursorHotspot::GetPos() const
{
    return m_screenEntity.GetPos();
}

/*
================
CursorHotspot::SetPos

Moves the hotspot to a new position and refreshes its bounding box
================
*/
void CursorHotspot::SetPos(zoeMath::vector3 &pos)
{
    m_screenEntity.SetPos(pos);
    UpdateAABB();
}

/*
================
CursorHotspot::Move

Offsets the hotspot's position by a translation vector and refreshes its bounding box
================
*/
void CursorHotspot::Move(zoeMath::vector3 &trans)
{
    m_screenEntity.Move(trans);
    UpdateAABB();
}

/*
================
CursorHotspot::GetWidth
================
*/
const float CursorHotspot::GetWidth() const
{
    return m_screenEntity.GetWidth();
}

/*
================
CursorHotspot::GetHeight
================
*/
const float CursorHotspot::GetHeight() const
{
    return m_screenEntity.GetHeight();
}

/*
================
CursorHotspot::SetDimensions

Changes the hotspot's width and height and refreshes its bounding box
================
*/
void CursorHotspot::SetDimensions(const float width, const float height)
{
    m_screenEntity.SetDimensions(width, height);
    UpdateAABB();
}

/*
================
CursorHotspot::Scale

Scales the hotspot's dimensions by a factor and refreshes its bounding box
================
*/
void CursorHotspot::Scale(const float scaleFactor)
{
    m_screenEntity.Scale(scaleFactor);
    UpdateAABB();
}

/*
================
CursorHotspot::Update

Updates the hover state for the given cursor position
================
*/
void CursorHotspot::Update(const float cursorX, const float cursorY)
{
    m_state.Update(cursorX, cursorY);
}

/*
================
CursorHotspot::Render
================
*/
void CursorHotspot::Render() const
{
    m_screenEntity.Render();
}

/*
================
CursorHotspot::UpdateAABB

Recomputes the top-left and bottom-right corners of the bounding box from the entity's position, size and centering
================
*/
void CursorHotspot::UpdateAABB()
{
    zoeMath::vector3 tl(GetPos());
    if (m_screenEntity.IsCentred())
    {
        tl.SetX(tl.GetX() - GetWidth() * 0.5f);
        tl.SetY(tl.GetY() - GetHeight() * 0.5f);
    }
    zoeMath::vector3 br(tl);
    br.SetX(br.GetX() + GetWidth());
    br.SetY(br.GetY() + GetHeight());
    m_aabb.TL = tl;
    m_aabb.BR = br;
}
