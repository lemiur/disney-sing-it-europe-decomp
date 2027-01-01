// ZoeSoundPlayer.h -- the event of a stream

#ifndef ENGINE_ZOESOUNDPLAYER_H
#define ENGINE_ZOESOUNDPLAYER_H

#include "types.h"
#include "fmod_event_calls.h"
#include "ZoeSoundPlayerInterface.h"

namespace ZoeSound
{

class PlayerCallbacks;

// A stream of a PlayerResource. The layout is taken from the code.
class PlayerEvent : public SoundEvent
{
public:
    PlayerEvent();
    virtual ~PlayerEvent();
    virtual void CreateSoundEvent(SoundResource *pResource, const char *pEventName, const char *pEventGroupName);
    virtual short Cue(SoundPlayer *pPlayer);
    virtual void UnCue(SoundPlayer *pPlayer, short handle);

/*
================
PlayerEvent::GetResource
================
*/
    virtual SoundResource *GetResource() const
    {
        return m_pSoundResource;
    }

/*
================
PlayerEvent::GetEventName
================
*/
    virtual const char *GetEventName() const
    {
        return m_pEventName;
    }

/*
================
PlayerEvent::GetEventGroupName
================
*/
    virtual const char *GetEventGroupName() const
    {
        return m_pEventGroupName;
    }

/*
================
PlayerEvent::GetEvent
================
*/
    virtual void *GetEvent()
    {
        return m_pSound;
    }

private:
    SoundResource *m_pSoundResource;
    const char *m_pEventName;
    const char *m_pEventGroupName;                  // our name
    FMOD_SOUND *m_pSound;                           // our name
    PlayerCallbacks *m_pPlayerCallbacks;            // our name
    int m_unknown18;                                // our name
};

}

#endif
