// ZoeSoundFileSystem.h -- file access through callbacks of the game

#ifndef ZOESOUNDFILESYSTEM_H
#define ZOESOUNDFILESYSTEM_H

#include "types.h"
#include "ZoeSoundResourceInterface.h"

namespace ZoeSound
{

// The game's own file access, handed to FMOD. The layout is taken from the code.
class FileSystemResource : public SoundResource
{
public:
    typedef bool (*OpenFunction)(void *, const char *, unsigned int *, void **, void **);
    typedef bool (*CloseFunction)(void *, void *, void *);
    typedef bool (*ReadFunction)(void *, void *, void *, unsigned int, unsigned int *, void *);
    typedef bool (*SeekFunction)(void *, void *, unsigned int, void *);

    FileSystemResource(const char *pMediaPath, unsigned int resourceHandle);
    virtual ~FileSystemResource();

/*
================
FileSystemResource::Load
================
*/
    virtual bool Load()
    {
        return false;
    }

/*
================
FileSystemResource::Unload
================
*/
    virtual bool Unload()
    {
        return false;
    }

/*
================
FileSystemResource::GetResourceData
================
*/
    virtual const SoundResource *GetResourceData() const
    {
        return this;
    }

/*
================
FileSystemResource::GetState
================
*/
    virtual int GetState() const
    {
        return m_state;
    }

/*
================
FileSystemResource::GetResourceHandle
================
*/
    virtual int GetResourceHandle() const
    {
        return m_resourceHandle;
    }

    virtual void SetCallbackTarget(ZoeSoundCallback *pCallbackTarget);

    void SetCallbacks(void *pCallbackObject, OpenFunction pUserOpen, CloseFunction pUserClose, ReadFunction pUserRead, SeekFunction pUserSeek);
    bool DoOpenCallback(const char *pName, unsigned int *pFileSize, void **pHandle, void **pUserData) const;
    bool DoCloseCallback(void *pHandle, void *pUserData) const;
    bool DoReadCallback(void *pHandle, void *pBuf, unsigned int sizeBytes, unsigned int *pBytesRead, void *pUserData) const;
    bool DoSeekCallback(void *pHandle, unsigned int position, void *pUserData) const;

/*
================
FileSystemResource::GetMediaPath
================
*/
    const char *GetMediaPath() const
    {
        return m_pMediaPath;
    }

private:
    OpenFunction m_pUserOpen;
    CloseFunction m_pUserClose;
    ReadFunction m_pUserRead;
    SeekFunction m_pUserSeek;
    void *m_pCallbackObject;                        // our name
    ZoeSoundCallback *m_pCallbackTarget;            // our name
    const char *m_pMediaPath;
    int m_state;
    unsigned int m_resourceHandle;
};

}

#endif
