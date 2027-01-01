// ZoeSoundPlayerCue.cpp -- the player of a stream

#include "types.h"
#include "base.h"
#include "ZoeSoundConstants.h"
#include "fmod_event_calls.h"
#include "fmod/ps2/ZoeSoundSystem.h"
#include "fmod/ZoeSoundPlayerCue.h"
#include "fmod/ZoeSoundErrors.h"
#include "ZoeSoundAllocator.h"
#include "ZoeSoundEventCued.h"

namespace ZoeSound
{

/*
================
PlayerCue::PlayerCue
================
*/
PlayerCue::PlayerCue()
    : m_pState(NULL), m_pParent(NULL), m_pSound(NULL), m_pChannel(NULL), m_pSystem(NULL), m_volume(0.0f), m_handle(-1)
{
}

/*
================
PlayerCue::~PlayerCue

Releases the sound and frees the handle
================
*/
PlayerCue::~PlayerCue()
{
    if (m_pState)
    {
        ASSERT(30, m_pSound);
        FMOD_RESULT result = FMOD_OK;
        // BUG: asks for the paused state twice, so a channel that still plays isn't stopped first; one was probably meant to be the playing state.
        if (m_pState->GetState() == kPlaybackPaused || m_pState->GetState() == kPlaybackPaused)
        {
            if (m_pChannel)
            {
                result = FMOD_Channel_Stop(m_pChannel);
                ZOE_ERRCHECK(37, result);
            }
        }
        result = FMOD_Sound_Release(m_pSound);
        ZOE_ERRCHECK(41, result);
        if (m_pState->GetState() != kPlaybackUnCued)
        {
            StaticSingleton<ZoeSoundAllocator>::Instance().UnAllocate(m_handle, this);
        }
    }
}

/*
================
PlayerCue::Cue

Takes an event, gets a handle and enters the cued state
================
*/
short PlayerCue::Cue(SoundEvent *pParent)
{
    ASSERT(50, pParent);
    ASSERT(51, !m_pState);
    ASSERT(52, !m_pSound);
    m_pParent = pParent;
    m_pSound = static_cast<FMOD_SOUND *>(pParent->GetEvent());
    ASSERT(56, m_pSound);
    m_pState = &StaticSingleton<ZoeSoundEventCued>::Instance();
    m_pSystem = static_cast<FMOD_SYSTEM *>(StaticSingleton<ZoeSoundSystem>::Instance().GetSystem());
    ASSERT(59, m_pSystem);
    m_handle = StaticSingleton<ZoeSoundAllocator>::Instance().Allocate(this);
    m_pState->Cue(this);
    return m_handle;
}

/*
================
PlayerCue::UnCue

Takes the cue back and frees what it held
================
*/
void PlayerCue::UnCue(short handle)
{
    ASSERT(67, handle == m_handle);
    if (m_handle != -1)
    {
        StaticSingleton<ZoeSoundAllocator>::Instance().UnAllocate(m_handle, this);
    }
    m_pChannel = NULL;
    if (m_pState)
    {
        m_pState->UnCue(this);
    }
}

/*
================
PlayerCue::Update

Only checks that the player is in order
================
*/
void PlayerCue::Update(short handle)
{
    ASSERT(77, m_pSystem);
    ASSERT(78, m_pState);
    ASSERT(79, m_pSound);
    ASSERT(80, handle == m_handle);
}

/*
================
PlayerCue::Play

Starts the stream on a free channel
================
*/
void PlayerCue::Play(short handle)
{
    if (m_pSound)
    {
        ASSERT(87, m_pSystem);
        ASSERT(88, m_pState);
        int state = m_pState->GetState();           // our name
        if (state == kPlaybackCued || state == kPlaybackStopped)
        {
            ASSERT(92, handle == m_handle);
            FMOD_RESULT result = FMOD_System_PlaySound(m_pSystem, FMOD_CHANNEL_FREE, m_pSound, 0, &m_pChannel);
            ZOE_ERRCHECK(94, result);
            m_pState->Play(this);
        }
    }
}

/*
================
PlayerCue::Pause

Pauses what is playing
================
*/
void PlayerCue::Pause(short handle)
{
    if (m_pChannel)
    {
        ASSERT(104, m_pState);
        if (m_pState->GetState() == kPlaybackPlaying)
        {
            ASSERT(107, handle == m_handle);
            FMOD_RESULT result = FMOD_Channel_SetPaused(m_pChannel, 1);
            ZOE_ERRCHECK(109, result);
            m_pState->Pause(this);
        }
    }
}

/*
================
PlayerCue::Restart

Goes on after a pause
================
*/
void PlayerCue::Restart(short handle)
{
    if (m_pChannel)
    {
        ASSERT(119, m_pState);
        if (m_pState->GetState() == kPlaybackPaused)
        {
            ASSERT(123, handle == m_handle);
            FMOD_RESULT result = FMOD_Channel_SetPaused(m_pChannel, 0);
            ZOE_ERRCHECK(125, result);
            m_pState->Restart(this);
        }
    }
}

/*
================
PlayerCue::Stop

Stops what is playing or paused
================
*/
void PlayerCue::Stop(short handle, SoundStopType stopType)
{
    if (m_pChannel)
    {
        ASSERT(135, m_pState);
        int state = m_pState->GetState();           // our name
        if (state == kPlaybackPaused || state == kPlaybackPlaying)
        {
            ASSERT(139, handle == m_handle);
            // BUG: always true; && was meant, as in ZoeSoundAllocator::Stop.
            ASSERT(140, ( stopType > SoundStopInvalid ) || ( stopType < SoundStopMax ));
            FMOD_RESULT result = FMOD_Channel_Stop(m_pChannel);
            ZOE_ERRCHECK(142, result);
            m_pState->Stop(this);
        }
    }
}

/*
================
PlayerCue::Lock

Gives the caller the whole sample buffer to fill
================
*/
void PlayerCue::Lock(void **pData, unsigned int *pLength)
{
    ASSERT(153, m_pSound);
    void *pData1;                                   // our name
    void *pData2;                                   // our name
    unsigned int length1;                           // our name
    unsigned int length2;                           // our name
    FMOD_RESULT res;                                // our name
    unsigned int length = 0;                        // our name
    res = FMOD_Sound_GetLength(m_pSound, &length, FMOD_TIMEUNIT_PCMBYTES);
    ASSERT(158, res == FMOD_OK);
    res = FMOD_Sound_Lock(m_pSound, 0, length, &pData1, &pData2, &length1, &length2);
    ASSERT(161, res == FMOD_OK);
    *pData = pData1;
    *pLength = length1;
}

/*
================
PlayerCue::Unlock

Gives the filled sample buffer back
================
*/
void PlayerCue::Unlock(void *pData, unsigned int length)
{
    ASSERT(170, m_pSound);
    FMOD_RESULT res = FMOD_Sound_Unlock(m_pSound, pData, NULL, length, 0);
    ASSERT(173, res == FMOD_OK);
}

/*
================
PlayerCue::SetVolume

Sets the volume, from 0 to 1
================
*/
void PlayerCue::SetVolume(short handle, float vol)
{
    ASSERT(181, ( vol >= 0.0f ) && ( vol <= 1.0f ));
    if (m_pChannel)
    {
        ASSERT(184, handle == m_handle);
        FMOD_RESULT result = FMOD_Channel_SetVolume(m_pChannel, vol);
        ZOE_ERRCHECK(187, result);
        m_volume = vol;
    }
}

/*
================
PlayerCue::GetState

The state of playback of this handle
================
*/
int PlayerCue::GetState(short handle) const
{
    ASSERT(194, m_pState);
    ASSERT(195, handle == m_handle);
    return m_pState->GetState();
}

/*
================
PlayerCue::ChangeState

Called by the states themselves
================
*/
void PlayerCue::ChangeState(PlaybackState *pState)
{
    ASSERT(202, pState);
    m_pState = pState;
}
}
