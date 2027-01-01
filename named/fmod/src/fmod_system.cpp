// fmod_system.cpp -- The public System: each method finds the object behind the handle and asks it.
#include "fmod_systemi.h"

using namespace FMOD;

/*
================
System::release
================
*/
FMOD_RESULT System::release()
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->release();
}

/*
================
System::setOutput
================
*/
FMOD_RESULT System::setOutput(FMOD_OUTPUTTYPE output)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->setOutput(output);
}

/*
================
System::getOutput
================
*/
FMOD_RESULT System::getOutput(FMOD_OUTPUTTYPE *output)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getOutput(output);
}

/*
================
System::getNumDrivers
================
*/
FMOD_RESULT System::getNumDrivers(int *numdrivers)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getNumDrivers(numdrivers);
}

/*
================
System::getDriverInfo
================
*/
FMOD_RESULT System::getDriverInfo(int id, char *name, int namelen, FMOD_GUID *guid)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getDriverInfo(id, name, namelen, guid);
}

/*
================
System::getDriverCaps
================
*/
FMOD_RESULT System::getDriverCaps(int id, unsigned int *caps, int *minfrequency, int *maxfrequency, FMOD_SPEAKERMODE *controlpanelspeakermode)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getDriverCaps(id, caps, minfrequency, maxfrequency, controlpanelspeakermode);
}

/*
================
System::setDriver
================
*/
FMOD_RESULT System::setDriver(int driver)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->setDriver(driver);
}

/*
================
System::getDriver
================
*/
FMOD_RESULT System::getDriver(int *driver)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getDriver(driver);
}

/*
================
System::setHardwareChannels
================
*/
FMOD_RESULT System::setHardwareChannels(int min2d, int max2d, int min3d, int max3d)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->setHardwareChannels(min2d, max2d, min3d, max3d);
}

/*
================
System::setSoftwareChannels
================
*/
FMOD_RESULT System::setSoftwareChannels(int numsoftwarechannels)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->setSoftwareChannels(numsoftwarechannels);
}

/*
================
System::getSoftwareChannels
================
*/
FMOD_RESULT System::getSoftwareChannels(int *numsoftwarechannels)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getSoftwareChannels(numsoftwarechannels);
}

/*
================
System::setSoftwareFormat
================
*/
FMOD_RESULT System::setSoftwareFormat(int samplerate, FMOD_SOUND_FORMAT format, int numoutputchannels, int maxinputchannels, FMOD_DSP_RESAMPLER resamplemethod)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->setSoftwareFormat(samplerate, format, numoutputchannels, maxinputchannels, resamplemethod);
}

/*
================
System::getSoftwareFormat
================
*/
FMOD_RESULT System::getSoftwareFormat(int *samplerate, FMOD_SOUND_FORMAT *format, int *numoutputchannels, int *maxinputchannels, FMOD_DSP_RESAMPLER *resamplemethod, int *bits)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getSoftwareFormat(samplerate, format, numoutputchannels, maxinputchannels, resamplemethod, bits);
}

/*
================
System::setDSPBufferSize
================
*/
FMOD_RESULT System::setDSPBufferSize(unsigned int bufferlength, int numbuffers)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->setDSPBufferSize(bufferlength, numbuffers);
}

/*
================
System::getDSPBufferSize
================
*/
FMOD_RESULT System::getDSPBufferSize(unsigned int *bufferlength, int *numbuffers)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getDSPBufferSize(bufferlength, numbuffers);
}

/*
================
System::setFileSystem
================
*/
FMOD_RESULT System::setFileSystem(FMOD_RESULT (*useropen)(char const*, int, unsigned int*, void**, void**), FMOD_RESULT (*userclose)(void*, void*), FMOD_RESULT (*userread)(void*, void*, unsigned int, unsigned int*, void*), FMOD_RESULT (*userseek)(void*, unsigned int, void*), int blockalign)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->setFileSystem(useropen, userclose, userread, userseek, blockalign);
}

/*
================
System::attachFileSystem
================
*/
FMOD_RESULT System::attachFileSystem(FMOD_RESULT (*useropen)(char const*, int, unsigned int*, void**, void**), FMOD_RESULT (*userclose)(void*, void*), FMOD_RESULT (*userread)(void*, void*, unsigned int, unsigned int*, void*), FMOD_RESULT (*userseek)(void*, unsigned int, void*))
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->attachFileSystem(useropen, userclose, userread, userseek);
}

/*
================
System::setAdvancedSettings
================
*/
FMOD_RESULT System::setAdvancedSettings(FMOD_ADVANCEDSETTINGS *settings)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->setAdvancedSettings(settings);
}

/*
================
System::getAdvancedSettings
================
*/
FMOD_RESULT System::getAdvancedSettings(FMOD_ADVANCEDSETTINGS *settings)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getAdvancedSettings(settings);
}

/*
================
System::setSpeakerMode
================
*/
FMOD_RESULT System::setSpeakerMode(FMOD_SPEAKERMODE speakermode)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->setSpeakerMode(speakermode);
}

/*
================
System::setCallback
================
*/
FMOD_RESULT System::setCallback(FMOD_RESULT (*callback)(FMOD_SYSTEM*, FMOD_SYSTEM_CALLBACKTYPE, void*, void*))
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->setCallback(callback);
}

/*
================
System::setPluginPath
================
*/
FMOD_RESULT System::setPluginPath(char const *path)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->setPluginPath(path);
}

/*
================
System::loadPlugin
================
*/
FMOD_RESULT System::loadPlugin(char const *filename, FMOD_PLUGINTYPE *plugintype, int *index)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->loadPlugin(filename, plugintype, index);
}

/*
================
System::getNumPlugins
================
*/
FMOD_RESULT System::getNumPlugins(FMOD_PLUGINTYPE plugintype, int *numplugins)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getNumPlugins(plugintype, numplugins);
}

/*
================
System::getPluginInfo
================
*/
FMOD_RESULT System::getPluginInfo(FMOD_PLUGINTYPE plugintype, int index, char *name, int namelen, unsigned int *version)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getPluginInfo(plugintype, index, name, namelen, version);
}

/*
================
System::unloadPlugin
================
*/
FMOD_RESULT System::unloadPlugin(FMOD_PLUGINTYPE plugintype, int index)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->unloadPlugin(plugintype, index);
}

/*
================
System::setOutputByPlugin
================
*/
FMOD_RESULT System::setOutputByPlugin(int index)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->setOutputByPlugin(index);
}

/*
================
System::getOutputByPlugin
================
*/
FMOD_RESULT System::getOutputByPlugin(int *index)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getOutputByPlugin(index);
}

/*
================
System::createCodec
================
*/
FMOD_RESULT System::createCodec(FMOD_CODEC_DESCRIPTION *description)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->createCodec(description);
}

/*
================
System::init
================
*/
FMOD_RESULT System::init(int maxchannels, unsigned int flags, void *extradriverdata)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->init(maxchannels, flags, extradriverdata);
}

/*
================
System::close
================
*/
FMOD_RESULT System::close()
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->close();
}

/*
================
System::update
================
*/
FMOD_RESULT System::update()
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->update();
}

/*
================
System::set3DSettings
================
*/
FMOD_RESULT System::set3DSettings(float dopplerscale, float distancefactor, float rolloffscale)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->set3DSettings(dopplerscale, distancefactor, rolloffscale);
}

/*
================
System::get3DSettings
================
*/
FMOD_RESULT System::get3DSettings(float *dopplerscale, float *distancefactor, float *rolloffscale)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->get3DSettings(dopplerscale, distancefactor, rolloffscale);
}

/*
================
System::set3DNumListeners
================
*/
FMOD_RESULT System::set3DNumListeners(int numlisteners)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->set3DNumListeners(numlisteners);
}

/*
================
System::get3DNumListeners
================
*/
FMOD_RESULT System::get3DNumListeners(int *numlisteners)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->get3DNumListeners(numlisteners);
}

/*
================
System::set3DListenerAttributes
================
*/
FMOD_RESULT System::set3DListenerAttributes(int listener, FMOD_VECTOR const *pos, FMOD_VECTOR const *vel, FMOD_VECTOR const *forward, FMOD_VECTOR const *up)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->set3DListenerAttributes(listener, pos, vel, forward, up);
}

/*
================
System::get3DListenerAttributes
================
*/
FMOD_RESULT System::get3DListenerAttributes(int listener, FMOD_VECTOR *pos, FMOD_VECTOR *vel, FMOD_VECTOR *forward, FMOD_VECTOR *up)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->get3DListenerAttributes(listener, pos, vel, forward, up);
}

/*
================
System::set3DRolloffCallback
================
*/
FMOD_RESULT System::set3DRolloffCallback(float (*callback)(FMOD_CHANNEL*, float))
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->set3DRolloffCallback(callback);
}

/*
================
System::set3DSpeakerPosition
================
*/
FMOD_RESULT System::set3DSpeakerPosition(FMOD_SPEAKER speaker, float x, float y, bool active)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->set3DSpeakerPosition(speaker, x, y, active);
}

/*
================
System::get3DSpeakerPosition
================
*/
FMOD_RESULT System::get3DSpeakerPosition(FMOD_SPEAKER speaker, float *x, float *y, bool *active)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->get3DSpeakerPosition(speaker, x, y, active);
}

/*
================
System::setStreamBufferSize
================
*/
FMOD_RESULT System::setStreamBufferSize(unsigned int filebuffersize, unsigned int filebuffersizetype)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->setStreamBufferSize(filebuffersize, filebuffersizetype);
}

/*
================
System::getStreamBufferSize
================
*/
FMOD_RESULT System::getStreamBufferSize(unsigned int *filebuffersize, unsigned int *filebuffersizetype)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getStreamBufferSize(filebuffersize, filebuffersizetype);
}

/*
================
System::getVersion
================
*/
FMOD_RESULT System::getVersion(unsigned int *version)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getVersion(version);
}

/*
================
System::getOutputHandle
================
*/
FMOD_RESULT System::getOutputHandle(void **handle)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getOutputHandle(handle);
}

/*
================
System::getChannelsPlaying
================
*/
FMOD_RESULT System::getChannelsPlaying(int *channels)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getChannelsPlaying(channels);
}

/*
================
System::getHardwareChannels
================
*/
FMOD_RESULT System::getHardwareChannels(int *num2d, int *num3d, int *total)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getHardwareChannels(num2d, num3d, total);
}

/*
================
System::getCPUUsage
================
*/
FMOD_RESULT System::getCPUUsage(float *dsp, float *stream, float *update, float *total)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getCPUUsage(dsp, stream, update, total);
}

/*
================
System::getSoundRAM
================
*/
FMOD_RESULT System::getSoundRAM(int *currentalloced, int *maxalloced, int *total)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getSoundRAM(currentalloced, maxalloced, total);
}

/*
================
System::getNumCDROMDrives
================
*/
FMOD_RESULT System::getNumCDROMDrives(int *numdrives)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getNumCDROMDrives(numdrives);
}

/*
================
System::getCDROMDriveName
================
*/
FMOD_RESULT System::getCDROMDriveName(int drive, char *drivename, int drivenamelen, char *scsiname, int scsinamelen, char *devicename, int devicenamelen)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getCDROMDriveName(drive, drivename, drivenamelen, scsiname, scsinamelen, devicename, devicenamelen);
}

/*
================
System::getSpectrum
================
*/
FMOD_RESULT System::getSpectrum(float *spectrumarray, int numvalues, int channeloffset, FMOD_DSP_FFT_WINDOW windowtype)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getSpectrum(spectrumarray, numvalues, channeloffset, windowtype);
}

/*
================
System::getWaveData
================
*/
FMOD_RESULT System::getWaveData(float *wavearray, int numvalues, int channeloffset)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getWaveData(wavearray, numvalues, channeloffset);
}

/*
================
System::createSound
================
*/
FMOD_RESULT System::createSound(char const *name_or_data, unsigned int mode, FMOD_CREATESOUNDEXINFO *exinfo, Sound **sound)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->createSound(name_or_data, mode, exinfo, (SoundI **)sound);
}

/*
================
System::createStream
================
*/
FMOD_RESULT System::createStream(char const *name_or_data, unsigned int mode, FMOD_CREATESOUNDEXINFO *exinfo, Sound **sound)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->createStream(name_or_data, mode, exinfo, (SoundI **)sound);
}

/*
================
System::createDSP
================
*/
FMOD_RESULT System::createDSP(FMOD_DSP_DESCRIPTION *description, DSP **dsp)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->createDSP(description, (DSPI **)dsp);
}

/*
================
System::createDSPByType
================
*/
FMOD_RESULT System::createDSPByType(FMOD_DSP_TYPE type, DSP **dsp)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->createDSPByType(type, (DSPI **)dsp);
}

/*
================
System::createDSPByIndex
================
*/
FMOD_RESULT System::createDSPByIndex(int index, DSP **dsp)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->createDSPByIndex(index, (DSPI **)dsp);
}

/*
================
System::createChannelGroup
================
*/
FMOD_RESULT System::createChannelGroup(char const *name, ChannelGroup **channelgroup)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->createChannelGroup(name, (ChannelGroupI **)channelgroup);
}

/*
================
System::createSoundGroup
================
*/
FMOD_RESULT System::createSoundGroup(char const *name, SoundGroup **soundgroup)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->createSoundGroup(name, (SoundGroupI **)soundgroup);
}

/*
================
System::createReverb
================
*/
FMOD_RESULT System::createReverb(Reverb **reverb)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->createReverb((ReverbI **)reverb);
}

/*
================
System::playSound
================
*/
FMOD_RESULT System::playSound(FMOD_CHANNELINDEX channelid, Sound *sound, bool paused, Channel **channel)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->playSound(channelid, (SoundI *)sound, paused, (ChannelI **)channel);
}

/*
================
System::playDSP
================
*/
FMOD_RESULT System::playDSP(FMOD_CHANNELINDEX channelid, DSP *dsp, bool paused, Channel **channel)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->playDSP(channelid, (DSPI *)dsp, paused, (ChannelI **)channel);
}

/*
================
System::getChannel
================
*/
FMOD_RESULT System::getChannel(int channelid, Channel **channel)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getChannel(channelid, (ChannelI **)channel);
}

/*
================
System::getMasterChannelGroup
================
*/
FMOD_RESULT System::getMasterChannelGroup(ChannelGroup **channelgroup)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getMasterChannelGroup((ChannelGroupI **)channelgroup);
}

/*
================
System::getMasterSoundGroup
================
*/
FMOD_RESULT System::getMasterSoundGroup(SoundGroup **soundgroup)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getMasterSoundGroup((SoundGroupI **)soundgroup);
}

/*
================
System::setReverbProperties
================
*/
FMOD_RESULT System::setReverbProperties(FMOD_REVERB_PROPERTIES const *prop)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->setReverbProperties(prop, false);
}

/*
================
System::getReverbProperties
================
*/
FMOD_RESULT System::getReverbProperties(FMOD_REVERB_PROPERTIES *prop)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getReverbProperties(prop);
}

/*
================
System::getDSPHead
================
*/
FMOD_RESULT System::getDSPHead(DSP **dsp)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getDSPHead((DSPI **)dsp);
}

/*
================
System::addDSP
================
*/
FMOD_RESULT System::addDSP(DSP *dsp, DSPConnection **connection)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->addDSP((DSPI *)dsp, (DSPConnectionI **)connection);
}

/*
================
System::lockDSP
================
*/
FMOD_RESULT System::lockDSP()
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->lockDSP();
}

/*
================
System::unlockDSP
================
*/
FMOD_RESULT System::unlockDSP()
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->unlockDSP();
}

/*
================
System::getDSPClock
================
*/
FMOD_RESULT System::getDSPClock(unsigned int *hi, unsigned int *lo)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getDSPClock(hi, lo);
}

/*
================
System::setRecordDriver
================
*/
FMOD_RESULT System::setRecordDriver(int driver)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->setRecordDriver(driver);
}

/*
================
System::getRecordDriver
================
*/
FMOD_RESULT System::getRecordDriver(int *driver)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getRecordDriver(driver);
}

/*
================
System::getRecordNumDrivers
================
*/
FMOD_RESULT System::getRecordNumDrivers(int *numdrivers)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getRecordNumDrivers(numdrivers);
}

/*
================
System::getRecordDriverInfo
================
*/
FMOD_RESULT System::getRecordDriverInfo(int id, char *name, int namelen, FMOD_GUID *guid)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getRecordDriverInfo(id, name, namelen, guid);
}

/*
================
System::getRecordDriverCaps
================
*/
FMOD_RESULT System::getRecordDriverCaps(int id, unsigned int *caps, int *minfrequency, int *maxfrequency)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getRecordDriverCaps(id, caps, minfrequency, maxfrequency);
}

/*
================
System::getRecordPosition
================
*/
FMOD_RESULT System::getRecordPosition(unsigned int *position)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getRecordPosition(position);
}

/*
================
System::recordStart
================
*/
FMOD_RESULT System::recordStart(Sound *sound, bool loop)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->recordStart((SoundI *)sound, loop);
}

/*
================
System::recordStop
================
*/
FMOD_RESULT System::recordStop()
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->recordStop();
}

/*
================
System::isRecording
================
*/
FMOD_RESULT System::isRecording(bool *recording)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->isRecording(recording);
}

/*
================
System::createGeometry
================
*/
FMOD_RESULT System::createGeometry(int maxpolygons, int maxvertices, Geometry **geometry)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->createGeometry(maxpolygons, maxvertices, (GeometryI **)geometry);
}

/*
================
System::setGeometrySettings
================
*/
FMOD_RESULT System::setGeometrySettings(float maxworldsize)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->setGeometrySettings(maxworldsize);
}

/*
================
System::getGeometrySettings
================
*/
FMOD_RESULT System::getGeometrySettings(float *maxworldsize)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getGeometrySettings(maxworldsize);
}

/*
================
System::loadGeometry
================
*/
FMOD_RESULT System::loadGeometry(void const *data, int datasize, Geometry **geometry)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->loadGeometry(data, datasize, (GeometryI **)geometry);
}

/*
================
System::setNetworkProxy
================
*/
FMOD_RESULT System::setNetworkProxy(char const *proxy)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->setNetworkProxy(proxy);
}

/*
================
System::getNetworkProxy
================
*/
FMOD_RESULT System::getNetworkProxy(char *proxy, int proxylen)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getNetworkProxy(proxy, proxylen);
}

/*
================
System::setNetworkTimeout
================
*/
FMOD_RESULT System::setNetworkTimeout(int timeout)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->setNetworkTimeout(timeout);
}

/*
================
System::getNetworkTimeout
================
*/
FMOD_RESULT System::getNetworkTimeout(int *timeout)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getNetworkTimeout(timeout);
}

/*
================
System::setUserData
================
*/
FMOD_RESULT System::setUserData(void *userdata)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->setUserData(userdata);
}

/*
================
System::getUserData
================
*/
FMOD_RESULT System::getUserData(void **userdata)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getUserData(userdata);
}

/*
================
System::setReverbAmbientProperties
================
*/
FMOD_RESULT System::setReverbAmbientProperties(FMOD_REVERB_PROPERTIES *prop)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return FMOD_ERR_UNSUPPORTED;
}

/*
================
System::getReverbAmbientProperties
================
*/
FMOD_RESULT System::getReverbAmbientProperties(FMOD_REVERB_PROPERTIES *prop)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return FMOD_ERR_UNSUPPORTED;
}

/*
================
System::getSpeakerMode
================
*/
FMOD_RESULT System::getSpeakerMode(FMOD_SPEAKERMODE *speakermode)
{
    SystemI *systemi;
    FMOD_RESULT result = SystemI::validate(this, &systemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return systemi->getSpeakerMode(speakermode);
}
