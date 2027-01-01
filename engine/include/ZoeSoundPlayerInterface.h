// ZoeSoundPlayerInterface.h -- what can be cued and what plays it

#ifndef ZOESOUNDPLAYERINTERFACE_H
#define ZOESOUNDPLAYERINTERFACE_H

#include "types.h"

namespace ZoeSound
{

class PlaybackState;
class SoundPlayer;
class SoundResource;

// The layout of these classes is taken from the code.
class SoundEvent
{
public:
/*
================
SoundEvent::~SoundEvent
================
*/
    virtual ~SoundEvent() {}
    virtual void CreateSoundEvent(SoundResource *pResource, const char *pEventName, const char *pEventGroupName) = 0;
    virtual short Cue(SoundPlayer *pPlayer) = 0;
    virtual void UnCue(SoundPlayer *pPlayer, short handle) = 0;
    virtual SoundResource *GetResource() const = 0;
    virtual const char *GetEventName() const = 0;
    virtual const char *GetEventGroupName() const = 0;
    virtual void *GetEvent() = 0;
};

class SoundPlayer
{
public:
/*
================
SoundPlayer::~SoundPlayer
================
*/
    virtual ~SoundPlayer() {}
    virtual short Cue(SoundEvent *pParent) = 0;
    virtual void UnCue(short handle) = 0;
    virtual void Update(short handle) = 0;
    virtual void Play(short handle) = 0;
    virtual void Pause(short handle) = 0;
    virtual void Restart(short handle) = 0;
    virtual void Stop(short handle, SoundStopType stopType) = 0;
    virtual short GetHandle() const = 0;
    virtual void *GetSoundPlayer(short handle) const = 0;
    virtual int GetState(short handle) const = 0;
    virtual void SetVolume(short handle, float vol) = 0;
    virtual float GetVolume(short handle) const = 0;
    virtual void ChangeState(PlaybackState *pState) = 0;
};

}

#endif
