// Utils.cpp -- drawing helper for Academy info boxes

#include "game.h"

static unsigned int RED = Frontend::RED_MASK | Frontend::ALPHA_MASK;

/*
================
DrawInfo

Draws a bordered info box from (x0, y0) to (x1, y1) with fgColor as the 2-pixel border and bgColor as the fill.
Centers black text at size 40. The caller must supply at most 127 bytes before the terminator.
================
*/
void DrawInfo(float x0, float y0, float x1, float y1, const char *text, unsigned int fgColor, unsigned int bgColor)
{
    const float gap = 2.0f;

    zoeGlColor(fgColor);
    zoeGlDrawQuadTL(x0, y0, 0.0f, x1 - x0, y1 - y0);

    zoeGlColor(bgColor);
    zoeGlDrawQuadTL(x0 + gap, y0 + gap, 0.0f, x1 - x0 - 2.0f * gap, y1 - y0 - 2.0f * gap);

    zoeFont::Font f;
    char buf[128];
    sprintf(buf, "%s", text);

    f.SetSize(40.0f);
    f.SetColor(0x000000FF); // black (RGBA)

    zoeFont::PrintText(x0, y0, 0.0f, x1 - x0, y1 - y0, buf, &f, zoeFont::CENTER_X_ALIGN | zoeFont::CENTER_Y_ALIGN);
}
