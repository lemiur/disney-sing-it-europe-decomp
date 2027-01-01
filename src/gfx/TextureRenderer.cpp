// TextureRenderer.cpp -- renders a tinted texture sprite with position, size and pivot rotation

#include "game.h"

/*
================
TextureRenderer::TextureRenderer

Stores the texture handle and sets the default tint colour to opaque white
================
*/
TextureRenderer::TextureRenderer(unsigned int texture)
    : m_texture(texture), m_colour(0xFFFFFFFF)
{
}

/*
================
TextureRenderer::~TextureRenderer
================
*/
TextureRenderer::~TextureRenderer()
{
}

/*
================
TextureRenderer::Render

Draws the tinted texture as a sprite of size w by h at (x, y, z), rotated around the pivot point by orientation.
Places the sprite centred on the position when centred is true, or anchored at its top-left corner otherwise, and restores the previous matrix state.
================
*/
void TextureRenderer::Render(const float x, const float y, const float z, const float w, const float h, const float orientation, const bool centred) const
{
    zoeGlColor(m_colour);
    zoeGlSetTexture(m_texture);
    int prev = zoeGlGetMatrixMode();
    zoeGlMatrixMode(3);
    zoeGlPushMatrix();
    zoeGlLoadIdentity();
    zoeGlTranslate(x, y, z);
    zoeGlTranslate(GetPivotX(), GetPivotY(), 0.0f);
    zoeGlRotateZ(orientation);
    zoeGlTranslate(-GetPivotX(), -GetPivotY(), 0.0f);
    zoeGlUpdateMatrix();
    if (centred)
    {
        zoeGlDrawSpriteC(0.0f, 0.0f, 0.0f, w, h);
    }
    else
    {
        zoeGlDrawSpriteTL(0.0f, 0.0f, 0.0f, w, h);
    }
    zoeGlPopMatrix();
    zoeGlMatrixMode(prev);
    zoeGlUpdateMatrix();
}
