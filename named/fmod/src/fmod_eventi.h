// fmod_eventi.h -- The object behind an Event handle.
#ifndef FMOD_EVENTI_H
#define FMOD_EVENTI_H

#include "fmod_event.hpp"
#include "fmod_linkedlist.h"

namespace FMOD
{
class EventCategoryI;
class SimpleMemPool;
class SoundBank;
class EventGroupI;

// 0x1a8 bytes each (EventGroupI::load)
class EventI : public LinkedListNode // the node stands at +0x04
{
public:
    virtual FMOD_RESULT start();
    virtual FMOD_RESULT stop(bool);
    virtual FMOD_RESULT getInfo(int*, char**, FMOD_EVENT_INFO*);
    virtual FMOD_RESULT getParameter(char const*, EventParameter**);
    virtual FMOD_RESULT getParameterByIndex(int, EventParameter**);
    virtual FMOD_RESULT getNumParameters(int*);
    virtual FMOD_RESULT getProperty(char const*, void*, bool);
    virtual FMOD_RESULT getPropertyByIndex(int, void*, bool);
    virtual FMOD_RESULT setProperty(char const*, void*, bool);
    virtual FMOD_RESULT setPropertyByIndex(int, void*, bool);
    virtual FMOD_RESULT getNumProperties(int*);
    virtual FMOD_RESULT getCategory(EventCategory**);
    virtual FMOD_RESULT setVolume(float);
    virtual FMOD_RESULT getVolume(float*);
    virtual FMOD_RESULT setVolumeRandomization(float);
    virtual FMOD_RESULT getVolumeRandomization(float*);
    virtual FMOD_RESULT setPitch(float, FMOD_EVENT_PITCHUNITS);
    virtual FMOD_RESULT getPitch(float*, FMOD_EVENT_PITCHUNITS);
    virtual FMOD_RESULT setPitchRandomization(float);
    virtual FMOD_RESULT getPitchRandomization(float*);
    virtual FMOD_RESULT setPaused(bool);
    virtual FMOD_RESULT getPaused(bool*);
    virtual FMOD_RESULT setMute(bool);
    virtual FMOD_RESULT getMute(bool*);
    virtual FMOD_RESULT set3DAttributes(FMOD_VECTOR const*, FMOD_VECTOR const*, FMOD_VECTOR const*);
    virtual FMOD_RESULT get3DAttributes(FMOD_VECTOR*, FMOD_VECTOR*, FMOD_VECTOR*);
    virtual FMOD_RESULT set3DOcclusion(float, float);
    virtual FMOD_RESULT get3DOcclusion(float*, float*);
    virtual FMOD_RESULT setReverbProperties(FMOD_REVERB_CHANNELPROPERTIES const*);
    virtual FMOD_RESULT getReverbProperties(FMOD_REVERB_CHANNELPROPERTIES*);
    virtual FMOD_RESULT getState(unsigned int*);
    virtual FMOD_RESULT setCallback(FMOD_RESULT (*)(FMOD_EVENT*, FMOD_EVENT_CALLBACKTYPE, void*, void*, void*), void*);
    virtual FMOD_RESULT getParentGroup(EventGroup**);
    virtual FMOD_RESULT getChannelGroup(ChannelGroup**);
    virtual FMOD_RESULT setUserData(void*);
    virtual FMOD_RESULT getUserData(void**);

    // our names
    int mNumInstances; // setNumInstances; +0x10
    EventI **mInstances; // +0x14
    char mUnknown18[0x1c - 0x18];
    EventI *mTemplate; // the event that this is an instance of, 0 in the event itself: the setters work on that one; +0x1c
    char mUnknown20[0x28 - 0x20];
    LinkedListNode mPlayingNode; // in the project's list while it plays (start, stopInternal); +0x28
    LinkedListNode mUnknownNode34; // release; +0x34
    EventGroupI *mParentGroup; // +0x40
    unsigned int mSystemID; // its place in EventSystemI::mEventTable; +0x44
    unsigned int mProjectID; // +0x48
    char mUnknown4C[0x50 - 0x4c];
    char *mName; // +0x50
    char mUnknown54[0x58 - 0x54];
    float mInternalVolume; // the designer's: setVolumeInternal; +0x58
    float mVolume; // setVolume, getVolume; +0x5c
    float mPitch; // +0x60
    float mPitchRandomization; // +0x64
    float mVolumeRandomization; // +0x68
    int mPriority; // +0x6c
    FMOD_VECTOR mRealPosition; // mPosition with the randomization: what the channels get; +0x70
    FMOD_VECTOR mPosition; // get3DAttributes; +0x7c
    FMOD_VECTOR mPosRandomization; // +0x88
    unsigned int mFlags3D; // +0x94
    FMOD_VECTOR mVelocity; // +0x98
    FMOD_VECTOR mOrientation; // +0xa4
    unsigned int mMode; // setModeInternal; +0xb0
    float mMinDistance; // +0xb4
    float mMaxDistance; // +0xb8
    float mConeInsideAngle; // +0xbc
    float mConeOutsideAngle; // +0xc0
    float mConeOutsideVolume; // +0xc4
    float mDopplerScale; // +0xc8
    float mSpeakerMix[8]; // +0xcc
    float mReverbDryLevel; // +0xec
    float mReverbWetLevel; // +0xf0
    FMOD_REVERB_CHANNELPROPERTIES *mReverbProperties; // +0xf4
    float mDirectOcclusion; // +0xf8
    float mReverbOcclusion; // +0xfc
    char mUnknown100[0x108 - 0x100];
    DSPClock mUnknown108; // milliseconds in 64 bits (updateElapsedTime); +0x108
    DSPClock mUnknown110; // +0x110
    float mSpeakerSpread; // +0x118
    float mPanLevel; // +0x11c
    float mTimeOffset; // +0x120
    float mSpawnIntensity; // +0x124
    float mSpawnIntensityRandomization; // +0x128
    char mUnknown12C[0x130 - 0x12c];
    unsigned int mFlags; // +0x130
    char mUnknown134[0x138 - 0x134];
    short mFadeInTime; // +0x138
    short mFadeOutTime; // +0x13a
    short mFadeTime; // where the fade stands (getFadeVolume); +0x13c
    short mWiiControllerSpeaker; // +0x13e
    char mUnknown140[0x144 - 0x140];
    LinkedListNode mLayerHead; // +0x144
    LinkedListNode mParameterHead; // +0x150
    LinkedListNode mPropertyHead; // +0x15c
    EventCategoryI *mCategory; // +0x168
    FMOD_RESULT (*mCallback)(FMOD_EVENT*, FMOD_EVENT_CALLBACKTYPE, void*, void*, void*); // setCallback; +0x16c
    void *mCallbackUserData; // +0x170
    ChannelGroup *mChannelGroup; // +0x174
    char mUnknown178[0x17c - 0x178];
    SoundBank **mSoundBank; // +0x17c
    char mUnknown180[0x198 - 0x180];
    void *mUserData; // +0x198
    char mUnknown19C[0x1a0 - 0x19c];
    SimpleMemPool *mMemPool; // +0x1a0
    char mUnknown1A4[0x1a8 - 0x1a4];
};
}

#endif
