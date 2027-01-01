// ZoeSoundFileSystem.cpp -- the game's file access, handed on to FMOD

#include "types.h"
#include "base.h"
#include "ZoeSoundConstants.h"
#include "fmod/ZoeSoundFmodConstants.h"
#include "fmod/ZoeSoundFileSystem.h"

namespace ZoeSound
{

/*
================
FileSystemResource::FileSystemResource

Has no callbacks until SetCallbacks is called
================
*/
FileSystemResource::FileSystemResource(const char *pMediaPath, unsigned int resourceHandle)
    : m_pUserOpen(NULL), m_pUserClose(NULL), m_pUserRead(NULL), m_pUserSeek(NULL), m_pCallbackObject(NULL), m_pCallbackTarget(NULL),
      m_pMediaPath(pMediaPath), m_state(ResourceStateUnInitialised), m_resourceHandle(resourceHandle)
{
    ASSERT(21, m_pMediaPath);
}

/*
================
FileSystemResource::~FileSystemResource
================
*/
FileSystemResource::~FileSystemResource()
{
}

/*
================
FileSystemResource::SetCallbackTarget

Tells FMOD's callbacks which resource they serve
================
*/
void FileSystemResource::SetCallbackTarget(ZoeSoundCallback *pCallbackTarget)
{
    ASSERT(30, m_state == ResourceStateInitialised);
    ASSERT(31, pCallbackTarget);
    m_pCallbackTarget = pCallbackTarget;
    m_pCallbackTarget->SetCallbackData(this, m_resourceHandle);
}

/*
================
FileSystemResource::SetCallbacks
================
*/
void FileSystemResource::SetCallbacks(void *pCallbackObject, OpenFunction pUserOpen, CloseFunction pUserClose, ReadFunction pUserRead,
                                      SeekFunction pUserSeek)
{
    ASSERT(38, m_state == ResourceStateUnInitialised);
    ASSERT(39, pCallbackObject);
    ASSERT(40, pUserOpen);
    ASSERT(41, pUserClose);
    ASSERT(42, pUserRead);
    ASSERT(43, pUserSeek);
    m_pCallbackObject = pCallbackObject;
    m_pUserOpen = pUserOpen;
    m_pUserClose = pUserClose;
    m_pUserRead = pUserRead;
    m_pUserSeek = pUserSeek;
    m_state = ResourceStateInitialised;
}

/*
================
FileSystemResource::DoOpenCallback

Hands FMOD's open request to the game's function
================
*/
bool FileSystemResource::DoOpenCallback(const char *pName, unsigned int *pFileSize, void **pHandle, void **pUserData) const
{
    ASSERT(56, m_state == ResourceStateInitialised);
    ASSERT(57, m_pUserOpen);
    return m_pUserOpen(m_pCallbackObject, pName, pFileSize, pHandle, pUserData);
}

/*
================
FileSystemResource::DoCloseCallback

Hands FMOD's close request to the game's function
================
*/
bool FileSystemResource::DoCloseCallback(void *pHandle, void *pUserData) const
{
    ASSERT(64, m_state == ResourceStateInitialised);
    ASSERT(65, m_pUserClose);
    return m_pUserClose(m_pCallbackObject, pHandle, pUserData);
}

/*
================
FileSystemResource::DoReadCallback

Hands FMOD's read request to the game's function
================
*/
bool FileSystemResource::DoReadCallback(void *pHandle, void *pBuf, unsigned int sizeBytes, unsigned int *pBytesRead, void *pUserData) const
{
    ASSERT(71, m_state == ResourceStateInitialised);
    ASSERT(72, m_pUserRead);
    return m_pUserRead(m_pCallbackObject, pHandle, pBuf, sizeBytes, pBytesRead, pUserData);
}

/*
================
FileSystemResource::DoSeekCallback

Hands FMOD's seek request to the game's function
================
*/
bool FileSystemResource::DoSeekCallback(void *pHandle, unsigned int position, void *pUserData) const
{
    ASSERT(78, m_state == ResourceStateInitialised);
    ASSERT(79, m_pUserSeek);
    return m_pUserSeek(m_pCallbackObject, pHandle, position, pUserData);
}
}
