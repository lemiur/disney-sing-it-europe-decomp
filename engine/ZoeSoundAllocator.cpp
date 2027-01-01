// ZoeSoundAllocator.cpp -- the table of playback handles: one per player that has cued

#include "types.h"
#include "base.h"
#include "ZoeSoundConstants.h"
#include "library.h"
#include "ZoeSoundPlayerInterface.h"
#include "ZoeSoundStateInterface.h"
#include "ZoeSoundAllocator.h"

namespace ZoeSound
{

/*
================
ZoeSoundAllocator::ZoeSoundAllocator

Starts with every handle free
================
*/
ZoeSoundAllocator::ZoeSoundAllocator()
    : m_numAllocations(0)
{
    memset(m_pPlayers, 0, sizeof(m_pPlayers));
}

/*
================
ZoeSoundAllocator::Allocate

Gives the player the first free handle
================
*/
short ZoeSoundAllocator::Allocate(SoundPlayer *pPlayer)
{
    ASSERT(16, pPlayer);
    ASSERT(17, m_numAllocations < kPlaybackHandlesMax);
    short candidateHandle = 0;                      // our name
    bool candidateHandleSet = false;
    for (short i = 0; i < kPlaybackHandlesMax && !candidateHandleSet; i++)
    {
        if (!m_pPlayers[i])
        {
            candidateHandle = i;
            m_pPlayers[candidateHandle] = pPlayer;
            m_numAllocations++;
            candidateHandleSet = true;
        }
    }
    ASSERT(31, candidateHandleSet);
    return candidateHandle;
}

/*
================
ZoeSoundAllocator::UnAllocate

Frees the handle if it is the player's
================
*/
bool ZoeSoundAllocator::UnAllocate(short handle, SoundPlayer *pPlayer)
{
    ASSERT(37, handle < kPlaybackHandlesMax);
    bool unAllocated = false;                       // our name
    if (m_pPlayers[handle] == pPlayer)
    {
        ASSERT(42, m_numAllocations > 0);
        m_pPlayers[handle] = NULL;
        m_numAllocations--;
        unAllocated = true;
    }
    return unAllocated;
}

/*
================
ZoeSoundAllocator::Update

Passes the frame's update to every player with a handle
================
*/
void ZoeSoundAllocator::Update()
{
    for (short i = 0; i < kPlaybackHandlesMax; i++)
    {
        if (m_pPlayers[i])
        {
            m_pPlayers[i]->Update(i);
        }
    }
}

/*
================
ZoeSoundAllocator::Stop

Stops every player that is playing
================
*/
void ZoeSoundAllocator::Stop(SoundStopType stopType)
{
    ASSERT(63, ( stopType > SoundStopInvalid ) && ( stopType < SoundStopMax ));
    for (short i = 0; i < kPlaybackHandlesMax; i++)
    {
        if (m_pPlayers[i])
        {
            if (m_pPlayers[i]->GetState(i) == kPlaybackPlaying)
            {
                m_pPlayers[i]->Stop(i, stopType);
            }
        }
    }
}

/*
================
ZoeSoundAllocator::Pause

Pauses what is playing
================
*/
void ZoeSoundAllocator::Pause()
{
    for (short i = 0; i < kPlaybackHandlesMax; i++)
    {
        if (m_pPlayers[i])
        {
            if (m_pPlayers[i]->GetState(i) == kPlaybackPlaying)
            {
                m_pPlayers[i]->Pause(i);
            }
        }
    }
}

/*
================
ZoeSoundAllocator::Resume

Restarts what is paused
================
*/
void ZoeSoundAllocator::Resume()
{
    // BUG: the outer loop does all of the inner one again for every handle.
    for (short i = 0; i < kPlaybackHandlesMax; i++)
    {
        for (short j = 0; j < kPlaybackHandlesMax; j++)
        {
            if (m_pPlayers[j])
            {
                if (m_pPlayers[j]->GetState(j) == kPlaybackPaused)
                {
                    m_pPlayers[j]->Restart(j);
                }
            }
        }
    }
}

/*
================
ZoeSoundAllocator::IsAllocated

Whether the player holds a handle
================
*/
bool ZoeSoundAllocator::IsAllocated(SoundPlayer *pPlayer) const
{
    bool allocated = false;                         // our name
    for (short i = 0; i < kPlaybackHandlesMax && !allocated; i++)
    {
        if (m_pPlayers[i] == pPlayer)
        {
            allocated = true;
        }
    }
    return allocated;
}
}
