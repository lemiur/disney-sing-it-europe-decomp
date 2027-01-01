// fmod_event_calls.h -- the FMOD functions the sound classes call

#ifndef FMOD_EVENT_CALLS_H
#define FMOD_EVENT_CALLS_H

// The names are those of FMOD Ex's interface. The declarations are written for this project from the calls and the mangled names in the executable, and
// the values from the code. Parameter names are ours, and so is what is marked.

#include "types.h"

enum FMOD_RESULT { FMOD_OK };
enum FMOD_SOUND_FORMAT { FMOD_SOUND_FORMAT_PCM16 = 2, FMOD_SOUND_FORMAT_VAG = 8 };
enum FMOD_CHANNELINDEX { FMOD_CHANNEL_FREE = -1 };
enum FMOD_EVENT_RESOURCE { FMOD_EVENT_RESOURCE_STREAMS_AND_SAMPLES };

// how a sound is created
#define FMOD_2D 0x00000008
#define FMOD_HARDWARE 0x00000020
#define FMOD_SOFTWARE 0x00000040
#define FMOD_CREATESTREAM 0x00000080
#define FMOD_CREATECOMPRESSEDSAMPLE 0x00000200
#define FMOD_OPENRAW 0x00001000

// how the system is started
#define FMOD_INIT_PS2_DISABLECORE0REVERB 0x00010000
#define FMOD_INIT_PS2_DISABLECORE1REVERB 0x00020000
#define FMOD_INIT_PS2_SWAPDMACHANNELS 0x00080000
#define FMOD_EVENT_INIT_NORMAL 0x00000000
#define FMOD_MEMORY_NORMAL 0x00000000

#define FMOD_TIMEUNIT_PCMBYTES 0x00000004

// events: how their data is loaded, and what state they are in
#define FMOD_EVENT_DEFAULT 0x00000000
#define FMOD_EVENT_STATE_PLAYING 0x00000008
#define FMOD_EVENT_STATE_CHANNELSACTIVE 0x00000010

struct FMOD_SYSTEM;
struct FMOD_SOUND;
struct FMOD_CHANNEL;
struct FMOD_CHANNELGROUP;
struct FMOD_EVENTSYSTEM;
struct FMOD_EVENTPROJECT;
struct FMOD_EVENTCATEGORY;
struct FMOD_EVENTGROUP;
struct FMOD_EVENT;
struct FMOD_EVENT_LOADINFO;

typedef FMOD_RESULT (*FMOD_FILE_OPENCALLBACK)(const char *pName, int unicode, unsigned int *pFileSize, void **pHandle, void **pUserData);
typedef FMOD_RESULT (*FMOD_FILE_CLOSECALLBACK)(void *pHandle, void *pUserData);
typedef FMOD_RESULT (*FMOD_FILE_READCALLBACK)(void *pHandle, void *pBuf, unsigned int sizeBytes, unsigned int *pBytesRead, void *pUserData);
typedef FMOD_RESULT (*FMOD_FILE_SEEKCALLBACK)(void *pHandle, unsigned int position, void *pUserData);

struct FMOD_CREATESOUNDEXINFO
{
    int cbsize;                                     // 0x00
    unsigned int length;                            // 0x04
    unsigned int fileoffset;                        // 0x08
    int numchannels;                                // 0x0C
    int defaultfrequency;                           // 0x10
    FMOD_SOUND_FORMAT format;                       // 0x14
    unsigned int decodebuffersize;                  // 0x18
    char m_unknown1C[0x28];                         // our name
    void *userdata;                                 // 0x44
    char m_unknown48[4];                            // our name
    FMOD_FILE_OPENCALLBACK useropen;                // 0x4C
    FMOD_FILE_CLOSECALLBACK userclose;              // 0x50
    FMOD_FILE_READCALLBACK userread;                // 0x54
    FMOD_FILE_SEEKCALLBACK userseek;                // 0x58
    char m_unknown5C[16];                           // our name
};

const char *FMOD_ErrorString(FMOD_RESULT result);

extern "C"
{
FMOD_RESULT FMOD_Memory_Initialize(void *pPool, int poolLength, void *pAlloc, void *pRealloc, void *pFree, unsigned int flags);
FMOD_RESULT FMOD_Memory_GetStats(int *pCurrentAllocated, int *pMaxAllocated);

FMOD_RESULT FMOD_System_SetFileSystem(FMOD_SYSTEM *pSystem, FMOD_FILE_OPENCALLBACK pOpen, FMOD_FILE_CLOSECALLBACK pClose,
                                      FMOD_FILE_READCALLBACK pRead, FMOD_FILE_SEEKCALLBACK pSeek, int blockAlign);
FMOD_RESULT FMOD_System_CreateSound(FMOD_SYSTEM *pSystem, const char *pName, unsigned int mode, FMOD_CREATESOUNDEXINFO *pExInfo, FMOD_SOUND **pSound);
FMOD_RESULT FMOD_System_PlaySound(FMOD_SYSTEM *pSystem, FMOD_CHANNELINDEX channelId, FMOD_SOUND *pSound, int paused, FMOD_CHANNEL **pChannel);
FMOD_RESULT FMOD_System_GetMasterChannelGroup(FMOD_SYSTEM *pSystem, FMOD_CHANNELGROUP **pGroup);
FMOD_RESULT FMOD_Sound_Release(FMOD_SOUND *pSound);
FMOD_RESULT FMOD_Sound_GetUserData(FMOD_SOUND *pSound, void **pUserData);
FMOD_RESULT FMOD_Sound_GetLength(FMOD_SOUND *pSound, unsigned int *pLength, unsigned int lengthType);
FMOD_RESULT FMOD_Sound_Lock(FMOD_SOUND *pSound, unsigned int offset, unsigned int length, void **pPtr1, void **pPtr2,
                            unsigned int *pLen1, unsigned int *pLen2);
FMOD_RESULT FMOD_Sound_Unlock(FMOD_SOUND *pSound, void *pPtr1, void *pPtr2, unsigned int len1, unsigned int len2);
FMOD_RESULT FMOD_Channel_Stop(FMOD_CHANNEL *pChannel);
FMOD_RESULT FMOD_Channel_SetPaused(FMOD_CHANNEL *pChannel, int paused);
FMOD_RESULT FMOD_Channel_SetVolume(FMOD_CHANNEL *pChannel, float volume);
FMOD_RESULT FMOD_ChannelGroup_SetVolume(FMOD_CHANNELGROUP *pGroup, float volume);

FMOD_RESULT FMOD_EventSystem_Create(FMOD_EVENTSYSTEM **pEventSystem);
FMOD_RESULT FMOD_EventSystem_Init(FMOD_EVENTSYSTEM *pEventSystem, int maxChannels, unsigned int flags, void *pExtraDriverData, unsigned int eventFlags);
FMOD_RESULT FMOD_EventSystem_Release(FMOD_EVENTSYSTEM *pEventSystem);
FMOD_RESULT FMOD_EventSystem_Update(FMOD_EVENTSYSTEM *pEventSystem);
FMOD_RESULT FMOD_EventSystem_GetSystemObject(FMOD_EVENTSYSTEM *pEventSystem, FMOD_SYSTEM **pSystem);
FMOD_RESULT FMOD_EventSystem_GetVersion(FMOD_EVENTSYSTEM *pEventSystem, unsigned int *pVersion);
FMOD_RESULT FMOD_EventSystem_SetMediaPath(FMOD_EVENTSYSTEM *pEventSystem, const char *pPath);
FMOD_RESULT FMOD_EventSystem_Load(FMOD_EVENTSYSTEM *pEventSystem, const char *pName, FMOD_EVENT_LOADINFO *pLoadInfo, FMOD_EVENTPROJECT **pProject);
FMOD_RESULT FMOD_EventSystem_Unload(FMOD_EVENTSYSTEM *pEventSystem);
FMOD_RESULT FMOD_EventSystem_GetCategory(FMOD_EVENTSYSTEM *pEventSystem, const char *pName, FMOD_EVENTCATEGORY **pCategory);
FMOD_RESULT FMOD_EventProject_Release(FMOD_EVENTPROJECT *pProject);
FMOD_RESULT FMOD_EventProject_GetGroupByIndex(FMOD_EVENTPROJECT *pProject, int index, int cacheEvents, FMOD_EVENTGROUP **pGroup);
FMOD_RESULT FMOD_EventGroup_LoadEventData(FMOD_EVENTGROUP *pGroup, FMOD_EVENT_RESOURCE resource, unsigned int mode);
FMOD_RESULT FMOD_EventGroup_GetGroup(FMOD_EVENTGROUP *pGroup, const char *pName, int cacheEvents, FMOD_EVENTGROUP **pSubGroup);
FMOD_RESULT FMOD_EventGroup_GetEvent(FMOD_EVENTGROUP *pGroup, const char *pName, unsigned int mode, FMOD_EVENT **pEvent);
FMOD_RESULT FMOD_Event_Start(FMOD_EVENT *pEvent);
FMOD_RESULT FMOD_Event_Stop(FMOD_EVENT *pEvent, int immediate);
FMOD_RESULT FMOD_Event_SetPaused(FMOD_EVENT *pEvent, int paused);
FMOD_RESULT FMOD_Event_SetVolume(FMOD_EVENT *pEvent, float volume);
FMOD_RESULT FMOD_Event_GetState(FMOD_EVENT *pEvent, unsigned int *pState);

void *FMOD_SPU2_Alloc(unsigned int size);
void FMOD_SPU2_Free(void *pMemory);
int FMOD_SPU2_ReserveVoice(unsigned int voice, int reserve);
unsigned int FMOD_SPU2_GetRawAddress(void *pAlloc);
}

#endif
