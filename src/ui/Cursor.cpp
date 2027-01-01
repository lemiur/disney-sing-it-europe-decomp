// Cursor.cpp -- on-screen pointer cursor: position, controller stick movement, screen bounds, and active state

#include "game.h"
#include "zoeMath.h"

/*
================
Cursor::Cursor

Copies both entities and clears the stored cursor coordinates. The cursor starts active and visible.
================
*/
Cursor::Cursor(const ScreenEntity &screenEntity_active, const ScreenEntity &screenEntity_disabled)
    : m_screenEntity_active(screenEntity_active),
      m_screenEntity_disabled(screenEntity_disabled),
      m_offsetX(0.0f),
      m_offsetY(0.0f),
      m_movementSpeed(0.15f),
      m_rotationSpeed(1.0f),
      m_absOffsetX(0.0f),
      m_absOffsetY(0.0f),
      m_screenWidth(g_kGameWidth),
      m_screenHeight(g_kGameHeight),
      m_screenZeroOffset(0.0f),
      m_PadNumber(-1),
      m_AutoPadMove(true),
      m_hidden(false),
      m_active(true)
{
    for (int cursor_num = 0; cursor_num < 2; cursor_num++)
    {
        pos_lastFrame[cursor_num] = 0.0f;
    }
    m_debugRender = false;
}

/*
================
Cursor::Cursor

Creates uncentred active and disabled screen entities from the given renderers and size, starting active and visible at the origin
================
*/
Cursor::Cursor(EntityRenderer *renderer_active, EntityRenderer *renderer_disabled, const float width, const float height)
    : m_screenEntity_active(renderer_active, width, height, false),
      m_screenEntity_disabled(renderer_disabled, width, height, false),
      m_offsetX(0.0f),
      m_offsetY(0.0f),
      m_movementSpeed(0.15f),
      m_rotationSpeed(1.0f),
      m_absOffsetX(0.0f),
      m_absOffsetY(0.0f),
      m_screenWidth(g_kGameWidth),
      m_screenHeight(g_kGameHeight),
      m_screenZeroOffset(0.0f),
      m_PadNumber(-1),
      m_AutoPadMove(true),
      m_hidden(false),
      m_active(true)
{
    for (int cursor_num = 0; cursor_num < 2; cursor_num++)
    {
        pos_lastFrame[cursor_num] = 0.0f;
    }
    m_debugRender = false;
}

/*
================
Cursor::~Cursor
================
*/
Cursor::~Cursor()
{
}

/*
================
Cursor::Update

With a pad present, clamps the cursor and positions both entities. Automatic movement uses the left stick.
================
*/
void Cursor::Update()
{
    zoePad::Pad *pad = zoePad::PadManager::GetPad(m_PadNumber);
    if (pad != NULL)
    {
        bool active = true;
        if (active)
        {
            m_absOffsetX = m_offsetX * m_screenEntity_active.GetWidth();
            // BUG: scales the vertical offset by the cursor's width instead of its height (GetHeight())
            m_absOffsetY = m_offsetY * m_screenEntity_active.GetWidth();
            float move_x = 0.0f;
            float move_y = 0.0f;
            if (m_AutoPadMove)
            {
                float axis_x = pad->GetAxisValue(zoePad::Pad::kLeftStick, zoePad::Pad::kXAxis);
                float axis_y = pad->GetAxisValue(zoePad::Pad::kLeftStick, zoePad::Pad::kYAxis);
                static const float threshold = 0.3f;
                if (axis_x < -threshold)
                {
                    axis_x += threshold;
                    axis_x *= axis_x;
                    axis_x *= -2.0f;
                    move_x = axis_x * m_movementSpeed;
                }
                else if (axis_x > threshold)
                {
                    axis_x -= threshold;
                    axis_x *= axis_x;
                    axis_x *= 2.0f;
                    move_x = axis_x * m_movementSpeed;
                }
                if (axis_y < -threshold)
                {
                    axis_y += threshold;
                    axis_y *= axis_y;
                    axis_y *= 2.0f;
                    move_y = axis_y * m_movementSpeed;
                }
                else if (axis_y > threshold)
                {
                    axis_y -= threshold;
                    axis_y *= axis_y;
                    axis_y *= -2.0f;
                    move_y = axis_y * m_movementSpeed;
                }
            }
            // BUG: adds m_screenZeroOffset on every frame instead of only offsetting the clamped range
            pos_lastFrame[0] += move_x * m_screenWidth + m_screenZeroOffset;
            pos_lastFrame[1] += move_y * m_screenHeight;
            if (pos_lastFrame[0] < 0.0f + m_screenZeroOffset)
            {
                pos_lastFrame[0] = 0.0f + m_screenZeroOffset;
            }
            else if (pos_lastFrame[0] > m_screenWidth + m_screenZeroOffset)
            {
                pos_lastFrame[0] = m_screenWidth + m_screenZeroOffset;
            }
            if (pos_lastFrame[1] < 0.0f)
            {
                pos_lastFrame[1] = 0.0f;
            }
            else if (pos_lastFrame[1] > m_screenHeight)
            {
                pos_lastFrame[1] = m_screenHeight;
            }
            zoeMath::vector3 pos;
            pos.SetX(pos_lastFrame[0] - m_absOffsetX);
            pos.SetY(pos_lastFrame[1] - m_absOffsetY);
            pos.SetZ(0.0f);
            m_screenEntity_active.SetPos(pos);
            m_screenEntity_disabled.SetPos(pos);
        }
    }
}

/*
================
Cursor::Render

Does nothing
================
*/
void Cursor::Render() const
{
}

/*
================
Cursor::SetX
================
*/
void Cursor::SetX(const float pos_x)
{
    pos_lastFrame[0] = pos_x;
}

/*
================
Cursor::SetY
================
*/
void Cursor::SetY(const float pos_y)
{
    pos_lastFrame[1] = pos_y;
}

/*
================
Cursor::GetX
================
*/
const float Cursor::GetX() const
{
    return pos_lastFrame[0];
}

/*
================
Cursor::GetY
================
*/
const float Cursor::GetY() const
{
    return pos_lastFrame[1];
}

/*
================
Cursor::GetOrientation
================
*/
const float Cursor::GetOrientation() const
{
    return m_screenEntity_active.GetOrientation();
}

/*
================
Cursor::GetPos

Returns the cursor's current screen position with Z set to zero
================
*/
zoeMath::vector3 Cursor::GetPos() const
{
    zoeMath::vector3 vecOut;
    vecOut.SetXYZ(GetX(), GetY(), 0.0f);
    return vecOut;
}

/*
================
Cursor::SetOffsetX

Sets the cursor's horizontal pivot offset and applies it to both screen entities
================
*/
void Cursor::SetOffsetX(const float offsetX)
{
    m_offsetX = offsetX;
    m_screenEntity_active.SetPivotPoint(m_offsetX, m_offsetY);
    m_screenEntity_disabled.SetPivotPoint(m_offsetX, m_offsetY);
}

/*
================
Cursor::SetOffsetY

Sets the cursor's vertical pivot offset and applies it to both screen entities
================
*/
void Cursor::SetOffsetY(const float offsetY)
{
    m_offsetY = offsetY;
    m_screenEntity_active.SetPivotPoint(m_offsetX, m_offsetY);
    m_screenEntity_disabled.SetPivotPoint(m_offsetX, m_offsetY);
}

/*
================
Cursor::SetScreenDimensions

Sets the screen width and height used to scale and clamp cursor movement
================
*/
void Cursor::SetScreenDimensions(const float width, const float height)
{
    m_screenWidth = width;
    m_screenHeight = height;
}

/*
================
Cursor::SetScreenZeroOffset
================
*/
void Cursor::SetScreenZeroOffset(const float offset)
{
    m_screenZeroOffset = offset;
}

/*
================
Cursor::SetMovementSpeed
================
*/
void Cursor::SetMovementSpeed(const float speed)
{
    m_movementSpeed = speed;
}

/*
================
Cursor::SetRotationSpeed
================
*/
void Cursor::SetRotationSpeed(const float rotationSpeed)
{
    m_rotationSpeed = rotationSpeed;
}

/*
================
Cursor::SetAutoPadMove
================
*/
void Cursor::SetAutoPadMove(bool auto_move)
{
    m_AutoPadMove = auto_move;
}

/*
================
Cursor::SetHidden

Sets the hidden flag and enables the pad pointer only when the cursor is shown
================
*/
void Cursor::SetHidden(const bool hidden)
{
    m_hidden = hidden;
    zoePad::Pad *pad = zoePad::PadManager::GetPad(m_PadNumber);
    if (pad != NULL)
    {
        pad->EnablePointer(!hidden);
    }
}

/*
================
Cursor::IsHidden
================
*/
const bool Cursor::IsHidden() const
{
    return m_hidden;
}

/*
================
Cursor::IsActive
================
*/
const bool Cursor::IsActive() const
{
    return m_active;
}

/*
================
Cursor::SetActive
================
*/
void Cursor::SetActive(const bool active)
{
    m_active = active;
}
