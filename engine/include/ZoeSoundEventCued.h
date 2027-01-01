// ZoeSoundEventCued.h -- the cued state of a player

#ifndef ZOESOUNDEVENTCUED_H
#define ZOESOUNDEVENTCUED_H

#include "types.h"
#include "Singleton.h"
#include "ZoeSoundStateInterface.h"

namespace ZoeSound
{

class ZoeSoundEventCued : public StaticSingleton<ZoeSoundEventCued>, public PlaybackState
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
ZoeSoundEventCued::GetState
================
*/
    virtual int GetState() const
    {
        return kPlaybackCued;
    }
};

}

#endif
