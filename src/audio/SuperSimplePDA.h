// SuperSimplePDA.h -- inline functions of a simple pitch detection algorithm

#include "game.h"

namespace Audio
{
/*
================
SuperSimplePDA::SetTargetFrequency
================
*/
inline void SuperSimplePDA::SetTargetFrequency(float target)
{
    m_target = target;
}
}
