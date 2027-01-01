// ZoeSoundPlayerCue.h -- the player of a stream

#ifndef ZOESOUNDPLAYERCUE_H
#define ZOESOUNDPLAYERCUE_H

#include "types.h"
#include "fmod_event_calls.h"
#include "ZoeSoundPlayerInterface.h"

namespace ZoeSound
{

class PlaybackState;

// Plays a PlayerEvent. The layout is taken from the code.
class PlayerCue : public SoundPlayer
{
public:
    PlayerCue();
    virtual ~PlayerCue();
    virtual short Cue(SoundEvent *pParent);
    virtual void UnCue(short handle);
    virtual void Update(short handle);
    virtual void Play(short handle);
    virtual void Pause(short handle);
    virtual void Restart(short handle);
    virtual void Stop(short handle, SoundStopType stopType);

/*
================
PlayerCue::GetHandle
================
*/
    virtual short GetHandle() const
    {
        return m_handle;
    }

/*
================
PlayerCue::GetSoundPlayer
================
*/
    virtual void *GetSoundPlayer(short handle) const
    {
        return NULL;
    }

    virtual int GetState(short handle) const;
    virtual void SetVolume(short handle, float vol);

/*
================
PlayerCue::GetVolume
================
*/
    virtual float GetVolume(short handle) const
    {
        return m_volume;
    }

    virtual void ChangeState(PlaybackState *pState);
    virtual void Lock(void **pData, unsigned int *pLength);
    virtual void Unlock(void *pData, unsigned int length);

private:
    PlaybackState *m_pState;
    SoundEvent *m_pParent;                          // our name
    FMOD_SOUND *m_pSound;
    FMOD_CHANNEL *m_pChannel;                       // our name
    FMOD_SYSTEM *m_pSystem;
    float m_volume;                                 // our name
    short m_handle;
};

}

#endif
