// TheBug.h -- inline position helper for the song overlay

#include "game.h"

namespace SongRenderer
{
/*
================
TheBug::pos::Set

Sets a 2D position for the song overlay
================
*/
inline void TheBug::pos::Set(float ix, float iy)
{
    x = ix;
    y = iy;
}
}
