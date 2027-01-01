// ZoeSoundEvent.cpp -- event banks, their events and the players of those

#include "types.h"
#include "base.h"
#include "ZoeSoundConstants.h"
#include "fmod/ZoeSoundFmodConstants.h"
#include "library.h"
#include "fmod_event_calls.h"
#include "fmod_errors.h"
#include "fmod/ps2/ZoeSoundSystem.h"
#include "fmod/ZoeSoundEvent.h"
#include "fmod/ZoeSoundErrors.h"
#include "ZoeSoundAllocator.h"
#include "ZoeSoundEventCued.h"

namespace ZoeSound
{
// our name for the number of the mode that an event is asked for with
enum { kEventMode = 2 };

/*
================
SoundEventResource::SoundEventResource

Remembers the bank's file name; nothing is loaded yet
================
*/
SoundEventResource::SoundEventResource(const char *pName, int resourceHandle)
    : m_pProject(NULL), m_pCategory(NULL), m_pGroup(NULL), m_pName(pName), m_state(ResourceStateUnloaded), m_resourceHandle(resourceHandle)
{
    ASSERT(28, m_pName);
}

/*
================
SoundEventResource::Load

Loads the bank, its category and the sample data of its first group
================
*/
bool SoundEventResource::Load()
{
    ASSERT(34, m_state == ResourceStateUnloaded);
    bool loaded = false;                            // our name
    FMOD_EVENTSYSTEM *pEventSystem;                 // our name
    FMOD_SYSTEM *pSystem;                           // our name
    pEventSystem = static_cast<FMOD_EVENTSYSTEM *>(StaticSingleton<ZoeSoundSystem>::Instance().GetEventSystem());
    pSystem = static_cast<FMOD_SYSTEM *>(StaticSingleton<ZoeSoundSystem>::Instance().GetSystem());
    ASSERT(39, pEventSystem);
    ASSERT(40, pSystem);
    char fileName[kStringMax];                             // our name
    sprintf(fileName, "%s%s", m_pName, kFmodEventFileSuffix);
    FMOD_RESULT result = FMOD_EventSystem_Load(pEventSystem, fileName, NULL, &m_pProject);
    ZOE_ERRCHECK(46, result);
    if (result == FMOD_OK)
    {
        char categoryName[kStringMax];                     // our name
        const char *pSlash;                         // our name
        pSlash = strrchr(m_pName, '/');
        if (pSlash)
        {
            sprintf(categoryName, ++pSlash);
        }
        else
        {
            pSlash = strrchr(m_pName, '\\');
            if (pSlash)
            {
                sprintf(categoryName, ++pSlash);
            }
            else
            {
                sprintf(categoryName, m_pName);
            }
        }
        result = FMOD_EventSystem_GetCategory(pEventSystem, categoryName, &m_pCategory);
        ZOE_ERRCHECK(64, result);
        result = FMOD_EventProject_GetGroupByIndex(m_pProject, 0, 1, &m_pGroup);
        ZOE_ERRCHECK(67, result);
        result = FMOD_EventGroup_LoadEventData(m_pGroup, FMOD_EVENT_RESOURCE_STREAMS_AND_SAMPLES, FMOD_EVENT_DEFAULT);
        ZOE_ERRCHECK(70, result);
        loaded = true;
        m_state = ResourceStateLoaded;
    }
    return loaded;
}

/*
================
SoundEventResource::Unload

Releases the project and unloads the event system
================
*/
bool SoundEventResource::Unload()
{
    ASSERT(83, m_state == ResourceStateLoaded);
    FMOD_EVENTSYSTEM *pEventSystem;                 // our name
    pEventSystem = static_cast<FMOD_EVENTSYSTEM *>(StaticSingleton<ZoeSoundSystem>::Instance().GetEventSystem());
    FMOD_EventProject_Release(m_pProject);
    FMOD_EventSystem_Unload(pEventSystem);
    m_pProject = NULL;
    m_pCategory = NULL;
    m_pGroup = NULL;
    m_state = ResourceStateUnloaded;
    return true;
}

/*
================
ZoeSoundEvent::ZoeSoundEvent
================
*/
ZoeSoundEvent::ZoeSoundEvent()
    : m_pSoundResource(NULL), m_pEventName(NULL), m_pEventGroupName(NULL), m_pEventGroup(NULL), m_pEvent(NULL), m_unknown18(0)
{
}

/*
================
ZoeSoundEvent::CreateSoundEvent

Names the event of a loaded bank; the group may be NULL
================
*/
void ZoeSoundEvent::CreateSoundEvent(SoundResource *pResource, const char *pEventName, const char *pEventGroupName)
{
    ASSERT(109, pResource);
    ASSERT(110, pEventName);
    m_pSoundResource = pResource;
    ASSERT(114, m_pSoundResource->GetState() == ResourceStateLoaded);
    m_pEventName = pEventName;
    m_pEventGroupName = pEventGroupName;
}

/*
================
ZoeSoundEvent::Cue

Gets the FMOD event and lets the player cue it; -1 when there is none
================
*/
short ZoeSoundEvent::Cue(SoundPlayer *pPlayer)
{
    ASSERT(121, pPlayer);
    short handle = -1;                              // our name
    const SoundEventResource *pInfo = static_cast<const SoundEventResource *>(m_pSoundResource->GetResourceData());
    ASSERT(125, pInfo);
    m_pEventGroup = const_cast<FMOD_EVENTGROUP *>(pInfo->GetGroup());
    ASSERT(127, m_pEventGroup);
    FMOD_RESULT result;                             // our name
    FMOD_EVENTGROUP *pEventGroup = NULL;            // our name
    if (m_pEventGroupName)
    {
        result = FMOD_EventGroup_GetGroup(m_pEventGroup, m_pEventGroupName, 1, &pEventGroup);
        ZOE_ERRCHECK(133, result);
        m_pEventGroup = pEventGroup;
    }
    GetEvent();
    if (m_pEvent)
    {
        handle = pPlayer->Cue(this);
    }
    return handle;
}

/*
================
ZoeSoundEvent::UnCue

Takes the cue back and frees what it held
================
*/
void ZoeSoundEvent::UnCue(SoundPlayer *pPlayer, short handle)
{
    ASSERT(147, pPlayer);
    if (handle >= 0)
    {
        pPlayer->UnCue(handle);
    }
}

/*
================
ZoeSoundEvent::GetEvent

Asks FMOD for the event; NULL when it has none
================
*/
void *ZoeSoundEvent::GetEvent()
{
    ASSERT(155, m_pEventGroup);
    ASSERT(156, m_pEventName);
    FMOD_RESULT result = FMOD_EventGroup_GetEvent(m_pEventGroup, m_pEventName, kEventMode, &m_pEvent);
    if (result)
    {
        m_pEvent = NULL;
        const char *pError = FMOD_ErrorString(result);  // our name
    }
    return m_pEvent;
}

/*
================
ZoeSoundCue::ZoeSoundCue
================
*/
ZoeSoundCue::ZoeSoundCue()
    : m_pState(NULL), m_pParent(NULL), m_pEvent(NULL), m_volume(0.0f), m_handle(-1)
{
}

/*
================
ZoeSoundCue::~ZoeSoundCue

Stops a paused event and frees the handle
================
*/
ZoeSoundCue::~ZoeSoundCue()
{
    if (m_pState)
    {
        // BUG: asks for the paused state twice, so an event that still plays isn't stopped; one was probably meant to be the playing state.
        if (m_pState->GetState() == kPlaybackPaused || m_pState->GetState() == kPlaybackPaused)
        {
            FMOD_RESULT result = FMOD_Event_Stop(m_pEvent, true);
            ZOE_ERRCHECK(187, result);
        }
        if (m_pState->GetState() != kPlaybackUnCued)
        {
            StaticSingleton<ZoeSoundAllocator>::Instance().UnAllocate(m_handle, this);
        }
    }
}

/*
================
ZoeSoundCue::Cue

Takes an event, gets a handle and enters the cued state
================
*/
short ZoeSoundCue::Cue(SoundEvent *pParent)
{
    ASSERT(197, pParent);
    ASSERT(198, !m_pState);
    ASSERT(199, !m_pEvent);
    m_pParent = pParent;
    m_pEvent = NULL;
    m_pState = &StaticSingleton<ZoeSoundEventCued>::Instance();
    m_handle = StaticSingleton<ZoeSoundAllocator>::Instance().Allocate(this);
    m_pState->Cue(this);
    return m_handle;
}

/*
================
ZoeSoundCue::UnCue

Takes the cue back and frees what it held
================
*/
void ZoeSoundCue::UnCue(short handle)
{
    ASSERT(211, handle == m_handle);
    if (m_handle != -1)
    {
        StaticSingleton<ZoeSoundAllocator>::Instance().UnAllocate(m_handle, this);
    }
    m_pEvent = NULL;
    if (m_pState)
    {
        m_pState->UnCue(this);
    }
}

/*
================
ZoeSoundCue::Update

Reports the stop of an event that has run out
================
*/
void ZoeSoundCue::Update(short handle)
{
    if (m_pEvent)
    {
        ASSERT(223, m_pState);
        ASSERT(224, handle == m_handle);
        int state = m_pState->GetState();           // our name
        if (state == kPlaybackPlaying || state == kPlaybackPaused)
        {
            unsigned int eventState;                // our name
            FMOD_RESULT result = FMOD_Event_GetState(m_pEvent, &eventState);
            ZOE_ERRCHECK(231, result);
            unsigned int playing = FMOD_EVENT_STATE_PLAYING;  // our name
            unsigned int channelsActive = FMOD_EVENT_STATE_CHANNELSACTIVE;  // our name
            unsigned int both = playing | channelsActive;  // our name
            if (eventState != playing && eventState != channelsActive && eventState != both)
            {
                m_pState->Stop(this);
            }
        }
    }
}

/*
================
ZoeSoundCue::Play

Starts the event
================
*/
void ZoeSoundCue::Play(short handle)
{
    m_pEvent = static_cast<FMOD_EVENT *>(m_pParent->GetEvent());
    if (m_pEvent)
    {
        ASSERT(247, handle == m_handle);
        FMOD_RESULT result = FMOD_Event_Start(m_pEvent);
        ZOE_ERRCHECK(250, result);
        m_pState->Play(this);
    }
}

/*
================
ZoeSoundCue::Pause

Pauses what is playing
================
*/
void ZoeSoundCue::Pause(short handle)
{
    if (m_pEvent)
    {
        ASSERT(259, m_pState);
        if (m_pState->GetState() == kPlaybackPlaying)
        {
            ASSERT(262, handle == m_handle);
            FMOD_RESULT result = FMOD_Event_SetPaused(m_pEvent, 1);
            ZOE_ERRCHECK(264, result);
            m_pState->Pause(this);
        }
    }
}

/*
================
ZoeSoundCue::Restart

Goes on after a pause
================
*/
void ZoeSoundCue::Restart(short handle)
{
    if (m_pEvent)
    {
        ASSERT(274, m_pState);
        if (m_pState->GetState() == kPlaybackPaused)
        {
            ASSERT(277, handle == m_handle);
            FMOD_RESULT result = FMOD_Event_SetPaused(m_pEvent, 0);
            ZOE_ERRCHECK(279, result);
            m_pState->Restart(this);
        }
    }
}

/*
================
ZoeSoundCue::Stop

Stops what is playing or paused
================
*/
void ZoeSoundCue::Stop(short handle, SoundStopType stopType)
{
    if (m_pEvent)
    {
        ASSERT(289, m_pState);
        int state = m_pState->GetState();           // our name
        if (state == kPlaybackPaused || state == kPlaybackPlaying)
        {
            ASSERT(293, handle == m_handle);
            // BUG: always true; && was meant, as in ZoeSoundAllocator::Stop.
            ASSERT(294, ( stopType > SoundStopInvalid ) || ( stopType < SoundStopMax ));
            bool immediate = false;                 // our name
            if (stopType == SoundStopImmediate)
            {
                immediate = true;
            }
            FMOD_RESULT result = FMOD_Event_Stop(m_pEvent, immediate);
            ZOE_ERRCHECK(300, result);
            m_pState->Stop(this);
        }
    }
}

/*
================
ZoeSoundCue::SetVolume

Sets the volume, from 0 to 1
================
*/
void ZoeSoundCue::SetVolume(short handle, float vol)
{
    ASSERT(309, ( vol >= 0.0f ) && ( vol <= 1.0f ));
    if (m_pEvent)
    {
        ASSERT(312, handle == m_handle);
        FMOD_RESULT result = FMOD_Event_SetVolume(m_pEvent, vol);
        ZOE_ERRCHECK(315, result);
        m_volume = vol;
    }
}

/*
================
ZoeSoundCue::GetState

The state of playback of this handle
================
*/
int ZoeSoundCue::GetState(short handle) const
{
    ASSERT(322, m_pState);
    ASSERT(323, handle == m_handle);
    return m_pState->GetState();
}

/*
================
ZoeSoundCue::ChangeState

Called by the states themselves
================
*/
void ZoeSoundCue::ChangeState(PlaybackState *pState)
{
    ASSERT(330, pState);
    m_pState = pState;
}
}
