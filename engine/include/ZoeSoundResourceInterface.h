// ZoeSoundResourceInterface.h -- a sound bank or stream source, and what FMOD's callbacks find it through

#ifndef ZOESOUNDRESOURCEINTERFACE_H
#define ZOESOUNDRESOURCEINTERFACE_H

#include "types.h"

namespace ZoeSound
{

enum ResourceState { ResourceStateUnInitialised, ResourceStateInitialised, ResourceStateLoaded, ResourceStateUnloaded };

class ZoeSoundCallback;

// The layout of these classes is taken from the code.
class SoundResource
{
public:
/*
================
SoundResource::~SoundResource
================
*/
    virtual ~SoundResource() {}
    virtual bool Load() = 0;
    virtual bool Unload() = 0;
    virtual const SoundResource *GetResourceData() const = 0;
    virtual int GetState() const = 0;
    virtual int GetResourceHandle() const = 0;
    virtual void SetCallbackTarget(ZoeSoundCallback *pCallbackTarget) = 0;
};

class ZoeSoundCallback
{
public:
/*
================
ZoeSoundCallback::~ZoeSoundCallback
================
*/
    virtual ~ZoeSoundCallback() {}
    virtual void SetCallbackData(SoundResource *pCallbackData, unsigned int resourceHandle) = 0;
    virtual SoundResource *GetCallbackResource(unsigned int resourceHandle) const = 0;
};

}

#endif
