// SpriteMenuItem.cpp -- a menu item drawn as a textured 2D sprite with optional size override and tint

#include "game.h"

namespace Frontend
{
/*
================
SpriteMenuItem::SpriteMenuItem

Creates a sprite menu item with white normal and focus tints, unit scale, and the given texture handle
================
*/
SpriteMenuItem::SpriteMenuItem(unsigned int *tex)
    : m_texture(NULL),
      m_width(0.0f),
      m_height(0.0f),
      m_widthScale(1.0f),
      m_heightScale(1.0f),
      m_useTextureSize(false),
      m_normalCol(0xFFFFFFFF),
      m_focusCol(0xFFFFFFFF)
{
    Init();
    SetTexture(tex);
}

/*
================
SpriteMenuItem::~SpriteMenuItem

Resets the sprite state without freeing the texture
================
*/
SpriteMenuItem::~SpriteMenuItem()
{
    Init();
}

/*
================
SpriteMenuItem::Init

Clears the texture pointer and overridden size, returning to the texture's own dimensions
================
*/
void SpriteMenuItem::Init()
{
    m_texture = NULL;
    m_width = m_height = 0.0f;
    m_useTextureSize = true;
}

/*
================
SpriteMenuItem::Update

Does nothing because a static sprite item needs no per-frame update
================
*/
void SpriteMenuItem::Update(const float elapsed)
{
}

/*
================
SpriteMenuItem::Render

Draws the texture in the focus or normal colour, with the width and height of OverrideSize (0 without it)
scaled by the menu item's scale. The renderer's colour is as before afterwards.
================
*/
void SpriteMenuItem::Render() const
{
    float w = m_width * m_scale_x;
    float h = m_height * m_scale_y;
    float offset_w = (w - m_width) / 2.0f;
    float offset_h = (h - m_height) / 2.0f;
    float x = m_pos_x - offset_w;
    float y = m_pos_y - offset_h;
    if (HasTex())
    {
        zoeGlSetTexture(*m_texture);
        unsigned int prev = zoeGlGetColor();
        unsigned int col = Color();
        zoeGlColor(col);
        zoeGlDrawNonRotatableSpriteTL(x, y, 0.0f, w, h);
        zoeGlColor(prev);
    }
}

/*
================
SpriteMenuItem::GetHeight

Returns the sprite's scaled height in normalized screen units.
When using the texture's own size, converts texture pixels relative to a 448-pixel height.
================
*/
float SpriteMenuItem::GetHeight() const
{
    float h = m_height;
    bool fromTexture = m_useTextureSize && m_texture != NULL && *m_texture != 0;
    if (fromTexture)
    {
        h = (float) zoeGlGetTextureHeight(*m_texture) / 448.0f;
    }
    return h * m_heightScale;
}

/*
================
SpriteMenuItem::GetWidth

Returns the sprite's scaled width in normalized screen units.
When using the texture's own size, converts texture pixels relative to a 512-pixel width.
================
*/
float SpriteMenuItem::GetWidth() const
{
    float w = m_width;
    bool fromTexture = m_useTextureSize && m_texture != NULL && *m_texture != 0;
    if (fromTexture)
    {
        w = (float) zoeGlGetTextureWidth(*m_texture) / 512.0f;
    }
    return w * m_widthScale;
}

/*
================
SpriteMenuItem::SetScale

Sets the horizontal and vertical scale multipliers applied by GetWidth and GetHeight
================
*/
void SpriteMenuItem::SetScale(float w, float h)
{
    m_widthScale = w;
    m_heightScale = h;
}

/*
================
SpriteMenuItem::OverrideSize

Sets an explicit width and height for the sprite instead of deriving them from the texture
================
*/
void SpriteMenuItem::OverrideSize(float w, float h)
{
    m_width = w;
    m_height = h;
    m_useTextureSize = false;
}

/*
================
SpriteMenuItem::NoOverrideSize

Returns to deriving the sprite's width and height from its texture
================
*/
void SpriteMenuItem::NoOverrideSize()
{
    m_useTextureSize = true;
}

/*
================
SpriteMenuItem::HasTex

Returns true when a non-zero texture handle is bound to the sprite
================
*/
bool SpriteMenuItem::HasTex() const
{
    bool hasTex = m_texture != NULL && *m_texture != 0;
    return hasTex;
}
}
