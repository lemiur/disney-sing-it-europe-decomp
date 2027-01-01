// SoundInterface.h -- inline accessors for sound playback events and the sound interface

#include "game.h"

namespace Audio
{
/*
================
PlaybackEvent::GetCue
================
*/
inline ZoeSound::ZoeSoundCue *PlaybackEvent::GetCue() const
{
    return m_pCue;
}

/*
================
PlaybackEvent::GetPlaybackHandle
================
*/
inline short PlaybackEvent::GetPlaybackHandle() const
{
    return m_handle;
}

/*
================
SoundInterface::GetSoundUpdateRate
================
*/
inline unsigned int SoundInterface::GetSoundUpdateRate() const
{
    return m_frameRate;
}
}
