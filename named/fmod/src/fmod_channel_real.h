// fmod_channel_real.h -- The voice that a channel plays through.
#ifndef FMOD_CHANNEL_REAL_H
#define FMOD_CHANNEL_REAL_H

#include "fmod.hpp"
#include "fmod_linkedlist.h"

namespace FMOD
{
class ChannelGroupI;
class ChannelI;
class DSPI;
class Output;
class SoundI;
class SystemI;

// 0x94 bytes: ChannelStream's second base stands there
class ChannelReal
{
public:
    ChannelReal();
    virtual FMOD_RESULT set2DFreqVolumePanFor3D();
    virtual bool isStream();
    virtual FMOD_RESULT moveChannelGroup(ChannelGroupI*, ChannelGroupI*);
    virtual ~ChannelReal();
    virtual FMOD_RESULT init(int, SystemI*, Output*, DSPI*);
    virtual FMOD_RESULT close();
    virtual FMOD_RESULT alloc();
    virtual FMOD_RESULT alloc(DSPI*);
    virtual FMOD_RESULT start();
    virtual FMOD_RESULT update(int);
    virtual FMOD_RESULT updateStream();
    virtual FMOD_RESULT stop(bool, bool);
    virtual FMOD_RESULT stop(bool, bool, bool);
    virtual FMOD_RESULT setPaused(bool);
    virtual FMOD_RESULT getPaused(bool*);
    virtual FMOD_RESULT setVolume(float);
    virtual FMOD_RESULT setFrequency(float);
    virtual FMOD_RESULT setPan(float, float);
    virtual FMOD_RESULT setDSPClockDelay();
    virtual FMOD_RESULT setSpeakerMix(float, float, float, float, float, float, float, float);
    virtual FMOD_RESULT setSpeakerLevels(int, float*, int);
    virtual FMOD_RESULT updateSpeakerLevels(float);
    virtual FMOD_RESULT setPosition(unsigned int, unsigned int);
    virtual FMOD_RESULT getPosition(unsigned int*, unsigned int);
    virtual FMOD_RESULT setLoopPoints(unsigned int, unsigned int);
    virtual FMOD_RESULT setLoopCount(int);
    virtual FMOD_RESULT set3DAttributes();
    virtual FMOD_RESULT set3DMinMaxDistance();
    virtual FMOD_RESULT set3DOcclusion(float, float);
    virtual FMOD_RESULT setReverbProperties(FMOD_REVERB_CHANNELPROPERTIES const*);
    virtual FMOD_RESULT getReverbProperties(FMOD_REVERB_CHANNELPROPERTIES*);
    virtual FMOD_RESULT isPlaying(bool*, bool);
    virtual FMOD_RESULT isVirtual(bool*);
    virtual FMOD_RESULT getSpectrum(float*, int, int, FMOD_DSP_FFT_WINDOW);
    virtual FMOD_RESULT getWaveData(float*, int, int);
    virtual FMOD_RESULT getDSPHead(DSPI**);
    virtual FMOD_RESULT setMode(unsigned int);

    // our names
    SystemI *mSystem; // +0x4
    char mUnknown08[0x54 - 0x8];
    ChannelI *mParent; // +0x54
    Output *mOutput; // +0x58
    SoundI *mSound; // ChannelI::getCurrentSound; +0x5c
    DSPI *mDSP; // ChannelI::getCurrentDSP; +0x60
    unsigned int mMode; // +0x64
    unsigned int mFlags; // +0x68
    int mIndex; // +0x6c
    char mUnknown70[0x78 - 0x70];
    int mLoopCount; // +0x78
    unsigned int mLoopStart; // +0x7c
    unsigned int mLoopLength; // +0x80
    char mUnknown84[0x94 - 0x84];
};
}

#endif
