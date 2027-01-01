// ZoeSoundEventUnCued.h -- the uncued state of a player

#ifndef ZOESOUNDEVENTUNCUED_H
#define ZOESOUNDEVENTUNCUED_H

#include "types.h"
#include "Singleton.h"
#include "ZoeSoundStateInterface.h"

namespace ZoeSound
{

class ZoeSoundEventUnCued : public StaticSingleton<ZoeSoundEventUnCued>, public PlaybackState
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
ZoeSoundEventUnCued::GetState
================
*/
    virtual int GetState() const
    {
        return kPlaybackUnCued;
    }
};

}

#endif
