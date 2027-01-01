// Utils.h -- screen coordinate helpers for the Academy

#include "game.h"

/*
================
xPos

Converts a relative horizontal position to game-space X coordinates
================
*/
inline float xPos(float xRelPos)
{
    return xRelPos * g_kGameWidth;
}

/*
================
yPos

Converts a relative vertical position to game-space Y coordinates
================
*/
inline float yPos(float yRelPos)
{
    return yRelPos * g_kGameHeight;
}
