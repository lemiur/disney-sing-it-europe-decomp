// ZoeSoundPlayerCallbacks.h -- the callbacks of the streams (the file name is ours)

#ifndef ZOESOUNDPLAYERCALLBACKS_H
#define ZOESOUNDPLAYERCALLBACKS_H

#include "types.h"
#include "fmod_event_calls.h"
#include "ZoeSoundConstants.h"
#include "ZoeSoundResourceInterface.h"

namespace ZoeSound
{

// FMOD's callbacks of the streams. The layout is taken from the code.
class PlayerCallbacks : public ZoeSoundCallback
{
public:
    PlayerCallbacks();
    virtual ~PlayerCallbacks();
    virtual void SetCallbackData(SoundResource *pCallbackData, unsigned int resourceHandle);
    virtual SoundResource *GetCallbackResource(unsigned int resourceHandle) const;

    static FMOD_RESULT PCMRead(FMOD_SOUND *pSound, void *pData, unsigned int sizeBytes);
    static FMOD_RESULT PCMSetPos(FMOD_SOUND *pSound, int subSound, unsigned int position, unsigned int positionType);
    static FMOD_RESULT Open(const char *pName, int unicode, unsigned int *pFileSize, void **pHandle, void **pUserData);
    static FMOD_RESULT Read(void *pHandle, void *pBuf, unsigned int sizeBytes, unsigned int *pBytesRead, void *pUserData);
    static FMOD_RESULT Close(void *pHandle, void *pUserData);
    static FMOD_RESULT Seek(void *pHandle, unsigned int position, void *pUserData);

private:
    unsigned int m_resourceHandle;
    static SoundResource *m_pCallbackResource[kPlayerObjectMax];
};

}

#endif
