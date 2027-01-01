// fmod_systemi.h -- FMOD
#ifndef FMOD_SYSTEMI_H
#define FMOD_SYSTEMI_H

#include "fmod.hpp"
#include "fmod_globals.h"
#include "fmod_geometryi.h"
#include "fmod_dsp_codecpool.h"
#include "fmod_channeli.h"
#include "fmod_channelgroupi.h"
#include "fmod_listener.h"
#include "fmod_soundgroupi.h"
#include "fmod_soundi.h"

namespace FMOD
{
class ChannelGroupI;
class DSPConnectionI;
class DSPI;
class GeometryI;
class ReverbI;
class SoundGroupI;
class Output;
class OutputEmulated;
class OutputSoftware;
class PluginFactory;

// our names; where a speaker stands. 0x1c bytes
struct SpeakerState
{
    FMOD_SPEAKER mSpeaker; // +0x0
    FMOD_VECTOR mPosition; // set3DSpeakerPosition sets x and z; +0x4
    char mUnknown10[0x18 - 0x10];
    bool mActive; // +0x18
};

class SystemI : public LinkedListNode
{
public:
    SystemI();

    static FMOD_RESULT validate(System *system, SystemI **systemi);
    FMOD_RESULT addDSP(DSPI*, DSPConnectionI**);
    FMOD_RESULT attachFileSystem(FMOD_RESULT (*)(char const*, int, unsigned int*, void**, void**), FMOD_RESULT (*)(void*, void*), FMOD_RESULT (*)(void*, void*, unsigned int, unsigned int*, void*), FMOD_RESULT (*)(void*, unsigned int, void*));
    FMOD_RESULT close();
    FMOD_RESULT createChannelGroup(char const*, ChannelGroupI**);
    FMOD_RESULT createCodec(FMOD_CODEC_DESCRIPTION*);
    FMOD_RESULT createDSP(FMOD_DSP_DESCRIPTION*, DSPI**);
    FMOD_RESULT createDSPByIndex(int, DSPI**);
    FMOD_RESULT createDSPByType(FMOD_DSP_TYPE, DSPI**);
    FMOD_RESULT createGeometry(int, int, GeometryI**);
    FMOD_RESULT createReverb(ReverbI**);
    FMOD_RESULT createSound(char const*, unsigned int, FMOD_CREATESOUNDEXINFO*, SoundI**);
    FMOD_RESULT createSoundGroup(char const*, SoundGroupI**);
    FMOD_RESULT createStream(char const*, unsigned int, FMOD_CREATESOUNDEXINFO*, SoundI**);
    FMOD_RESULT get3DListenerAttributes(int, FMOD_VECTOR*, FMOD_VECTOR*, FMOD_VECTOR*, FMOD_VECTOR*);
    FMOD_RESULT get3DNumListeners(int*);
    FMOD_RESULT get3DSettings(float*, float*, float*);
    FMOD_RESULT get3DSpeakerPosition(FMOD_SPEAKER, float*, float*, bool*);
    FMOD_RESULT getAdvancedSettings(FMOD_ADVANCEDSETTINGS*);
    FMOD_RESULT getCDROMDriveName(int, char*, int, char*, int, char*, int);
    FMOD_RESULT getCPUUsage(float*, float*, float*, float*);
    FMOD_RESULT getChannel(int, ChannelI**);
    FMOD_RESULT getChannelsPlaying(int*);
    FMOD_RESULT getDSPBufferSize(unsigned int*, int*);
    FMOD_RESULT getDSPClock(unsigned int*, unsigned int*);
    FMOD_RESULT getDSPHead(DSPI**);
    FMOD_RESULT getDriver(int*);
    FMOD_RESULT getDriverCaps(int, unsigned int*, int*, int*, FMOD_SPEAKERMODE*);
    FMOD_RESULT getDriverInfo(int, char*, int, FMOD_GUID*);
    FMOD_RESULT getGeometrySettings(float*);
    FMOD_RESULT getHardwareChannels(int*, int*, int*);
    FMOD_RESULT getMasterChannelGroup(ChannelGroupI**);
    FMOD_RESULT getMasterSoundGroup(SoundGroupI**);
    FMOD_RESULT getNetworkProxy(char*, int);
    FMOD_RESULT getNetworkTimeout(int*);
    FMOD_RESULT getNumCDROMDrives(int*);
    FMOD_RESULT getNumDrivers(int*);
    FMOD_RESULT getNumPlugins(FMOD_PLUGINTYPE, int*);
    FMOD_RESULT getOutput(FMOD_OUTPUTTYPE*);
    FMOD_RESULT getOutputByPlugin(int*);
    FMOD_RESULT getOutputHandle(void**);
    FMOD_RESULT getPluginInfo(FMOD_PLUGINTYPE, int, char*, int, unsigned int*);
    FMOD_RESULT getRecordDriver(int*);
    FMOD_RESULT getRecordDriverCaps(int, unsigned int*, int*, int*);
    FMOD_RESULT getRecordDriverInfo(int, char*, int, FMOD_GUID*);
    FMOD_RESULT getRecordNumDrivers(int*);
    FMOD_RESULT getRecordPosition(unsigned int*);
    FMOD_RESULT getReverbProperties(FMOD_REVERB_PROPERTIES*);
    FMOD_RESULT getSoftwareChannels(int*);
    FMOD_RESULT getSoftwareFormat(int*, FMOD_SOUND_FORMAT*, int*, int*, FMOD_DSP_RESAMPLER*, int*);
    FMOD_RESULT getSoundRAM(int*, int*, int*);
    FMOD_RESULT getSpeakerMode(FMOD_SPEAKERMODE *speakermode) // inline: no function of its own
    {
        if (!speakermode)
        {
            return FMOD_ERR_INVALID_PARAM;
        }
        *speakermode = mSpeakerMode;
        return FMOD_OK;
    }
    FMOD_RESULT getSpectrum(float*, int, int, FMOD_DSP_FFT_WINDOW);
    FMOD_RESULT getStreamBufferSize(unsigned int*, unsigned int*);
    FMOD_RESULT getUserData(void**);
    FMOD_RESULT getVersion(unsigned int*);
    FMOD_RESULT getWaveData(float*, int, int);
    FMOD_RESULT init(int, unsigned int, void*);
    FMOD_RESULT isRecording(bool*);
    FMOD_RESULT loadGeometry(void const*, int, GeometryI**);
    FMOD_RESULT loadPlugin(char const*, FMOD_PLUGINTYPE*, int*);
    FMOD_RESULT lockDSP();
    FMOD_RESULT playDSP(FMOD_CHANNELINDEX, DSPI*, bool, ChannelI**);
    FMOD_RESULT playSound(FMOD_CHANNELINDEX, SoundI*, bool, ChannelI**);
    FMOD_RESULT recordStart(SoundI*, bool);
    FMOD_RESULT recordStop();
    FMOD_RESULT release();
    FMOD_RESULT set3DListenerAttributes(int, FMOD_VECTOR const*, FMOD_VECTOR const*, FMOD_VECTOR const*, FMOD_VECTOR const*);
    FMOD_RESULT set3DNumListeners(int);
    FMOD_RESULT set3DRolloffCallback(float (*)(FMOD_CHANNEL*, float));
    FMOD_RESULT set3DSettings(float, float, float);
    FMOD_RESULT set3DSpeakerPosition(FMOD_SPEAKER, float, float, bool);
    FMOD_RESULT setAdvancedSettings(FMOD_ADVANCEDSETTINGS*);
    FMOD_RESULT setCallback(FMOD_RESULT (*)(FMOD_SYSTEM*, FMOD_SYSTEM_CALLBACKTYPE, void*, void*));
    FMOD_RESULT setDSPBufferSize(unsigned int, int);
    FMOD_RESULT setDriver(int);
    FMOD_RESULT setFileSystem(FMOD_RESULT (*)(char const*, int, unsigned int*, void**, void**), FMOD_RESULT (*)(void*, void*), FMOD_RESULT (*)(void*, void*, unsigned int, unsigned int*, void*), FMOD_RESULT (*)(void*, unsigned int, void*), int);
    FMOD_RESULT setGeometrySettings(float);
    FMOD_RESULT setHardwareChannels(int, int, int, int);
    FMOD_RESULT setNetworkProxy(char const*);
    FMOD_RESULT setNetworkTimeout(int);
    FMOD_RESULT setOutput(FMOD_OUTPUTTYPE);
    FMOD_RESULT setOutputByPlugin(int);
    FMOD_RESULT setPluginPath(char const*);
    FMOD_RESULT setRecordDriver(int);
    FMOD_RESULT setReverbProperties(FMOD_REVERB_PROPERTIES const*, bool);
    FMOD_RESULT setSoftwareChannels(int);
    FMOD_RESULT setSoftwareFormat(int, FMOD_SOUND_FORMAT, int, int, FMOD_DSP_RESAMPLER);
    FMOD_RESULT setSpeakerMode(FMOD_SPEAKERMODE);
    FMOD_RESULT setStreamBufferSize(unsigned int, unsigned int);
    FMOD_RESULT setUserData(void*);
    FMOD_RESULT unloadPlugin(FMOD_PLUGINTYPE, int);
    FMOD_RESULT unlockDSP();
    FMOD_RESULT update();

    // our names; 0x9d30 bytes (System_Create asks for them)
    char mUnknown0C[0x10 - 0xc];
    unsigned int mFileThreadID; // the thread that reads files; +0x10
    char mUnknown14[0x18 - 0x14];
    SoundI mSoundListHead; // +0x18
    int mNumChannels; // +0x148
    ChannelI *mChannel; // an array; +0x14c
    ChannelI mChannelUsedListHead; // +0x150
    ChannelI mChannelFreeListHead; // returnToFreeList; +0x308
    SortedLinkedListNode mChannelSortedListHead; // the channels' mSortedNode; +0x4c0
    Output *mOutput; // +0x4d0
    FMOD_OUTPUTTYPE mOutputType; // +0x4d4
    FMOD_SOUND_FORMAT mOutputFormat; // +0x4d8
    int mOutputRate; // +0x4dc
    int mOutputPluginIndex; // +0x4e0
    int mMaxInputChannels; // +0x4e4
    int mNumOutputChannels; // +0x4e8
    int mSelectedDriver; // +0x4ec
    OutputEmulated *mOutputEmulated; // +0x4f0
    char mUnknown4F4[0x4f8 - 0x4f4];
    unsigned int mDSPBufferLength; // +0x4f8
    unsigned int mDSPTotalBufferLength; // the length of a buffer times their number; +0x4fc
    char mUnknown500[0x1148 - 0x500];
    DSPI *mDSPHead; // +0x1148
    char mUnknown114C[0x1150 - 0x114c];
    char mDSPTimeStamp[0x38]; // a TimeStamp; +0x1150
    char mUnknown1188[0x91d0 - 0x1188];
    OutputSoftware *mOutputSoftware; // +0x91d0
    char mUnknown91D4[0x91d8 - 0x91d4];
    DSPClock mDSPClock; // getDSPClock; +0x91d8
    Listener mListener[4]; // +0x91e0
    int mNumListeners; // +0x93a0
    float mDistanceFactor; // +0x93a4
    float mRolloffScale; // +0x93a8
    float mDopplerScale; // +0x93ac
    FMOD_3D_ROLLOFFCALLBACK mRolloffCallback; // +0x93b0
    PluginFactory *mPluginFactory; // +0x93b4
    char mPluginPath[256]; // +0x93b8
    unsigned int mCodecHandle[3]; // what registerCodec gives for FSB and VAG, Wav, MPEG; +0x94b8
    FMOD_ADVANCEDSETTINGS mAdvancedSettings; // +0x94c4
    char mUnknown9504[0x9508 - 0x9504];
    void *mUserData; // +0x9508
    char mUpdateTimeStamp[0x38]; // a TimeStamp; +0x950c
    unsigned int mLastUpdateTime; // +0x9544
    int mIndex; // 1 to 15; +0x9548
    int mNumSoftwareChannels; // +0x954c
    int mMinHardwareChannels2D; // +0x9550
    int mMaxHardwareChannels2D; // +0x9554
    int mMinHardwareChannels3D; // +0x9558
    int mMaxHardwareChannels3D; // +0x955c
    char mUnknown9560[0x9568 - 0x9560];
    ChannelGroupI *mMasterChannelGroup; // +0x9568
    ChannelGroupI mChannelGroupHead; // +0x956c
    SoundGroupI *mMasterSoundGroup; // +0x95c8
    LinkedListNode mSoundGroupHead; // updateSoundGroups; +0x95cc
    LinkedListNode mUnknownNode95D8; // createSoundGroup, updateSoundGroups; +0x95d8
    FMOD_DSP_RESAMPLER mResampleMethod; // +0x95e4
    char mUnknown95E8[0x95f8 - 0x95e8];
    FMOD_FILE_OPENCALLBACK mUserFileOpen; // +0x95f8
    FMOD_FILE_CLOSECALLBACK mUserFileClose; // +0x95fc
    FMOD_FILE_READCALLBACK mUserFileRead; // +0x9600
    FMOD_FILE_SEEKCALLBACK mUserFileSeek; // +0x9604
    char mUnknown9608[0x9610 - 0x9608];
    unsigned int mStreamBufferSize; // +0x9610
    unsigned int mStreamBufferSizeType; // +0x9614
    FMOD_SPEAKERMODE mSpeakerMode; // +0x9618
    SpeakerState mSpeaker[FMOD_SPEAKER_MAX]; // +0x961c
    SpeakerState *mSpeakerList[FMOD_SPEAKER_MAX]; // sortSpeakerList; +0x96fc
    LinkedListNode mChannelStreamHead; // updateStreams; +0x971c
    LinkedListNode *mStreamCurrent; // +0x9728
    LinkedListNode *mStreamNext; // +0x972c
    LinkedListNode mSoundStreamHead; // +0x9730
    char mStreamThread[0x9860 - 0x973c]; // a Thread; +0x973c
    bool mStreamThreadActive; // +0x9860
    FMOD_OS_CRITICALSECTION *mUnknown9864; // +0x9864
    FMOD_OS_CRITICALSECTION *mStreamUpdateCrit; // +0x9868
    FMOD_OS_CRITICALSECTION *mStreamListCrit; // +0x986c
    char mStreamTimeStamp[0x38]; // a TimeStamp; +0x9870
    char mUnknown98A8[0x99b8 - 0x98a8];
    DSPCodecPool mADPCMCodecPool; // +0x99b8
    GeometryI *mGeometryList; // +0x9ac8
    GeometryMgr mGeometryMgr; // our name; +0x9acc
    char mReverb[0x24c]; // a ReverbI; +0x9ae4
};
}

// our name: a SystemI starts with its list node, and a System handle is its address

/*
================
FMOD_IsSystem
================
*/
inline int FMOD_IsSystem(const FMOD::System *system)
{
    return FMOD::gGlobal->mSystemHead->exists(reinterpret_cast<const FMOD::LinkedListNode *>(system));
}

#endif
