// ZoeSoundFileCallbacks.cpp -- FMOD's file callbacks for event banks

#include "types.h"
#include "base.h"
#include "ZoeSoundConstants.h"
#include "fmod/ZoeSoundFmodConstants.h"
#include "fmod/ZoeSoundFileCallbacks.h"
#include "fmod/ZoeSoundFileSystem.h"

namespace ZoeSound
{

SoundResource *FileCallbacks::m_pCallbackResource;

/*
================
FileCallbacks::~FileCallbacks
================
*/
FileCallbacks::~FileCallbacks()
{
    m_pCallbackResource = NULL;
}

/*
================
FileCallbacks::SetCallbackData

Remembers the resource that FMOD's callbacks serve
================
*/
void FileCallbacks::SetCallbackData(SoundResource *pCallbackData, unsigned int resourceHandle)
{
    ASSERT(18, pCallbackData);
    ASSERT(19, !m_pCallbackResource);
    m_pCallbackResource = pCallbackData;
    m_resourceHandle = resourceHandle;
}

/*
================
FileCallbacks::GetCallbackResource

The resource that was set for this handle
================
*/
SoundResource *FileCallbacks::GetCallbackResource(unsigned int resourceHandle) const
{
    ASSERT(26, resourceHandle == m_resourceHandle);
    return m_pCallbackResource;
}

/*
================
FileCallbacks::FileOpen

FMOD's open callback
================
*/
FMOD_RESULT FileCallbacks::FileOpen(const char *pName, int unicode, unsigned int *pFileSize, void **pHandle, void **pUserData)
{
    ASSERT(32, pName);
    ASSERT(33, pFileSize);
    ASSERT(34, pHandle);
    ASSERT(35, m_pCallbackResource);
    if (!static_cast<FileSystemResource *>(m_pCallbackResource)->DoOpenCallback(pName, pFileSize, pHandle, pUserData))
    {
        ASSERT(38, false);
    }
    return FMOD_OK;
}

/*
================
FileCallbacks::FileClose

FMOD's close callback
================
*/
FMOD_RESULT FileCallbacks::FileClose(void *pHandle, void *pUserData)
{
    ASSERT(45, pHandle);
    ASSERT(46, m_pCallbackResource);
    if (!static_cast<FileSystemResource *>(m_pCallbackResource)->DoCloseCallback(pHandle, pUserData))
    {
        ASSERT(49, false);
    }
    return FMOD_OK;
}

/*
================
FileCallbacks::FileRead

FMOD's read callback
================
*/
FMOD_RESULT FileCallbacks::FileRead(void *pHandle, void *pBuf, unsigned int sizeBytes, unsigned int *pBytesRead, void *pUserData)
{
    ASSERT(56, pHandle);
    ASSERT(57, pBuf);
    ASSERT(58, pBytesRead);
    ASSERT(59, m_pCallbackResource);
    if (!static_cast<FileSystemResource *>(m_pCallbackResource)->DoReadCallback(pHandle, pBuf, sizeBytes, pBytesRead, pUserData))
    {
        ASSERT(62, false);
    }
    return FMOD_OK;
}

/*
================
FileCallbacks::FileSeek

FMOD's seek callback
================
*/
FMOD_RESULT FileCallbacks::FileSeek(void *pHandle, unsigned int position, void *pUserData)
{
    ASSERT(69, pHandle);
    ASSERT(70, m_pCallbackResource);
    if (!static_cast<FileSystemResource *>(m_pCallbackResource)->DoSeekCallback(pHandle, position, pUserData))
    {
        ASSERT(73, false);
    }
    return FMOD_OK;
}
}
