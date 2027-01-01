// CursorHotspotState.cpp -- tracks whether the cursor is over a hotspot box and whether that changed

#include "game.h"
#include "zoeMath.h"

/*
================
CursorHotspotState::CursorHotspotState

Binds the hotspot to its bounding box and starts with the cursor outside
================
*/
CursorHotspotState::CursorHotspotState(const zoeMath::AABBox &aabb)
    : m_aabb(aabb), m_overThisFrame(false), m_overLastFrame(false)
{
}

/*
================
CursorHotspotState::~CursorHotspotState
================
*/
CursorHotspotState::~CursorHotspotState()
{
}

/*
================
CursorHotspotState::Update

Tests the cursor position against the bounding box and keeps the previous frame's state to detect changes
================
*/
void CursorHotspotState::Update(const float cursorX, const float cursorY)
{
    zoeMath::vector3 cursorPos(cursorX, cursorY, 0.0f);
    m_overLastFrame = m_overThisFrame;
    m_overThisFrame = m_aabb.Contains(cursorPos);
}

/*
================
CursorHotspotState::CursorIsOver
================
*/
const bool CursorHotspotState::CursorIsOver() const
{
    return m_overThisFrame;
}

/*
================
CursorHotspotState::HasChanged

Returns true when the cursor entered or left the hotspot on the last update
================
*/
const bool CursorHotspotState::HasChanged() const
{
    return m_overThisFrame != m_overLastFrame;
}
