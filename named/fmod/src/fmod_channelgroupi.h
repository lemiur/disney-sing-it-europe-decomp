// fmod_channelgroupi.h -- FMOD
#ifndef FMOD_CHANNELGROUPI_H
#define FMOD_CHANNELGROUPI_H

#include "fmod.hpp"
#include "fmod_linkedlist.h"

namespace FMOD
{
class DSPI;
class DSPConnectionI;
class ChannelI;
class SystemI;
class ChannelGroupI : public LinkedListNode // 0x5c bytes (createChannelGroup)
{
public:
    static FMOD_RESULT validate(ChannelGroup *channelgroup, ChannelGroupI **channelgroupi);
    FMOD_RESULT addDSP(DSPI*, DSPConnectionI**);
    FMOD_RESULT addGroup(ChannelGroupI*);
    FMOD_RESULT get3DOcclusion(float*, float*);
    FMOD_RESULT getChannel(int, Channel**);
    FMOD_RESULT getDSPHead(DSPI**);
    FMOD_RESULT getGroup(int, ChannelGroupI**);
    FMOD_RESULT getMute(bool*);
    FMOD_RESULT getName(char*, int);
    FMOD_RESULT getNumChannels(int*);
    FMOD_RESULT getNumGroups(int*);
    FMOD_RESULT getParentGroup(ChannelGroupI**);
    FMOD_RESULT getPaused(bool*);
    FMOD_RESULT getPitch(float*);
    FMOD_RESULT getSpectrum(float*, int, int, FMOD_DSP_FFT_WINDOW);
    FMOD_RESULT getSystemObject(System**);
    FMOD_RESULT getUserData(void**);
    FMOD_RESULT getVolume(float*);
    FMOD_RESULT getWaveData(float*, int, int);
    FMOD_RESULT override3DAttributes(FMOD_VECTOR const*, FMOD_VECTOR const*);
    FMOD_RESULT overrideFrequency(float);
    FMOD_RESULT overridePan(float);
    FMOD_RESULT overrideReverbProperties(FMOD_REVERB_CHANNELPROPERTIES const*);
    FMOD_RESULT overrideSpeakerMix(float, float, float, float, float, float, float, float);
    FMOD_RESULT overrideVolume(float);
    FMOD_RESULT release();
    FMOD_RESULT releaseInternal();
    FMOD_RESULT set3DOcclusion(float, float);
    FMOD_RESULT set3DOcclusionInternal();
    FMOD_RESULT setMute(bool, bool);
    FMOD_RESULT setPaused(bool, bool);
    FMOD_RESULT setPitch(float);
    FMOD_RESULT setPitchInternal();
    FMOD_RESULT setUserData(void*);
    FMOD_RESULT setVolume(float);
    FMOD_RESULT setVolumeInternal();
    FMOD_RESULT stop();

    // our names
    SystemI *mSystem; // +0xc
    DSPI *mDSPHead; // +0x10
    char mUnknown14[0x18 - 0x14];
    void *mUserData; // +0x18
    ChannelGroupI *mParentGroup; // +0x1c
    ChannelGroupI *mGroupHead; // +0x20
    LinkedListNode mChannelHead; // the channels' mGroupNode; +0x24
    int mNumChannels; // +0x30
    char *mName; // +0x34
    float mVolume; // +0x38
    float mRealVolume; // with the parent's; +0x3c
    float mDirectOcclusion; // +0x40
    float mReverbOcclusion; // +0x44
    float mRealDirectOcclusion; // +0x48
    float mRealReverbOcclusion; // +0x4c
    float mPitch; // +0x50
    float mRealPitch; // +0x54
    bool mMute; // +0x58
    bool mPaused; // +0x59
};
}

#endif
