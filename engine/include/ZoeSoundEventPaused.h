// ZoeSoundEventPaused.h -- the paused state of a player

#ifndef ZOESOUNDEVENTPAUSED_H
#define ZOESOUNDEVENTPAUSED_H

#include "types.h"
#include "Singleton.h"
#include "ZoeSoundStateInterface.h"

namespace ZoeSound
{

class ZoeSoundEventPaused : public StaticSingleton<ZoeSoundEventPaused>, public PlaybackState
{
public:
    virtual void Cue(SoundPlayer *pPlayer);
    virtual void Play(SoundPlayer *pPlayer);
    virtual void Pause(SoundPlayer *pPlayer);
    virtual void Restart(SoundPlayer *pPlayer);
    virtual void Stop(SoundPlayer *pPlayer);
    virtual void UnCue(SoundPlayer *pPlayer);

/*
================
ZoeSoundEventPaused::GetState
================
*/
    virtual int GetState() const
    {
        return kPlaybackPaused;
    }
};

}

#endif
