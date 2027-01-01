// ZoeSoundSystemMaster.cpp -- FMOD's event system: set-up, per-frame work and memory

#include "types.h"
#include "base.h"
#include "ZoeSoundConstants.h"
#include "fmod/ZoeSoundFmodConstants.h"
#include "library.h"
#include "fmod_event_calls.h"
#include "fmod/ZoeSoundSystemMaster.h"
#include "fmod/ZoeSoundFileCallbacks.h"
#include "fmod/ZoeSoundFileSystem.h"
#include "fmod/ZoeSoundErrors.h"
#include "ZoeSoundAllocator.h"

FMOD_SYSTEM *g_fmod;

namespace ZoeSound
{

/*
================
ZoeSoundSystemMaster::ZoeSoundSystemMaster

Nothing is started until Init
================
*/
ZoeSoundSystemMaster::ZoeSoundSystemMaster()
    : m_pEventSystem(NULL), m_pSystem(NULL), m_pMemPool(NULL), m_pFileSystemCallback(NULL), m_pFileSystemResource(NULL),
      m_state(SoundSystemStateUnInitialised), m_nBytesAllocated(0), m_volume(0)
{
}

/*
================
ZoeSoundSystemMaster::~ZoeSoundSystemMaster

Frees the memory pool and the file callbacks
================
*/
ZoeSoundSystemMaster::~ZoeSoundSystemMaster()
{
    if (m_pMemPool)
    {
        delete[] m_pMemPool;
    }
    if (m_pFileSystemCallback)
    {
        delete m_pFileSystemCallback;
    }
}

/*
================
ZoeSoundSystemMaster::Init

Starts with a memory pool of its own and the game's file system
================
*/
void ZoeSoundSystemMaster::Init(SoundResource *pFileResource, unsigned int nBytesToAllocate)
{
    ASSERT(39, m_state == SoundSystemStateUnInitialised);
    ASSERT(40, pFileResource);
    ASSERT(41, nBytesToAllocate);
    ASSERT(42, !m_pMemPool);
    m_pMemPool = new char[nBytesToAllocate];
    ASSERT(45, m_pMemPool);
    m_pFileSystemCallback = new FileCallbacks;
    ASSERT(47, m_pFileSystemCallback);
    pFileResource->SetCallbackTarget(m_pFileSystemCallback);
    Init(pFileResource, m_pMemPool, nBytesToAllocate);
}

/*
================
ZoeSoundSystemMaster::Init

Starts in the caller's memory, with event banks read through the file resource
================
*/
void ZoeSoundSystemMaster::Init(SoundResource *pFileResource, void *pMemory, unsigned int nBytesToAllocate)
{
    ASSERT(54, m_state == SoundSystemStateUnInitialised);
    ASSERT(55, pFileResource);
    ASSERT(56, pMemory);
    ASSERT(57, nBytesToAllocate);
    CreateSystem(pMemory, nBytesToAllocate);
    ASSERT(60, m_pSystem);
    m_pFileSystemResource = static_cast<FileSystemResource *>(pFileResource);
    ASSERT(63, m_pFileSystemResource);
    const char *pMediaPath = m_pFileSystemResource->GetMediaPath();
    ASSERT(66, pMediaPath);
    FMOD_RESULT result = FMOD_EventSystem_SetMediaPath(m_pEventSystem, pMediaPath);
    ZOE_ERRCHECK(69, result);
    result = FMOD_System_SetFileSystem(m_pSystem, FileCallbacks::FileOpen, FileCallbacks::FileClose, FileCallbacks::FileRead,
                                       FileCallbacks::FileSeek, -1);
    ZOE_ERRCHECK(74, result);
    ReportVersion();
}

/*
================
ZoeSoundSystemMaster::Init

Starts in the caller's memory
================
*/
void ZoeSoundSystemMaster::Init(void *pMemory, unsigned int nBytesToAllocate)
{
    ASSERT(82, m_state == SoundSystemStateUnInitialised);
    ASSERT(83, pMemory);
    ASSERT(84, nBytesToAllocate);
    CreateSystem(pMemory, nBytesToAllocate);
    ReportVersion();
}

/*
================
ZoeSoundSystemMaster::Init

Starts with a memory pool of its own
================
*/
void ZoeSoundSystemMaster::Init(unsigned int nBytesToAllocate)
{
    ASSERT(92, m_state == SoundSystemStateUnInitialised);
    ASSERT(93, nBytesToAllocate);
    ASSERT(94, !m_pMemPool);
    m_pMemPool = new char[nBytesToAllocate];
    ASSERT(97, m_pMemPool);
    Init(m_pMemPool, nBytesToAllocate);
}

/*
================
ZoeSoundSystemMaster::DeInit

Releases the event system and what Init created
================
*/
void ZoeSoundSystemMaster::DeInit()
{
    ASSERT(103, m_state == SoundSystemStateInitialised);
    FMOD_RESULT result = FMOD_EventSystem_Release(m_pEventSystem);
    ZOE_ERRCHECK(107, result);
    if (m_pMemPool)
    {
        delete[] m_pMemPool;
    }
    if (m_pFileSystemCallback)
    {
        delete m_pFileSystemCallback;
    }
    m_state = SoundSystemStateUnInitialised;
}

/*
================
ZoeSoundSystemMaster::Update

The per-frame work of FMOD and of the players
================
*/
void ZoeSoundSystemMaster::Update()
{
    ASSERT(120, m_state == SoundSystemStateInitialised);
    FMOD_RESULT result = FMOD_EventSystem_Update(m_pEventSystem);
    ZOE_ERRCHECK(122, result);
    StaticSingleton<ZoeSoundAllocator>::Instance().Update();
}

/*
================
ZoeSoundSystemMaster::Pause

Pauses what is playing
================
*/
void ZoeSoundSystemMaster::Pause()
{
    ASSERT(128, m_state == SoundSystemStateInitialised);
    StaticSingleton<ZoeSoundAllocator>::Instance().Pause();
}

/*
================
ZoeSoundSystemMaster::Resume

Restarts what is paused
================
*/
void ZoeSoundSystemMaster::Resume()
{
    ASSERT(134, m_state == SoundSystemStateInitialised);
    StaticSingleton<ZoeSoundAllocator>::Instance().Resume();
}

/*
================
ZoeSoundSystemMaster::Stop

Stops what is playing or paused
================
*/
void ZoeSoundSystemMaster::Stop()
{
    ASSERT(140, m_state == SoundSystemStateInitialised);
    StaticSingleton<ZoeSoundAllocator>::Instance().Stop(SoundStopImmediate);
}

/*
================
ZoeSoundSystemMaster::Alloc

Only the console's class has sound memory
================
*/
void *ZoeSoundSystemMaster::Alloc(unsigned int nBytesToAllocate)
{
    ASSERT(146, m_state == SoundSystemStateInitialised);
    return NULL;
}

/*
================
ZoeSoundSystemMaster::Free
================
*/
void ZoeSoundSystemMaster::Free(void *pMemory)
{
    ASSERT(152, m_state == SoundSystemStateInitialised);
}

/*
================
ZoeSoundSystemMaster::ReserveVoice

Only the console's class has voices to keep
================
*/
bool ZoeSoundSystemMaster::ReserveVoice(unsigned int voiceNumber)
{
    ASSERT(157, m_state == SoundSystemStateInitialised);
    return false;
}

/*
================
ZoeSoundSystemMaster::GetAddress

Only the console's class has sound memory
================
*/
unsigned int ZoeSoundSystemMaster::GetAddress(void *pAlloc)
{
    ASSERT(163, m_state == SoundSystemStateInitialised);
    ASSERT(164, pAlloc);
    return 0;
}

/*
================
ZoeSoundSystemMaster::GetMaxMemorySize

The most memory FMOD had in use
================
*/
int ZoeSoundSystemMaster::GetMaxMemorySize() const
{
    int currentAllocated;                           // our name
    int maxAllocated;                               // our name
    FMOD_RESULT result = FMOD_Memory_GetStats(&currentAllocated, &maxAllocated);
    ZOE_ERRCHECK(172, result);
    return maxAllocated;
}

/*
================
ZoeSoundSystemMaster::GetUsedMemorySize

The memory FMOD has in use
================
*/
int ZoeSoundSystemMaster::GetUsedMemorySize() const
{
    int currentAllocated;                           // our name
    int maxAllocated;                               // our name
    FMOD_RESULT result = FMOD_Memory_GetStats(&currentAllocated, &maxAllocated);
    ZOE_ERRCHECK(180, result);
    return currentAllocated;
}

/*
================
ZoeSoundSystemMaster::SetVolume

Sets the master volume, given in decibels
================
*/
void ZoeSoundSystemMaster::SetVolume(int nVolume)
{
    ASSERT(186, m_state == SoundSystemStateInitialised);
    // BUG: the volume isn't stored: GetVolume keeps returning the constructor's 0.
    float volume = pow(10.0, nVolume / 20.0f);      // our name
    FMOD_CHANNELGROUP *pMasterGroup;                // our name
    FMOD_RESULT result = FMOD_System_GetMasterChannelGroup(m_pSystem, &pMasterGroup);
    ZOE_ERRCHECK(191, result);
    result = FMOD_ChannelGroup_SetVolume(pMasterGroup, volume);
    ZOE_ERRCHECK(194, result);
}

/*
================
ZoeSoundSystemMaster::GetEventSystem

The event system, once initialised
================
*/
void *ZoeSoundSystemMaster::GetEventSystem() const
{
    ASSERT(199, m_state == SoundSystemStateInitialised);
    return m_pEventSystem;
}

/*
================
ZoeSoundSystemMaster::GetSystem

FMOD's core system, once initialised
================
*/
void *ZoeSoundSystemMaster::GetSystem() const
{
    ASSERT(205, m_state == SoundSystemStateInitialised);
    return m_pSystem;
}

/*
================
ZoeSoundSystemMaster::CreateSystem

Gives FMOD the memory and creates the event system and its core system
================
*/
void ZoeSoundSystemMaster::CreateSystem(void *pMemory, unsigned int nBytesToAllocate)
{
    ASSERT(211, m_state == SoundSystemStateUnInitialised);
    ASSERT(212, pMemory);
    ASSERT(213, nBytesToAllocate);
    FMOD_RESULT result = FMOD_Memory_Initialize(pMemory, nBytesToAllocate, NULL, NULL, NULL, FMOD_MEMORY_NORMAL);
    ZOE_ERRCHECK(217, result);
    m_nBytesAllocated = nBytesToAllocate;
    result = FMOD_EventSystem_Create(&m_pEventSystem);
    ZOE_ERRCHECK(222, result);
    result = FMOD_EventSystem_Init(m_pEventSystem, kSoundSystemChannels, kSystemInitFlags, NULL, FMOD_EVENT_INIT_NORMAL);
    ZOE_ERRCHECK(226, result);
    result = FMOD_EventSystem_GetSystemObject(m_pEventSystem, &m_pSystem);
    ZOE_ERRCHECK(230, result);
    g_fmod = m_pSystem;
    m_state = SoundSystemStateInitialised;
}

/*
================
ZoeSoundSystemMaster::ReportVersion

Asks for FMOD's version, which nothing uses
================
*/
void ZoeSoundSystemMaster::ReportVersion() const
{
    ASSERT(238, m_pEventSystem);
    unsigned int version;                           // our name
    FMOD_RESULT result = FMOD_EventSystem_GetVersion(m_pEventSystem, &version);
    ZOE_ERRCHECK(243, result);
}
}
