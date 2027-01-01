// fmod.hpp -- FMOD Ex's public classes: the methods that the C interface calls.
#ifndef FMOD_HPP
#define FMOD_HPP

#include "fmod.h"

namespace FMOD
{
class Channel;
class ChannelGroup;
class DSP;
class DSPConnection;
class Geometry;
class Reverb;
class Sound;
class SoundGroup;
class System;

class Channel
{
public:
    FMOD_RESULT addDSP(DSP*, DSPConnection**);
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
    FMOD_RESULT getChannelGroup(ChannelGroup**);
    FMOD_RESULT getCurrentSound(Sound**);
    FMOD_RESULT getDSPHead(DSP**);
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
    FMOD_RESULT setChannelGroup(ChannelGroup*);
    FMOD_RESULT setDelay(FMOD_DELAYTYPE, unsigned int, unsigned int);
    FMOD_RESULT setFrequency(float);
    FMOD_RESULT setInputChannelMix(float*, int);
    FMOD_RESULT setLoopCount(int);
    FMOD_RESULT setLoopPoints(unsigned int, unsigned int, unsigned int, unsigned int);
    FMOD_RESULT setMode(unsigned int);
    FMOD_RESULT setMute(bool);
    FMOD_RESULT setPan(float);
    FMOD_RESULT setPaused(bool);
    FMOD_RESULT setPosition(unsigned int, unsigned int);
    FMOD_RESULT setPriority(int);
    FMOD_RESULT setReverbProperties(FMOD_REVERB_CHANNELPROPERTIES const*);
    FMOD_RESULT setSpeakerLevels(FMOD_SPEAKER, float*, int);
    FMOD_RESULT setSpeakerMix(float, float, float, float, float, float, float, float);
    FMOD_RESULT setUserData(void*);
    FMOD_RESULT setVolume(float);
    FMOD_RESULT stop();
};

class ChannelGroup
{
public:
    FMOD_RESULT addDSP(DSP*, DSPConnection**);
    FMOD_RESULT addGroup(ChannelGroup*);
    FMOD_RESULT get3DOcclusion(float*, float*);
    FMOD_RESULT getChannel(int, Channel**);
    FMOD_RESULT getDSPHead(DSP**);
    FMOD_RESULT getGroup(int, ChannelGroup**);
    FMOD_RESULT getMute(bool*);
    FMOD_RESULT getName(char*, int);
    FMOD_RESULT getNumChannels(int*);
    FMOD_RESULT getNumGroups(int*);
    FMOD_RESULT getParentGroup(ChannelGroup**);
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
    FMOD_RESULT set3DOcclusion(float, float);
    FMOD_RESULT setMute(bool);
    FMOD_RESULT setPaused(bool);
    FMOD_RESULT setPitch(float);
    FMOD_RESULT setUserData(void*);
    FMOD_RESULT setVolume(float);
    FMOD_RESULT stop();
};

class DSP
{
public:
    FMOD_RESULT addInput(DSP*, DSPConnection**);
    FMOD_RESULT disconnectAll(bool, bool);
    FMOD_RESULT disconnectFrom(DSP*);
    FMOD_RESULT getActive(bool*);
    FMOD_RESULT getBypass(bool*);
    FMOD_RESULT getDefaults(float*, float*, float*, int*);
    FMOD_RESULT getInfo(char*, unsigned int*, int*, int*, int*);
    FMOD_RESULT getInput(int, DSP**, DSPConnection**);
    FMOD_RESULT getNumInputs(int*);
    FMOD_RESULT getNumOutputs(int*);
    FMOD_RESULT getNumParameters(int*);
    FMOD_RESULT getOutput(int, DSP**, DSPConnection**);
    FMOD_RESULT getParameter(int, float*, char*, int);
    FMOD_RESULT getParameterInfo(int, char*, char*, char*, int, float*, float*);
    FMOD_RESULT getSystemObject(System**);
    FMOD_RESULT getType(FMOD_DSP_TYPE*);
    FMOD_RESULT getUserData(void**);
    FMOD_RESULT release();
    FMOD_RESULT remove();
    FMOD_RESULT reset();
    FMOD_RESULT setActive(bool);
    FMOD_RESULT setBypass(bool);
    FMOD_RESULT setDefaults(float, float, float, int);
    FMOD_RESULT setParameter(int, float);
    FMOD_RESULT setUserData(void*);
    FMOD_RESULT showConfigDialog(void*, bool);
    FMOD_RESULT setSpeakerActive(FMOD_SPEAKER, bool);
    FMOD_RESULT getSpeakerActive(FMOD_SPEAKER, bool*);
};

class DSPConnection
{
public:
    FMOD_RESULT getInput(DSP**);
    FMOD_RESULT getLevels(FMOD_SPEAKER, float*, int);
    FMOD_RESULT getMix(float*);
    FMOD_RESULT getOutput(DSP**);
    FMOD_RESULT setLevels(FMOD_SPEAKER, float*, int);
    FMOD_RESULT setMix(float);
    FMOD_RESULT setUserData(void*);
    FMOD_RESULT getUserData(void**);
};

class Geometry
{
public:
    FMOD_RESULT addPolygon(float, float, bool, int, FMOD_VECTOR const*, int*);
    FMOD_RESULT getActive(bool*);
    FMOD_RESULT getMaxPolygons(int*, int*);
    FMOD_RESULT getNumPolygons(int*);
    FMOD_RESULT getPolygonAttributes(int, float*, float*, bool*);
    FMOD_RESULT getPolygonNumVertices(int, int*);
    FMOD_RESULT getPolygonVertex(int, int, FMOD_VECTOR*);
    FMOD_RESULT getPosition(FMOD_VECTOR*);
    FMOD_RESULT getRotation(FMOD_VECTOR*, FMOD_VECTOR*);
    FMOD_RESULT getScale(FMOD_VECTOR*);
    FMOD_RESULT getUserData(void**);
    FMOD_RESULT release();
    FMOD_RESULT save(void*, int*);
    FMOD_RESULT setActive(bool);
    FMOD_RESULT setPolygonAttributes(int, float, float, bool);
    FMOD_RESULT setPolygonVertex(int, int, FMOD_VECTOR const*);
    FMOD_RESULT setPosition(FMOD_VECTOR const*);
    FMOD_RESULT setRotation(FMOD_VECTOR const*, FMOD_VECTOR const*);
    FMOD_RESULT setScale(FMOD_VECTOR const*);
    FMOD_RESULT setUserData(void*);
};

class Sound
{
public:
    FMOD_RESULT addSyncPoint(unsigned int, unsigned int, char const*, FMOD_SYNCPOINT**);
    FMOD_RESULT deleteSyncPoint(FMOD_SYNCPOINT*);
    FMOD_RESULT get3DConeSettings(float*, float*, float*);
    FMOD_RESULT get3DCustomRolloff(FMOD_VECTOR**, int*);
    FMOD_RESULT get3DMinMaxDistance(float*, float*);
    FMOD_RESULT getDefaults(float*, float*, float*, int*);
    FMOD_RESULT getFormat(FMOD_SOUND_TYPE*, FMOD_SOUND_FORMAT*, int*, int*);
    FMOD_RESULT getLength(unsigned int*, unsigned int);
    FMOD_RESULT getLoopCount(int*);
    FMOD_RESULT getLoopPoints(unsigned int*, unsigned int, unsigned int*, unsigned int);
    FMOD_RESULT getMode(unsigned int*);
    FMOD_RESULT getMusicChannelVolume(int, float*);
    FMOD_RESULT getMusicNumChannels(int*);
    FMOD_RESULT getName(char*, int);
    FMOD_RESULT getNumSubSounds(int*);
    FMOD_RESULT getNumSyncPoints(int*);
    FMOD_RESULT getNumTags(int*, int*);
    FMOD_RESULT getOpenState(FMOD_OPENSTATE*, unsigned int*, bool*);
    FMOD_RESULT getSoundGroup(SoundGroup**);
    FMOD_RESULT getSubSound(int, Sound**);
    FMOD_RESULT getSyncPoint(int, FMOD_SYNCPOINT**);
    FMOD_RESULT getSyncPointInfo(FMOD_SYNCPOINT*, char*, int, unsigned int*, unsigned int);
    FMOD_RESULT getSystemObject(System**);
    FMOD_RESULT getTag(char const*, int, FMOD_TAG*);
    FMOD_RESULT getUserData(void**);
    FMOD_RESULT getVariations(float*, float*, float*);
    FMOD_RESULT lock(unsigned int, unsigned int, void**, void**, unsigned int*, unsigned int*);
    FMOD_RESULT readData(void*, unsigned int, unsigned int*);
    FMOD_RESULT release();
    FMOD_RESULT seekData(unsigned int);
    FMOD_RESULT set3DConeSettings(float, float, float);
    FMOD_RESULT set3DCustomRolloff(FMOD_VECTOR*, int);
    FMOD_RESULT set3DMinMaxDistance(float, float);
    FMOD_RESULT setDefaults(float, float, float, int);
    FMOD_RESULT setLoopCount(int);
    FMOD_RESULT setLoopPoints(unsigned int, unsigned int, unsigned int, unsigned int);
    FMOD_RESULT setMode(unsigned int);
    FMOD_RESULT setMusicChannelVolume(int, float);
    FMOD_RESULT setSoundGroup(SoundGroup*);
    FMOD_RESULT setSubSound(int, Sound*);
    FMOD_RESULT setSubSoundSentence(int*, int);
    FMOD_RESULT setUserData(void*);
    FMOD_RESULT setVariations(float, float, float);
    FMOD_RESULT unlock(void*, void*, unsigned int, unsigned int);
};

class Reverb
{
public:
    FMOD_RESULT release();
    FMOD_RESULT set3DAttributes(FMOD_VECTOR const*, float, float);
    FMOD_RESULT get3DAttributes(FMOD_VECTOR*, float*, float*);
    FMOD_RESULT setProperties(FMOD_REVERB_PROPERTIES const*);
    FMOD_RESULT getProperties(FMOD_REVERB_PROPERTIES*);
    FMOD_RESULT setActive(bool);
    FMOD_RESULT getActive(bool*);
    FMOD_RESULT setUserData(void*);
    FMOD_RESULT getUserData(void**);
};

class SoundGroup
{
public:
    FMOD_RESULT getMaxAudible(int*);
    FMOD_RESULT getMaxAudibleBehavior(FMOD_SOUNDGROUP_BEHAVIOR*);
    FMOD_RESULT getMuteFadeSpeed(float*);
    FMOD_RESULT getName(char*, int);
    FMOD_RESULT getNumPlaying(int*);
    FMOD_RESULT getNumSounds(int*);
    FMOD_RESULT getSound(int, Sound**);
    FMOD_RESULT getSystemObject(System**);
    FMOD_RESULT getUserData(void**);
    FMOD_RESULT getVolume(float*);
    FMOD_RESULT release();
    FMOD_RESULT setMaxAudible(int);
    FMOD_RESULT setMaxAudibleBehavior(FMOD_SOUNDGROUP_BEHAVIOR);
    FMOD_RESULT setMuteFadeSpeed(float);
    FMOD_RESULT setUserData(void*);
    FMOD_RESULT setVolume(float);
    FMOD_RESULT stop();
};

class System
{
public:
    FMOD_RESULT addDSP(DSP*, DSPConnection**);
    FMOD_RESULT attachFileSystem(FMOD_RESULT (*)(char const*, int, unsigned int*, void**, void**), FMOD_RESULT (*)(void*, void*), FMOD_RESULT (*)(void*, void*, unsigned int, unsigned int*, void*), FMOD_RESULT (*)(void*, unsigned int, void*));
    FMOD_RESULT close();
    FMOD_RESULT createChannelGroup(char const*, ChannelGroup**);
    FMOD_RESULT createCodec(FMOD_CODEC_DESCRIPTION*);
    FMOD_RESULT createDSP(FMOD_DSP_DESCRIPTION*, DSP**);
    FMOD_RESULT createDSPByIndex(int, DSP**);
    FMOD_RESULT createDSPByType(FMOD_DSP_TYPE, DSP**);
    FMOD_RESULT createGeometry(int, int, Geometry**);
    FMOD_RESULT createReverb(Reverb**);
    FMOD_RESULT createSound(char const*, unsigned int, FMOD_CREATESOUNDEXINFO*, Sound**);
    FMOD_RESULT createSoundGroup(char const*, SoundGroup**);
    FMOD_RESULT createStream(char const*, unsigned int, FMOD_CREATESOUNDEXINFO*, Sound**);
    FMOD_RESULT get3DListenerAttributes(int, FMOD_VECTOR*, FMOD_VECTOR*, FMOD_VECTOR*, FMOD_VECTOR*);
    FMOD_RESULT get3DNumListeners(int*);
    FMOD_RESULT get3DSettings(float*, float*, float*);
    FMOD_RESULT get3DSpeakerPosition(FMOD_SPEAKER, float*, float*, bool*);
    FMOD_RESULT getAdvancedSettings(FMOD_ADVANCEDSETTINGS*);
    FMOD_RESULT getCDROMDriveName(int, char*, int, char*, int, char*, int);
    FMOD_RESULT getCPUUsage(float*, float*, float*, float*);
    FMOD_RESULT getChannel(int, Channel**);
    FMOD_RESULT getChannelsPlaying(int*);
    FMOD_RESULT getDSPBufferSize(unsigned int*, int*);
    FMOD_RESULT getDSPClock(unsigned int*, unsigned int*);
    FMOD_RESULT getDSPHead(DSP**);
    FMOD_RESULT getDriver(int*);
    FMOD_RESULT getDriverCaps(int, unsigned int*, int*, int*, FMOD_SPEAKERMODE*);
    FMOD_RESULT getDriverInfo(int, char*, int, FMOD_GUID*);
    FMOD_RESULT getGeometrySettings(float*);
    FMOD_RESULT getHardwareChannels(int*, int*, int*);
    FMOD_RESULT getMasterChannelGroup(ChannelGroup**);
    FMOD_RESULT getMasterSoundGroup(SoundGroup**);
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
    FMOD_RESULT getReverbAmbientProperties(FMOD_REVERB_PROPERTIES*);
    FMOD_RESULT getReverbProperties(FMOD_REVERB_PROPERTIES*);
    FMOD_RESULT getSoftwareChannels(int*);
    FMOD_RESULT getSoftwareFormat(int*, FMOD_SOUND_FORMAT*, int*, int*, FMOD_DSP_RESAMPLER*, int*);
    FMOD_RESULT getSoundRAM(int*, int*, int*);
    FMOD_RESULT getSpeakerMode(FMOD_SPEAKERMODE*);
    FMOD_RESULT getSpectrum(float*, int, int, FMOD_DSP_FFT_WINDOW);
    FMOD_RESULT getStreamBufferSize(unsigned int*, unsigned int*);
    FMOD_RESULT getUserData(void**);
    FMOD_RESULT getVersion(unsigned int*);
    FMOD_RESULT getWaveData(float*, int, int);
    FMOD_RESULT init(int, unsigned int, void*);
    FMOD_RESULT isRecording(bool*);
    FMOD_RESULT loadGeometry(void const*, int, Geometry**);
    FMOD_RESULT loadPlugin(char const*, FMOD_PLUGINTYPE*, int*);
    FMOD_RESULT lockDSP();
    FMOD_RESULT playDSP(FMOD_CHANNELINDEX, DSP*, bool, Channel**);
    FMOD_RESULT playSound(FMOD_CHANNELINDEX, Sound*, bool, Channel**);
    FMOD_RESULT recordStart(Sound*, bool);
    FMOD_RESULT recordStop();
    FMOD_RESULT release();
    FMOD_RESULT set3DListenerAttributes(int, FMOD_VECTOR const*, FMOD_VECTOR const*, FMOD_VECTOR const*, FMOD_VECTOR const*);
    FMOD_RESULT set3DNumListeners(int);
    FMOD_RESULT set3DRolloffCallback(float (*)(FMOD_CHANNEL*, float));
    FMOD_RESULT set3DSettings(float, float, float);
    FMOD_RESULT set3DSpeakerPosition(FMOD_SPEAKER, float, float, bool);
    FMOD_RESULT setAdvancedSettings(FMOD_ADVANCEDSETTINGS*);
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
    FMOD_RESULT setReverbAmbientProperties(FMOD_REVERB_PROPERTIES*);
    FMOD_RESULT setReverbProperties(FMOD_REVERB_PROPERTIES const*);
    FMOD_RESULT setSoftwareChannels(int);
    FMOD_RESULT setSoftwareFormat(int, FMOD_SOUND_FORMAT, int, int, FMOD_DSP_RESAMPLER);
    FMOD_RESULT setSpeakerMode(FMOD_SPEAKERMODE);
    FMOD_RESULT setStreamBufferSize(unsigned int, unsigned int);
    FMOD_RESULT setUserData(void*);
    FMOD_RESULT unloadPlugin(FMOD_PLUGINTYPE, int);
    FMOD_RESULT unlockDSP();
    FMOD_RESULT update();
    FMOD_RESULT setCallback(FMOD_RESULT (*)(FMOD_SYSTEM*, FMOD_SYSTEM_CALLBACKTYPE, void*, void*));
};
}

#endif
