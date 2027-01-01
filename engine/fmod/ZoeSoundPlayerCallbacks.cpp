// ZoeSoundPlayerCallbacks.cpp -- FMOD's callbacks of the streams

#include "types.h"
#include "base.h"
#include "ZoeSoundConstants.h"
#include "fmod/ZoeSoundFmodConstants.h"
#include "library.h"
#include "fmod/ZoeSoundPlayerCallbacks.h"
#include "fmod/ZoeSoundPlayerResource.h"
#include "fmod/ZoeSoundErrors.h"

namespace ZoeSound
{

SoundResource *PlayerCallbacks::m_pCallbackResource[kPlayerObjectMax];

/*
================
PlayerCallbacks::PlayerCallbacks

Clears the table of stream resources
================
*/
PlayerCallbacks::PlayerCallbacks()
{
    for (unsigned int i = 0; i < kPlayerObjectMax; i++)
    {
        m_pCallbackResource[i] = NULL;
    }
}

/*
================
PlayerCallbacks::~PlayerCallbacks

Removes its resource from the table
================
*/
PlayerCallbacks::~PlayerCallbacks()
{
    ASSERT(20, m_resourceHandle < kPlayerObjectMax);
    m_pCallbackResource[m_resourceHandle] = NULL;
}

/*
================
PlayerCallbacks::SetCallbackData

Remembers the resource that FMOD's callbacks serve
================
*/
void PlayerCallbacks::SetCallbackData(SoundResource *pCallbackData, unsigned int resourceHandle)
{
    ASSERT(26, pCallbackData);
    ASSERT(27, resourceHandle < kPlayerObjectMax);
    ASSERT(28, !m_pCallbackResource[resourceHandle]);
    m_pCallbackResource[resourceHandle] = pCallbackData;
    m_resourceHandle = resourceHandle;
}

/*
================
PlayerCallbacks::GetCallbackResource

The resource that was set for this handle
================
*/
SoundResource *PlayerCallbacks::GetCallbackResource(unsigned int resourceHandle) const
{
    ASSERT(36, resourceHandle < kPlayerObjectMax);
    return m_pCallbackResource[resourceHandle];
}

/*
================
PlayerCallbacks::PCMRead

FMOD asks for more of a stream
================
*/
FMOD_RESULT PlayerCallbacks::PCMRead(FMOD_SOUND *pSound, void *pData, unsigned int sizeBytes)
{
    ASSERT(42, pSound);
    ASSERT(43, pData);
    void *pUserData = NULL;
    FMOD_RESULT result = FMOD_Sound_GetUserData(pSound, &pUserData);
    ZOE_ERRCHECK(47, result);
    ASSERT(48, pUserData);
    const PlayerResource *pPlaybackResource = static_cast<const PlayerResource *>(pUserData);
    ASSERT(50, pPlaybackResource);
    if (!pPlaybackResource->DoPCMReadCallback(pUserData, pData, sizeBytes))
    {
        ASSERT(52, false);
    }
    return FMOD_OK;
}

/*
================
PlayerCallbacks::PCMSetPos
================
*/
FMOD_RESULT PlayerCallbacks::PCMSetPos(FMOD_SOUND *pSound, int subSound, unsigned int position, unsigned int positionType)
{
    return FMOD_OK;
}

/*
================
PlayerCallbacks::Open

The name of a stream is its resource's handle in digits
================
*/
FMOD_RESULT PlayerCallbacks::Open(const char *pName, int unicode, unsigned int *pFileSize, void **pHandle, void **pUserData)
{
    ASSERT(64, pName);
    ASSERT(65, pFileSize);
    ASSERT(66, pHandle);
    int resourceHandle = atoi(pName);               // our name
    const PlayerResource *pPlaybackResource = static_cast<const PlayerResource *>(m_pCallbackResource[resourceHandle]);
    ASSERT(72, pPlaybackResource);
    if (!pPlaybackResource->DoOpenCallback(pName, pFileSize, pHandle, pUserData))
    {
        ASSERT(74, false);
    }
    return FMOD_OK;
}

/*
================
PlayerCallbacks::Read

FMOD's read callback of a stream
================
*/
FMOD_RESULT PlayerCallbacks::Read(void *pHandle, void *pBuf, unsigned int sizeBytes, unsigned int *pBytesRead, void *pUserData)
{
    ASSERT(81, pHandle);
    ASSERT(82, pBuf);
    ASSERT(83, pBytesRead);
    FMOD_RESULT result = FMOD_OK;
    const PlayerResource *pPlaybackResource = static_cast<const PlayerResource *>(pHandle);
    ASSERT(89, pPlaybackResource);
    if (!pPlaybackResource->DoReadCallback(pHandle, pBuf, sizeBytes, pBytesRead, pUserData))
    {
        ASSERT(91, false);
    }
    return result;
}

/*
================
PlayerCallbacks::Close
================
*/
FMOD_RESULT PlayerCallbacks::Close(void *pHandle, void *pUserData)
{
    return FMOD_OK;
}

/*
================
PlayerCallbacks::Seek
================
*/
FMOD_RESULT PlayerCallbacks::Seek(void *pHandle, unsigned int position, void *pUserData)
{
    return FMOD_OK;
}
}
