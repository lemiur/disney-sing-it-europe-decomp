// ZoeSoundPlayerResource.h -- a stream resource of the game's own data

#ifndef ZOESOUNDPLAYERRESOURCE_H
#define ZOESOUNDPLAYERRESOURCE_H

#include "types.h"
#include "ZoeSoundResourceInterface.h"

namespace ZoeSound
{

enum PlaybackFormat { kPlaybackFormatInvalid = -1, kPlaybackFormatPCM, kPlaybackFormatVAG, kPlaybackFormatMax };

// A stream that the game fills itself (microphone, video). The layout is taken from the code.
class PlayerResource : public SoundResource
{
public:
    typedef bool (*PCMReadFunction)(void *, void *, void *, unsigned int);
    typedef bool (*OpenFunction)(void *, const char *, unsigned int *, void **, void **);
    typedef bool (*ReadFunction)(void *, void *, void *, unsigned int, unsigned int *, void *);

    PlayerResource(PlaybackFormat format, unsigned int decodeBufferSize, unsigned int streamBufferSize, unsigned int sampleRate,
                   unsigned int numChannels, unsigned int resourceHandle);
    virtual ~PlayerResource();

/*
================
PlayerResource::Load
================
*/
    virtual bool Load()
    {
        return false;
    }

/*
================
PlayerResource::Unload
================
*/
    virtual bool Unload()
    {
        return false;
    }

/*
================
PlayerResource::GetResourceData
================
*/
    virtual const SoundResource *GetResourceData() const
    {
        return this;
    }

/*
================
PlayerResource::GetState
================
*/
    virtual int GetState() const
    {
        return m_state;
    }

/*
================
PlayerResource::GetResourceHandle
================
*/
    virtual int GetResourceHandle() const
    {
        return m_resourceHandle;
    }

    virtual void SetCallbackTarget(ZoeSoundCallback *pCallbackTarget);

    void SetCallbacks(void *pCallbackObject, PCMReadFunction pUserPCMRead, OpenFunction pUserOpen, ReadFunction pUserRead);
    bool DoPCMReadCallback(void *pUserData, void *pData, unsigned int sizeBytes) const;
    bool DoOpenCallback(const char *pName, unsigned int *pFileSize, void **pHandle, void **pUserData) const;
    bool DoReadCallback(void *pHandle, void *pBuf, unsigned int sizeBytes, unsigned int *pBytesRead, void *pUserData) const;

/*
================
PlayerResource::GetPlaybackFormat
================
*/
    PlaybackFormat GetPlaybackFormat() const
    {
        return m_format;
    }

/*
================
PlayerResource::GetDecodeBufferSize
================
*/
    unsigned int GetDecodeBufferSize() const
    {
        return m_decodeBufferSize;
    }

/*
================
PlayerResource::GetSampleRate
================
*/
    unsigned int GetSampleRate() const
    {
        return m_sampleRate;
    }

/*
================
PlayerResource::GetNumChannels
================
*/
    unsigned int GetNumChannels() const
    {
        return m_numChannels;
    }

private:
    PCMReadFunction m_pUserPCMRead;
    OpenFunction m_pUserOpen;
    ReadFunction m_pUserRead;
    void *m_pCallbackObject;                        // our name
    ZoeSoundCallback *m_pCallbackTarget;            // our name
    PlaybackFormat m_format;
    unsigned int m_decodeBufferSize;
    unsigned int m_streamBufferSize;                // our name, from the local that the game passes; never read
    unsigned int m_sampleRate;
    unsigned int m_numChannels;
    int m_state;
    unsigned int m_resourceHandle;                  // our name
};

}

#endif
