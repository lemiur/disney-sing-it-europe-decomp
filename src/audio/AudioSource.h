// AudioSource.h -- audio sources and filters, including automatic gain control

#include "game.h"

namespace Audio
{
/*
================
AutoGainSource::GetPostGainLoudness
================
*/
inline float AutoGainSource::GetPostGainLoudness() const
{
    return m_loudness;
}
}
