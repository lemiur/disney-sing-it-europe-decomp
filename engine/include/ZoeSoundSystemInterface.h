// ZoeSoundSystemInterface.h -- the sound system's interface

#ifndef ZOESOUNDSYSTEMINTERFACE_H
#define ZOESOUNDSYSTEMINTERFACE_H

#include "types.h"

struct FMOD_EVENTSYSTEM;
struct FMOD_SYSTEM;

namespace ZoeSound
{

class SoundResource;

enum SoundSystemState { SoundSystemStateUnInitialised, SoundSystemStateInitialised };

class SoundSystem
{
public:
/*
================
SoundSystem::~SoundSystem
================
*/
    virtual ~SoundSystem() {}
    virtual void *GetEventSystem() const = 0;
    virtual void *GetSystem() const = 0;
    virtual void Init(SoundResource *pFileResource, unsigned int nBytesToAllocate) = 0;
    virtual void Init(SoundResource *pFileResource, void *pMemory, unsigned int nBytesToAllocate) = 0;
    virtual void Init(void *pMemory, unsigned int nBytesToAllocate) = 0;
    virtual void Init(unsigned int nBytesToAllocate) = 0;
    virtual void DeInit() = 0;
    virtual void Update() = 0;
    virtual void Pause() = 0;
    virtual void Resume() = 0;
    virtual void Stop() = 0;
    virtual int GetSoundSystemState() const = 0;
    virtual void *Alloc(unsigned int nBytesToAllocate) = 0;
    virtual void Free(void *pMemory) = 0;
    virtual bool ReserveVoice(unsigned int voiceNumber) = 0;
    virtual int GetMaxMemorySize() const = 0;
    virtual int GetUsedMemorySize() const = 0;
    virtual void SetVolume(int nVolume) = 0;
    virtual int GetVolume() const = 0;
};

}

#endif
