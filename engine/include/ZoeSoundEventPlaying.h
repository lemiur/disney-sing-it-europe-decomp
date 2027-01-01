// ZoeSoundEventPlaying.h -- the playing state of a player

#ifndef ZOESOUNDEVENTPLAYING_H
#define ZOESOUNDEVENTPLAYING_H

#include "types.h"
#include "Singleton.h"
#include "ZoeSoundStateInterface.h"

namespace ZoeSound
{

class ZoeSoundEventPlaying : public StaticSingleton<ZoeSoundEventPlaying>, public PlaybackState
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
ZoeSoundEventPlaying::GetState
================
*/
    virtual int GetState() const
    {
        return kPlaybackPlaying;
    }
};

}

#endif
