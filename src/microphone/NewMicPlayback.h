// NewMicPlayback.h -- inline accessors of NewMicPlayback: playback flag, sample rate and volume

#include "game.h"

namespace Audio
{
/*
================
NewMicPlayback::GetPlayback

Returns whether microphone playback is enabled
================
*/
inline bool NewMicPlayback::GetPlayback() const
{
    return m_playback;
}

/*
================
NewMicPlayback::GetSampleRate
================
*/
inline unsigned int NewMicPlayback::GetSampleRate() const
{
    return m_sampleRate;
}

/*
================
NewMicPlayback::GetVolume
================
*/
inline float NewMicPlayback::GetVolume() const
{
    return m_volume;
}
}
