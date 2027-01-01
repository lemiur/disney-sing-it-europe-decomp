// ZoeSoundSystemMaster.h -- the sound system without the console's part

#ifndef ZOESOUNDSYSTEMMASTER_H
#define ZOESOUNDSYSTEMMASTER_H

#include "types.h"
#include "fmod_event_calls.h"
#include "ZoeSoundSystemInterface.h"

namespace ZoeSound
{

class FileCallbacks;
class FileSystemResource;

// FMOD's event system and its memory. The layout is taken from the code.
class ZoeSoundSystemMaster : public SoundSystem
{
public:
    ZoeSoundSystemMaster();
    virtual ~ZoeSoundSystemMaster();
    virtual void *GetEventSystem() const;
    virtual void *GetSystem() const;
    virtual void Init(SoundResource *pFileResource, unsigned int nBytesToAllocate);
    virtual void Init(SoundResource *pFileResource, void *pMemory, unsigned int nBytesToAllocate);
    virtual void Init(void *pMemory, unsigned int nBytesToAllocate);
    virtual void Init(unsigned int nBytesToAllocate);
    virtual void DeInit();
    virtual void Update();
    virtual void Pause();
    virtual void Resume();
    virtual void Stop();

/*
================
ZoeSoundSystemMaster::GetSoundSystemState
================
*/
    virtual int GetSoundSystemState() const
    {
        return m_state;
    }

    virtual void *Alloc(unsigned int nBytesToAllocate);
    virtual void Free(void *pMemory);
    virtual bool ReserveVoice(unsigned int voiceNumber);
    virtual int GetMaxMemorySize() const;
    virtual int GetUsedMemorySize() const;
    virtual void SetVolume(int nVolume);

/*
================
ZoeSoundSystemMaster::GetVolume
================
*/
    virtual int GetVolume() const
    {
        return m_volume;
    }

    virtual unsigned int GetAddress(void *pAlloc);

protected:
    void CreateSystem(void *pMemory, unsigned int nBytesToAllocate);
    void ReportVersion() const;

    FMOD_EVENTSYSTEM *m_pEventSystem;
    FMOD_SYSTEM *m_pSystem;
    char *m_pMemPool;
    FileCallbacks *m_pFileSystemCallback;
    FileSystemResource *m_pFileSystemResource;
    int m_state;
    unsigned int m_nBytesAllocated;                 // our name
    char m_unknown20[8];
    int m_volume;                                   // our name
};

}

#endif
