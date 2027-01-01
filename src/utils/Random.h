// Random.h -- random number helpers

#include "game.h"

/*
================
ranUnit

Returns a random float between 0 and 1, inclusive
================
*/
inline float ranUnit()
{
    float ran = (float) rand() / (float) 0x7FFFFFFF;
    return ran;
}

/*
================
ranRange

Returns a random integer between min and max, inclusive
================
*/
inline int ranRange(int min, int max)
{
    return min + (int) (((float) (max - min) + 0.99f) * ranUnit());
}
