// ZoeSoundPlayer.cpp -- the event of a stream: its FMOD sound

#include "types.h"
#include "base.h"
#include "ZoeSoundConstants.h"
#include "fmod/ZoeSoundFmodConstants.h"
#include "library.h"
#include "fmod_event_calls.h"
#include "fmod/ps2/ZoeSoundSystem.h"
#include "fmod/ZoeSoundPlayer.h"
#include "fmod/ZoeSoundPlayerResource.h"
#include "fmod/ZoeSoundPlayerCallbacks.h"
#include "fmod/ZoeSoundFileCallbacks.h"
#include "fmod/ZoeSoundErrors.h"

namespace ZoeSound
{

/*
================
PlayerEvent::PlayerEvent
================
*/
PlayerEvent::PlayerEvent()
    : m_pSoundResource(NULL), m_pEventName(NULL), m_pEventGroupName(NULL), m_pSound(NULL), m_pPlayerCallbacks(new PlayerCallbacks)
{
}

/*
================
PlayerEvent::~PlayerEvent
================
*/
PlayerEvent::~PlayerEvent()
{
    delete m_pPlayerCallbacks;
}

/*
================
PlayerEvent::CreateSoundEvent

Ties the event to a stream resource that has its callbacks
================
*/
void PlayerEvent::CreateSoundEvent(SoundResource *pResource, const char *pEventName, const char *pEventGroupName)
{
    ASSERT(31, pResource);
    m_pSoundResource = pResource;
    ASSERT(36, m_pSoundResource->GetState() == ResourceStateInitialised);
    m_pSoundResource->SetCallbackTarget(m_pPlayerCallbacks);
    m_pEventName = pEventName;
    m_pEventGroupName = pEventGroupName;
}

/*
================
PlayerEvent::Cue

Creates the stream's FMOD sound and lets the player cue it
================
*/
short PlayerEvent::Cue(SoundPlayer *pPlayer)
{
    ASSERT(44, pPlayer);
    short handle = -1;                              // our name
    FMOD_SYSTEM *pSystem;                           // our name
    pSystem = static_cast<FMOD_SYSTEM *>(StaticSingleton<ZoeSoundSystem>::Instance().GetSystem());
    ASSERT(48, pSystem);
    const PlayerResource *pInfo = static_cast<const PlayerResource *>(m_pSoundResource->GetResourceData());
    ASSERT(50, pInfo);
    FMOD_SOUND_FORMAT soundFormat = FMOD_SOUND_FORMAT_PCM16;    // our name
    PlaybackFormat format = pInfo->GetPlaybackFormat();     // our name
    int mode = kPCMPlaybackMode;                      // our name
    switch (format)
    {
    case kPlaybackFormatPCM:
        soundFormat = FMOD_SOUND_FORMAT_PCM16;
        mode = kPCMPlaybackMode;
        break;
    case kPlaybackFormatVAG:
        soundFormat = FMOD_SOUND_FORMAT_VAG;
        mode = kVAGPlaybackMode;
        break;
    default:
        ASSERT(70, false);
    }
    int resourceHandle = pInfo->GetResourceHandle();   // our name
    char name[kStringMax];                                 // our name
    sprintf(name, "%d", resourceHandle);
    unsigned int decodeBufferSize = pInfo->GetDecodeBufferSize();   // our name
    unsigned int sampleRate = pInfo->GetSampleRate();       // our name
    unsigned int numChannels = pInfo->GetNumChannels();     // our name
    FMOD_CREATESOUNDEXINFO exInfo;                  // our name
    memset(&exInfo, 0, sizeof(exInfo));
    exInfo.cbsize = sizeof(exInfo);
    exInfo.userdata = const_cast<PlayerResource *>(pInfo);
    exInfo.decodebuffersize = decodeBufferSize;
    exInfo.format = soundFormat;
    exInfo.defaultfrequency = sampleRate;
    exInfo.numchannels = numChannels;
    exInfo.useropen = PlayerCallbacks::Open;
    exInfo.userread = PlayerCallbacks::Read;
    exInfo.userseek = PlayerCallbacks::Seek;
    exInfo.userclose = PlayerCallbacks::Close;
    FMOD_RESULT result = FMOD_System_SetFileSystem(pSystem, PlayerCallbacks::Open, PlayerCallbacks::Close, PlayerCallbacks::Read,
                                                   PlayerCallbacks::Seek, 0);
    result = FMOD_System_CreateSound(pSystem, name, mode, &exInfo, &m_pSound);
    ZOE_ERRCHECK(110, result);
    handle = pPlayer->Cue(this);
    return handle;
}

/*
================
PlayerEvent::UnCue

Gives the file access back to the event banks and uncues the player
================
*/
void PlayerEvent::UnCue(SoundPlayer *pPlayer, short handle)
{
    ASSERT(122, pPlayer);
    FMOD_SYSTEM *pSystem;                           // our name
    pSystem = static_cast<FMOD_SYSTEM *>(StaticSingleton<ZoeSoundSystem>::Instance().GetSystem());
    ASSERT(125, pSystem);
    FMOD_RESULT result = FMOD_System_SetFileSystem(pSystem, FileCallbacks::FileOpen, FileCallbacks::FileClose, FileCallbacks::FileRead,
                                       FileCallbacks::FileSeek, kFileSystemAlign);
    ZOE_ERRCHECK(127, result);
    pPlayer->UnCue(handle);
}
}
