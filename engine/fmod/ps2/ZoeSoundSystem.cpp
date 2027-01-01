// ZoeSoundSystem.cpp -- the console's part of the sound system: SPU2 memory and voices

#include "types.h"
#include "base.h"
#include "ZoeSoundConstants.h"
#include "fmod/ZoeSoundFmodConstants.h"
#include "fmod_event_calls.h"
#include "fmod/ps2/ZoeSoundSystem.h"

namespace ZoeSound
{

/*
================
ZoeSoundSystem::Alloc

Takes sound memory from the SPU2
================
*/
void *ZoeSoundSystem::Alloc(unsigned int nBytesToAllocate)
{
    ASSERT(10, m_state == SoundSystemStateInitialised);
    void *pMemory = FMOD_SPU2_Alloc(nBytesToAllocate);
    ASSERT(12, pMemory);
    return pMemory;
}

/*
================
ZoeSoundSystem::Free

Gives sound memory back to the SPU2
================
*/
void ZoeSoundSystem::Free(void *pMemory)
{
    ASSERT(18, pMemory);
    ASSERT(19, m_state == SoundSystemStateInitialised);
    FMOD_SPU2_Free(pMemory);
}

/*
================
ZoeSoundSystem::ReserveVoice

Keeps one voice of the SPU2 away from FMOD
================
*/
bool ZoeSoundSystem::ReserveVoice(unsigned int voiceNumber)
{
    bool reserved = false;                          // our name
    ASSERT(26, m_state == SoundSystemStateInitialised);
    int result = FMOD_SPU2_ReserveVoice(voiceNumber, 1);
    if (result == 0)
    {
        reserved = true;
    }
    else
    {
        ASSERT(31, 0);
    }
    return reserved;
}

/*
================
ZoeSoundSystem::GetAddress

The SPU2 address of a block from Alloc
================
*/
unsigned int ZoeSoundSystem::GetAddress(void *pAlloc)
{
    ASSERT(37, m_state == SoundSystemStateInitialised);
    ASSERT(38, pAlloc);
    return FMOD_SPU2_GetRawAddress(pAlloc);
}
}
