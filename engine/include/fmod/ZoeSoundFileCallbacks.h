// ZoeSoundFileCallbacks.h -- file access of the event system through a FileSystemResource

#ifndef ZOESOUNDFILECALLBACKS_H
#define ZOESOUNDFILECALLBACKS_H

#include "types.h"
#include "fmod_event_calls.h"
#include "ZoeSoundResourceInterface.h"

namespace ZoeSound
{

// FMOD's file callbacks for event banks. The layout is taken from the code.
class FileCallbacks : public ZoeSoundCallback
{
public:
/*
================
FileCallbacks::FileCallbacks
================
*/
    FileCallbacks()
    {
    }

    virtual ~FileCallbacks();
    virtual void SetCallbackData(SoundResource *pCallbackData, unsigned int resourceHandle);
    virtual SoundResource *GetCallbackResource(unsigned int resourceHandle) const;

    static FMOD_RESULT FileOpen(const char *pName, int unicode, unsigned int *pFileSize, void **pHandle, void **pUserData);
    static FMOD_RESULT FileClose(void *pHandle, void *pUserData);
    static FMOD_RESULT FileRead(void *pHandle, void *pBuf, unsigned int sizeBytes, unsigned int *pBytesRead, void *pUserData);
    static FMOD_RESULT FileSeek(void *pHandle, unsigned int position, void *pUserData);

private:
    unsigned int m_resourceHandle;
    static SoundResource *m_pCallbackResource;
};

}

#endif
