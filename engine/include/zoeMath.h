// zoeMath.h -- inline functions of the engine's math library

#ifndef ENGINE_ZOEMATH_H
#define ENGINE_ZOEMATH_H

#include "game.h"
#include "zoeMath_ps2_c.h"

namespace zoeMath
{

/*
================
vector3::vector3
================
*/
inline vector3::vector3(float x, float y, float z)
{
    SetXYZ(x, y, z);
}

/*
================
AABBox::AABBox
================
*/
inline AABBox::AABBox()
{
}

/*
================
Max
================
*/
template <class T> inline T Max(T a, T b)
{
    return b > a ? b : a;
}

/*
================
Min
================
*/
template <class T> inline T Min(T a, T b)
{
    return b < a ? b : a;
}

/*
================
Abs
================
*/
template <class T> inline T Abs(T x)
{
    return x < 0.0f ? -x : x;
}

/*
================
Clamp

Moves x into the range from low to high
================
*/
template <class T> inline void Clamp(T &x, T low, T high)
{
    if (x < low)
    {
        x = low;
    }
    else if (x > high)
    {
        x = high;
    }
}

}

#endif
