// ZoeSoundPlayerResource.cpp -- a stream resource of the game's own data

#include "types.h"
#include "base.h"
#include "ZoeSoundConstants.h"
#include "fmod/ZoeSoundFmodConstants.h"
#include "fmod/ZoeSoundPlayerResource.h"

namespace ZoeSound
{

/*
================
PlayerResource::PlayerResource
================
*/
PlayerResource::PlayerResource(PlaybackFormat format, unsigned int decodeBufferSize, unsigned int streamBufferSize, unsigned int sampleRate,
                               unsigned int numChannels, unsigned int resourceHandle)
    : m_pUserRead(NULL), m_pCallbackObject(NULL), m_pCallbackTarget(NULL), m_format(format), m_decodeBufferSize(decodeBufferSize),
      m_streamBufferSize(streamBufferSize), m_sampleRate(sampleRate), m_numChannels(numChannels), m_state(ResourceStateUnInitialised),
      m_resourceHandle(resourceHandle)
{
    ASSERT(20, ( m_format > ZoeSound::kPlaybackFormatInvalid ) && ( m_format < ZoeSound::kPlaybackFormatMax ));
    ASSERT(21, m_decodeBufferSize);
    ASSERT(22, m_sampleRate);
    ASSERT(23, m_numChannels);
}

/*
================
PlayerResource::~PlayerResource
================
*/
PlayerResource::~PlayerResource()
{
}

/*
================
PlayerResource::SetCallbackTarget

Tells FMOD's callbacks which resource they serve
================
*/
void PlayerResource::SetCallbackTarget(ZoeSoundCallback *pCallbackTarget)
{
    ASSERT(32, m_state == ResourceStateInitialised);
    ASSERT(33, pCallbackTarget);
    m_pCallbackTarget = pCallbackTarget;
    m_pCallbackTarget->SetCallbackData(this, m_resourceHandle);
}

/*
================
PlayerResource::SetCallbacks

Takes the game's functions; the resource counts as initialised afterwards
================
*/
void PlayerResource::SetCallbacks(void *pCallbackObject, PCMReadFunction pUserPCMRead, OpenFunction pUserOpen, ReadFunction pUserRead)
{
    ASSERT(40, m_state == ResourceStateUnInitialised);
    ASSERT(41, pCallbackObject);
    ASSERT(42, pUserPCMRead);
    ASSERT(43, pUserOpen);
    ASSERT(44, pUserRead);
    m_pCallbackObject = pCallbackObject;
    m_pUserPCMRead = pUserPCMRead;
    m_pUserOpen = pUserOpen;
    m_pUserRead = pUserRead;
    m_state = ResourceStateInitialised;
}

/*
================
PlayerResource::DoPCMReadCallback

Hands FMOD's request for samples to the game's function
================
*/
bool PlayerResource::DoPCMReadCallback(void *pUserData, void *pData, unsigned int sizeBytes) const
{
    ASSERT(56, m_state == ResourceStateInitialised);
    ASSERT(57, m_pUserPCMRead);
    return m_pUserPCMRead(m_pCallbackObject, pUserData, pData, sizeBytes);
}

/*
================
PlayerResource::DoOpenCallback

Hands FMOD's open request to the game's function
================
*/
bool PlayerResource::DoOpenCallback(const char *pName, unsigned int *pFileSize, void **pHandle, void **pUserData) const
{
    ASSERT(63, m_state == ResourceStateInitialised);
    ASSERT(64, m_pUserOpen);
    return m_pUserOpen(m_pCallbackObject, pName, pFileSize, pHandle, pUserData);
}

/*
================
PlayerResource::DoReadCallback

Hands FMOD's read request to the game's function
================
*/
bool PlayerResource::DoReadCallback(void *pHandle, void *pBuf, unsigned int sizeBytes, unsigned int *pBytesRead, void *pUserData) const
{
    ASSERT(70, m_state == ResourceStateInitialised);
    ASSERT(71, m_pUserRead);
    return m_pUserRead(m_pCallbackObject, pHandle, pBuf, sizeBytes, pBytesRead, pUserData);
}
}
