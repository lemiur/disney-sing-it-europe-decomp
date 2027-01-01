// Video.h -- inline playback state queries for Video and base destructor for VideoSystem

#include "game.h"

/*
================
Video::IsPlaying
================
*/
inline bool Video::IsPlaying() const
{
    return m_playing;
}

/*
================
Video::IsFinishedPlaying
================
*/
inline bool Video::IsFinishedPlaying() const
{
    return m_finishedPlaying;
}

/*
================
VideoSystem::~VideoSystem
================
*/
inline VideoSystem::~VideoSystem()
{
}
