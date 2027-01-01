// fmod_channeli.h -- The object behind a Channel handle.
#ifndef FMOD_CHANNELI_H
#define FMOD_CHANNELI_H

#include "fmod.hpp"
#include "fmod_plugin.h"

namespace FMOD
{
class ChannelGroupI;
class DSPConnectionI;
class DSPI;
class SoundI;
class ChannelReal;

// 0x1b8 bytes: SystemI::init asks for this many for each channel, and SystemI holds two, at +0x150 and +0x308
class ChannelI : public LinkedListNode
{
public:
    static FMOD_RESULT validate(Channel *channel, ChannelI **channeli);
    FMOD_RESULT addDSP(DSPI*, DSPConnectionI**);
    FMOD_RESULT get3DAttributes(FMOD_VECTOR*, FMOD_VECTOR*);
    FMOD_RESULT get3DConeOrientation(FMOD_VECTOR*);
    FMOD_RESULT get3DConeSettings(float*, float*, float*);
    FMOD_RESULT get3DCustomRolloff(FMOD_VECTOR**, int*);
    FMOD_RESULT get3DDopplerLevel(float*);
    FMOD_RESULT get3DMinMaxDistance(float*, float*);
    FMOD_RESULT get3DOcclusion(float*, float*);
    FMOD_RESULT get3DPanLevel(float*);
    FMOD_RESULT get3DSpread(float*);
    FMOD_RESULT getAudibility(float*);
    FMOD_RESULT getChannelGroup(ChannelGroupI**);
    FMOD_RESULT getCurrentSound(SoundI**);
    FMOD_RESULT getDSPHead(DSPI**);
    FMOD_RESULT getDelay(FMOD_DELAYTYPE, unsigned int*, unsigned int*);
    FMOD_RESULT getFrequency(float*);
    FMOD_RESULT getIndex(int*);
    FMOD_RESULT getInputChannelMix(float*, int);
    FMOD_RESULT getLoopCount(int*);
    FMOD_RESULT getLoopPoints(unsigned int*, unsigned int, unsigned int*, unsigned int);
    FMOD_RESULT getMode(unsigned int*);
    FMOD_RESULT getMute(bool*);
    FMOD_RESULT getPan(float*);
    FMOD_RESULT getPaused(bool*);
    FMOD_RESULT getPosition(unsigned int*, unsigned int);
    FMOD_RESULT getPriority(int*);
    FMOD_RESULT getReverbProperties(FMOD_REVERB_CHANNELPROPERTIES*);
    FMOD_RESULT getSpeakerLevels(FMOD_SPEAKER, float*, int);
    FMOD_RESULT getSpeakerMix(float*, float*, float*, float*, float*, float*, float*, float*);
    FMOD_RESULT getSpectrum(float*, int, int, FMOD_DSP_FFT_WINDOW);
    FMOD_RESULT getSystemObject(System**);
    FMOD_RESULT getUserData(void**);
    FMOD_RESULT getVolume(float*);
    FMOD_RESULT getWaveData(float*, int, int);
    FMOD_RESULT isPlaying(bool*);
    FMOD_RESULT isVirtual(bool*);
    FMOD_RESULT set3DAttributes(FMOD_VECTOR const*, FMOD_VECTOR const*);
    FMOD_RESULT set3DConeOrientation(FMOD_VECTOR*);
    FMOD_RESULT set3DConeSettings(float, float, float);
    FMOD_RESULT set3DCustomRolloff(FMOD_VECTOR*, int);
    FMOD_RESULT set3DDopplerLevel(float);
    FMOD_RESULT set3DMinMaxDistance(float, float);
    FMOD_RESULT set3DOcclusion(float, float);
    FMOD_RESULT set3DPanLevel(float);
    FMOD_RESULT set3DSpread(float);
    FMOD_RESULT setCallback(FMOD_CHANNEL_CALLBACKTYPE, FMOD_RESULT (*)(FMOD_CHANNEL*, FMOD_CHANNEL_CALLBACKTYPE, int, unsigned int, unsigned int), int);
    FMOD_RESULT setChannelGroup(ChannelGroupI*);
    FMOD_RESULT setDelay(FMOD_DELAYTYPE, unsigned int, unsigned int);
    FMOD_RESULT setFrequency(float);
    FMOD_RESULT setInputChannelMix(float*, int);
    FMOD_RESULT setLoopCount(int);
    FMOD_RESULT setLoopPoints(unsigned int, unsigned int, unsigned int, unsigned int);
    FMOD_RESULT setMode(unsigned int);
    FMOD_RESULT setMute(bool);
    FMOD_RESULT setPan(float, bool);
    FMOD_RESULT setPaused(bool);
    FMOD_RESULT setPosition(unsigned int, unsigned int);
    FMOD_RESULT setPriority(int);
    FMOD_RESULT setReverbProperties(FMOD_REVERB_CHANNELPROPERTIES const*);
    FMOD_RESULT setSpeakerLevels(FMOD_SPEAKER, float*, int, bool);
    FMOD_RESULT setSpeakerMix(float, float, float, float, float, float, float, float, bool);
    FMOD_RESULT setUserData(void*);
    FMOD_RESULT setVolume(float, bool);
    FMOD_RESULT stop();

    // our names
    SortedLinkedListNode mSortedNode; // in SystemI::mChannelSortedListHead, by how loud it is (updatePosition); +0xc
    int mIndex; // getIndex; +0x1c
    void *mUserData; // +0x20
    unsigned int mHandle; // its low half is read; +0x24
    SystemI *mSystem; // +0x28
    int mNumRealChannels; // +0x2c
    ChannelReal *mRealChannel[16]; // +0x30
    unsigned int mUnknown70; // setChannelInfo; +0x70
    unsigned int mFlags; // getPaused, getMute; +0x74
    int mUnknown78; // setInputChannelMix; +0x78
    int mPriority; // +0x7c
    char mUnknown80[0x84 - 0x80];
    LinkedListNode *mSyncPointCurrent; // the next of the sound's sync points; +0x84
    int mUnknown88; // +0x88
    ChannelGroupI *mChannelGroup; // +0x8c
    LinkedListNode mGroupNode; // in the group's list; +0x90
    float mFadeVolume; // the fade of its sound group; +0x9c
    float mFadeVolumeTarget; // updateSoundGroups; +0xa0
    unsigned int mDelayEnd; // +0xa4
    DSPClock mDSPClockStart; // delay type 1; +0xa8
    DSPClock mDSPClockEnd; // delay type 2; +0xb0
    float mVolume; // +0xb8
    float mFrequency; // +0xbc
    float mPan; // +0xc0
    float mSpeakerMix[8]; // +0xc4
    float mInputChannelMix[16]; // +0xe4
    float *mSpeakerLevels; // +0x124
    char mUnknown128[0x138 - 0x128];
    FMOD_VECTOR mPosition; // +0x138
    FMOD_VECTOR mVelocity; // +0x144
    char mUnknown150[0x154 - 0x150];
    float mMinDistance; // +0x154
    float mMaxDistance; // +0x158
    char mUnknown15C[0x160 - 0x15c];
    float mConeInsideAngle; // +0x160
    float mConeOutsideAngle; // +0x164
    float mConeOutsideVolume; // +0x168
    FMOD_VECTOR mConeOrientation; // +0x16c
    float mDirectOcclusion; // +0x178
    float mReverbOcclusion; // +0x17c
    char mUnknown180[0x188 - 0x180];
    FMOD_VECTOR *mRolloffPoints; // +0x188
    int mNumRolloffPoints; // +0x18c
    float mSpread; // +0x190
    float mPanLevel; // +0x194
    float mDopplerLevel; // +0x198
    FMOD_CHANNEL_CALLBACK mCallback[FMOD_CHANNEL_CALLBACKTYPE_MAX]; // +0x19c
    int mCallbackCommand[FMOD_CHANNEL_CALLBACKTYPE_MAX]; // +0x1a8
    char mUnknown1B4[0x1b8 - 0x1b4];
};
}

#endif
