// ZoeSoundSystem.h -- the console's sound system

#ifndef ENGINE_PS2_ZOESOUNDSYSTEM_H
#define ENGINE_PS2_ZOESOUNDSYSTEM_H

#include "types.h"
#include "Singleton.h"
#include "fmod/ZoeSoundSystemMaster.h"

namespace ZoeSound
{

// The PlayStation 2 sound system: sound memory and voices of the SPU2.
class ZoeSoundSystem : public StaticSingleton<ZoeSoundSystem>, public ZoeSoundSystemMaster
{
public:
    virtual void *Alloc(unsigned int nBytesToAllocate);
    virtual void Free(void *pMemory);
    virtual bool ReserveVoice(unsigned int voiceNumber);
    virtual unsigned int GetAddress(void *pAlloc);
};

}

#endif
