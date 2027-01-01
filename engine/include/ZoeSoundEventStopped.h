// ZoeSoundEventStopped.h -- the stopped state of a player

#ifndef ZOESOUNDEVENTSTOPPED_H
#define ZOESOUNDEVENTSTOPPED_H

#include "types.h"
#include "Singleton.h"
#include "ZoeSoundStateInterface.h"

namespace ZoeSound
{

class ZoeSoundEventStopped : public StaticSingleton<ZoeSoundEventStopped>, public PlaybackState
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
ZoeSoundEventStopped::GetState
================
*/
    virtual int GetState() const
    {
        return kPlaybackStopped;
    }
};

}

#endif
