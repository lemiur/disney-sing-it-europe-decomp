// ZoeSoundEvent.h -- event banks, events and their players

#ifndef ENGINE_ZOESOUNDEVENT_H
#define ENGINE_ZOESOUNDEVENT_H

#include "types.h"
#include "fmod_event_calls.h"
#include "ZoeSoundPlayerInterface.h"
#include "ZoeSoundResourceInterface.h"

namespace ZoeSound
{

// An event bank loaded into FMOD's event system. The layout is taken from the code.
class SoundEventResource : public SoundResource
{
public:
    SoundEventResource(const char *pName, int resourceHandle);
    virtual bool Load();
    virtual bool Unload();

/*
================
SoundEventResource::GetResourceData
================
*/
    virtual const SoundResource *GetResourceData() const
    {
        return this;
    }

/*
================
SoundEventResource::GetState
================
*/
    virtual int GetState() const
    {
        return m_state;
    }

/*
================
SoundEventResource::GetResourceHandle
================
*/
    virtual int GetResourceHandle() const
    {
        return m_resourceHandle;
    }

/*
================
SoundEventResource::GetGroup
================
*/
    const FMOD_EVENTGROUP *GetGroup() const
    {
        return m_pGroup;
    }

/*
================
SoundEventResource::SetCallbackTarget
================
*/
    virtual void SetCallbackTarget(ZoeSoundCallback *pCallbackTarget)
    {
    }

private:
    FMOD_EVENTPROJECT *m_pProject;                  // our name
    FMOD_EVENTCATEGORY *m_pCategory;                // our name
    FMOD_EVENTGROUP *m_pGroup;                      // our name
    const char *m_pName;
    int m_state;
    int m_resourceHandle;                           // our name
};

// One event of a loaded bank. The layout is taken from the code.
class ZoeSoundEvent : public SoundEvent
{
public:
    ZoeSoundEvent();
    virtual void CreateSoundEvent(SoundResource *pResource, const char *pEventName, const char *pEventGroupName);
    virtual short Cue(SoundPlayer *pPlayer);
    virtual void UnCue(SoundPlayer *pPlayer, short handle);

/*
================
ZoeSoundEvent::GetResource
================
*/
    virtual SoundResource *GetResource() const
    {
        return m_pSoundResource;
    }

/*
================
ZoeSoundEvent::GetEventName
================
*/
    virtual const char *GetEventName() const
    {
        return m_pEventName;
    }

/*
================
ZoeSoundEvent::GetEventGroupName
================
*/
    virtual const char *GetEventGroupName() const
    {
        return m_pEventGroupName;
    }

    virtual void *GetEvent();

private:
    SoundResource *m_pSoundResource;
    const char *m_pEventName;
    const char *m_pEventGroupName;                  // our name
    FMOD_EVENTGROUP *m_pEventGroup;
    FMOD_EVENT *m_pEvent;
    int m_unknown18;                                // our name
};

class PlaybackState;

// Plays a ZoeSoundEvent. The layout is taken from the code.
class ZoeSoundCue : public SoundPlayer
{
public:
    ZoeSoundCue();
    virtual ~ZoeSoundCue();
    virtual short Cue(SoundEvent *pParent);
    virtual void UnCue(short handle);
    virtual void Update(short handle);
    virtual void Play(short handle);
    virtual void Pause(short handle);
    virtual void Restart(short handle);
    virtual void Stop(short handle, SoundStopType stopType);

/*
================
ZoeSoundCue::GetHandle
================
*/
    virtual short GetHandle() const
    {
        return m_handle;
    }

/*
================
ZoeSoundCue::GetSoundPlayer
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
ZoeSoundCue::GetVolume
================
*/
    virtual float GetVolume(short handle) const
    {
        return m_volume;
    }

    virtual void ChangeState(PlaybackState *pState);

private:
    PlaybackState *m_pState;
    SoundEvent *m_pParent;                          // our name
    FMOD_EVENT *m_pEvent;
    float m_volume;                                 // our name
    short m_handle;
};

}

#endif
