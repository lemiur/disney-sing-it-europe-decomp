// ProgressBarWidget.cpp -- horizontal progress bar drawn from a two-part texture

#include "game.h"
#include "zoeMath.h"

/*
================
ProgressBarWidget::ProgressBarWidget

Loads the bar's texture from the given file path
================
*/
ProgressBarWidget::ProgressBarWidget(const char *const barTextureTpl)
    : m_ProgressTexture(LoadTexture(barTextureTpl))
{
}

/*
================
ProgressBarWidget::~ProgressBarWidget

Releases the bar's texture
================
*/
ProgressBarWidget::~ProgressBarWidget()
{
    zoeGlDeleteTextureRef(m_ProgressTexture);
}

/*
================
ProgressBarWidget::Render

Draws the progress bar at the given position and size, clamping value to the range 0 to 1.
The texture's lower half is the filled part and its upper half is the unfilled part.
================
*/
void ProgressBarWidget::Render(const float value, const float x, const float y, const float width, const float height) const
{
    float valueClamped = value;
    zoeMath::Clamp(valueClamped, 0.0f, 1.0f);
    float successBarWidth = width * valueClamped;

    zoeGlSetTexture(m_ProgressTexture);

    zoeGlDrawNonRotatableSpriteTLUV(x, y, 0.0f, successBarWidth, height, 0.0f, 0.5f, valueClamped, 1.0f);

    zoeGlDrawNonRotatableSpriteTLUV(x + successBarWidth, y, 0.0f, width - successBarWidth, height, valueClamped, 0.0f, 1.0f, 0.5f);
}
