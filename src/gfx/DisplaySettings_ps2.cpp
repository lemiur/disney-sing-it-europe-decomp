// DisplaySettings_ps2.cpp -- PS2 display settings: widescreen projection, interlace, and TV standard

#include "game.h"

bool g_wideScreen = false;

/*
================
SetWideScreen

Switches the orthographic projection between 16:9 widescreen and 4:3.
Widescreen shows the full virtual screen, while 4:3 crops the left and right edges. The caller's matrix mode is restored.
================
*/
void SetWideScreen(bool wide)
{
    g_wideScreen = wide;
    int prev = zoeGlGetMatrixMode();
    zoeGlMatrixMode(1); // projection matrix
    zoeGlLoadIdentity();
    if (g_wideScreen)
    {
        zoeGlOrtho(0.0f, g_kGameWidth, g_kGameHeight, 0.0f, 1.0f, -1.0f);
        zoePrintf("Changed to Widescreen (16:9)\n");
    }
    else
    {
        zoeGlOrtho(g_kCutOffX, g_kGameWidth - g_kCutOffX, g_kGameHeight, 0.0f, 1.0f, -1.0f);
        zoePrintf("Changed to Letter Box (4:3)\n");
    }
    zoeGlMatrixMode(prev);
    zoeGlUpdateMatrix();
}

/*
================
IsWidescreenDisplay
================
*/
bool IsWidescreenDisplay()
{
    return g_wideScreen;
}

/*
================
IsInterlacedDisplay

Reports an interlaced display regardless of the selected TV standard
================
*/
bool IsInterlacedDisplay()
{
    return true;
}

/*
================
GetTVDisplayType

Returns the TV video standard, SING_DISPLAY_NTSC or SING_DISPLAY_PAL
================
*/
int GetTVDisplayType()
{
    return g_TVDisplayMode;
}
