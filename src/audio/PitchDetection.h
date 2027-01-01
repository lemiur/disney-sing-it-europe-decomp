// PitchDetection.h -- inline accessors for the pitch detected from a player's microphone

#include "game.h"

/*
================
PitchDetection::GetCurrentFrequency

Returns the fundamental frequency in Hz reported by the pitch detector
================
*/
inline float PitchDetection::GetCurrentFrequency() const
{
    return m_fundamentalFrequency;
}
