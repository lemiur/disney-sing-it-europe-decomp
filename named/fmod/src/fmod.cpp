// fmod.cpp -- The C interface: each function checks the handle and calls the method of the object.
#include <string.h>

#include "fmod.hpp"
#include "fmod_memory.h"
#include "fmod_systemi.h"

using namespace FMOD;

extern "C" FMOD_RESULT FMOD_System_Create(FMOD_SYSTEM **system)
{
    if (!system)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    SystemI *sys = FMOD_Object_Calloc(249, SystemI);
    *system = (FMOD_SYSTEM *)sys;
    if (!sys)
    {
        return FMOD_ERR_MEMORY;
    }

    // give it the first number that no other system has
    bool used[16];
    int i;

    memset(used, 0, sizeof(used));

    for (LinkedListNode *node = gGlobal->mSystemHead->mNodeNext; node != gGlobal->mSystemHead; node = node->mNodeNext)
    {
        used[static_cast<SystemI *>(node)->mIndex - 1] = true;
    }

    for (i = 0; i < 15; i++)
    {
        if (!used[i])
        {
            sys->mIndex = i + 1;
            break;
        }
    }

    if (i == 15)
    {
        FMOD_Memory_Free(274, sys);
        return FMOD_ERR_MEMORY;
    }

    sys->addAfter(gGlobal->mSystemHead);

    return FMOD_OK;
}

extern "C" FMOD_RESULT FMOD_System_Release(FMOD_SYSTEM *system)
{
    FMOD_RESULT result = ((System *)system)->release();
    if (result != FMOD_OK)
    {
        return result;
    }

    return FMOD_OK;
}

extern "C" FMOD_RESULT FMOD_System_SetOutput(FMOD_SYSTEM *system, FMOD_OUTPUTTYPE output)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->setOutput(output);
}

extern "C" FMOD_RESULT FMOD_System_GetOutput(FMOD_SYSTEM *system, FMOD_OUTPUTTYPE *output)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getOutput(output);
}

extern "C" FMOD_RESULT FMOD_System_GetNumDrivers(FMOD_SYSTEM *system, int *numdrivers)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getNumDrivers(numdrivers);
}

extern "C" FMOD_RESULT FMOD_System_GetDriverInfo(FMOD_SYSTEM *system, int id, char *name, int namelen, FMOD_GUID *guid)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getDriverInfo(id, name, namelen, guid);
}

extern "C" FMOD_RESULT FMOD_System_GetDriverCaps(FMOD_SYSTEM *system, int id, FMOD_CAPS *caps, int *minfrequency, int *maxfrequency, FMOD_SPEAKERMODE *controlpanelspeakermode)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getDriverCaps(id, caps, minfrequency, maxfrequency, controlpanelspeakermode);
}

extern "C" FMOD_RESULT FMOD_System_SetDriver(FMOD_SYSTEM *system, int driver)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->setDriver(driver);
}

extern "C" FMOD_RESULT FMOD_System_GetDriver(FMOD_SYSTEM *system, int *driver)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getDriver(driver);
}

extern "C" FMOD_RESULT FMOD_System_SetHardwareChannels(FMOD_SYSTEM *system, int min2d, int max2d, int min3d, int max3d)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->setHardwareChannels(min2d, max2d, min3d, max3d);
}

extern "C" FMOD_RESULT FMOD_System_SetSoftwareChannels(FMOD_SYSTEM *system, int numsoftwarechannels)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->setSoftwareChannels(numsoftwarechannels);
}

extern "C" FMOD_RESULT FMOD_System_GetSoftwareChannels(FMOD_SYSTEM *system, int *numsoftwarechannels)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getSoftwareChannels(numsoftwarechannels);
}

extern "C" FMOD_RESULT FMOD_System_SetSoftwareFormat(FMOD_SYSTEM *system, int samplerate, FMOD_SOUND_FORMAT format, int numoutputchannels, int maxinputchannels, FMOD_DSP_RESAMPLER resamplemethod)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->setSoftwareFormat(samplerate, format, numoutputchannels, maxinputchannels, resamplemethod);
}

extern "C" FMOD_RESULT FMOD_System_GetSoftwareFormat(FMOD_SYSTEM *system, int *samplerate, FMOD_SOUND_FORMAT *format, int *numoutputchannels, int *maxinputchannels, FMOD_DSP_RESAMPLER *resamplemethod, int *bits)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getSoftwareFormat(samplerate, format, numoutputchannels, maxinputchannels, resamplemethod, bits);
}

extern "C" FMOD_RESULT FMOD_System_SetDSPBufferSize(FMOD_SYSTEM *system, unsigned int bufferlength, int numbuffers)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->setDSPBufferSize(bufferlength, numbuffers);
}

extern "C" FMOD_RESULT FMOD_System_GetDSPBufferSize(FMOD_SYSTEM *system, unsigned int *bufferlength, int *numbuffers)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getDSPBufferSize(bufferlength, numbuffers);
}

extern "C" FMOD_RESULT FMOD_System_SetFileSystem(FMOD_SYSTEM *system, FMOD_FILE_OPENCALLBACK useropen, FMOD_FILE_CLOSECALLBACK userclose, FMOD_FILE_READCALLBACK userread, FMOD_FILE_SEEKCALLBACK userseek, int blockalign)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->setFileSystem(useropen, userclose, userread, userseek, blockalign);
}

extern "C" FMOD_RESULT FMOD_System_AttachFileSystem(FMOD_SYSTEM *system, FMOD_FILE_OPENCALLBACK useropen, FMOD_FILE_CLOSECALLBACK userclose, FMOD_FILE_READCALLBACK userread, FMOD_FILE_SEEKCALLBACK userseek)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->attachFileSystem(useropen, userclose, userread, userseek);
}

extern "C" FMOD_RESULT FMOD_System_SetAdvancedSettings(FMOD_SYSTEM *system, FMOD_ADVANCEDSETTINGS *settings)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->setAdvancedSettings(settings);
}

extern "C" FMOD_RESULT FMOD_System_GetAdvancedSettings(FMOD_SYSTEM *system, FMOD_ADVANCEDSETTINGS *settings)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getAdvancedSettings(settings);
}

extern "C" FMOD_RESULT FMOD_System_SetSpeakerMode(FMOD_SYSTEM *system, FMOD_SPEAKERMODE speakermode)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->setSpeakerMode(speakermode);
}

extern "C" FMOD_RESULT FMOD_System_GetSpeakerMode(FMOD_SYSTEM *system, FMOD_SPEAKERMODE *speakermode)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getSpeakerMode(speakermode);
}

extern "C" FMOD_RESULT FMOD_System_SetPluginPath(FMOD_SYSTEM *system, const char *path)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->setPluginPath(path);
}

extern "C" FMOD_RESULT FMOD_System_LoadPlugin(FMOD_SYSTEM *system, const char *filename, FMOD_PLUGINTYPE *plugintype, int *index)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->loadPlugin(filename, plugintype, index);
}

extern "C" FMOD_RESULT FMOD_System_GetNumPlugins(FMOD_SYSTEM *system, FMOD_PLUGINTYPE plugintype, int *numplugins)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getNumPlugins(plugintype, numplugins);
}

extern "C" FMOD_RESULT FMOD_System_GetPluginInfo(FMOD_SYSTEM *system, FMOD_PLUGINTYPE plugintype, int index, char *name, int namelen, unsigned int *version)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getPluginInfo(plugintype, index, name, namelen, version);
}

extern "C" FMOD_RESULT FMOD_System_UnloadPlugin(FMOD_SYSTEM *system, FMOD_PLUGINTYPE plugintype, int index)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->unloadPlugin(plugintype, index);
}

extern "C" FMOD_RESULT FMOD_System_SetOutputByPlugin(FMOD_SYSTEM *system, int index)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->setOutputByPlugin(index);
}

extern "C" FMOD_RESULT FMOD_System_GetOutputByPlugin(FMOD_SYSTEM *system, int *index)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getOutputByPlugin(index);
}

extern "C" FMOD_RESULT FMOD_System_CreateCodec(FMOD_SYSTEM *system, FMOD_CODEC_DESCRIPTION *description)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->createCodec(description);
}

extern "C" FMOD_RESULT FMOD_System_Init(FMOD_SYSTEM *system, int maxchannels, FMOD_INITFLAGS flags, void *extradriverdata)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->init(maxchannels, flags, extradriverdata);
}

extern "C" FMOD_RESULT FMOD_System_Close(FMOD_SYSTEM *system)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->close();
}

extern "C" FMOD_RESULT FMOD_System_Update(FMOD_SYSTEM *system)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->update();
}

extern "C" FMOD_RESULT FMOD_System_Set3DSettings(FMOD_SYSTEM *system, float dopplerscale, float distancefactor, float rolloffscale)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->set3DSettings(dopplerscale, distancefactor, rolloffscale);
}

extern "C" FMOD_RESULT FMOD_System_Get3DSettings(FMOD_SYSTEM *system, float *dopplerscale, float *distancefactor, float *rolloffscale)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->get3DSettings(dopplerscale, distancefactor, rolloffscale);
}

extern "C" FMOD_RESULT FMOD_System_Set3DNumListeners(FMOD_SYSTEM *system, int numlisteners)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->set3DNumListeners(numlisteners);
}

extern "C" FMOD_RESULT FMOD_System_Get3DNumListeners(FMOD_SYSTEM *system, int *numlisteners)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->get3DNumListeners(numlisteners);
}

extern "C" FMOD_RESULT FMOD_System_Set3DListenerAttributes(FMOD_SYSTEM *system, int listener, const FMOD_VECTOR *pos, const FMOD_VECTOR *vel, const FMOD_VECTOR *forward, const FMOD_VECTOR *up)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->set3DListenerAttributes(listener, pos, vel, forward, up);
}

extern "C" FMOD_RESULT FMOD_System_Get3DListenerAttributes(FMOD_SYSTEM *system, int listener, FMOD_VECTOR *pos, FMOD_VECTOR *vel, FMOD_VECTOR *forward, FMOD_VECTOR *up)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->get3DListenerAttributes(listener, pos, vel, forward, up);
}

extern "C" FMOD_RESULT FMOD_System_Set3DRolloffCallback(FMOD_SYSTEM *system, FMOD_3D_ROLLOFFCALLBACK callback)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->set3DRolloffCallback(callback);
}

extern "C" FMOD_RESULT FMOD_System_Set3DSpeakerPosition(FMOD_SYSTEM *system, FMOD_SPEAKER speaker, float x, float y, FMOD_BOOL active)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->set3DSpeakerPosition(speaker, x, y, active != 0);
}

extern "C" FMOD_RESULT FMOD_System_Get3DSpeakerPosition(FMOD_SYSTEM *system, FMOD_SPEAKER speaker, float *x, float *y, FMOD_BOOL *active)
{
    bool isActive;
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    FMOD_RESULT result = ((System *)system)->get3DSpeakerPosition(speaker, x, y, &isActive);
    if (result == FMOD_OK)
    {
        if (active)
        {
            *active = isActive != 0;
        }
    }
    return result;
}

extern "C" FMOD_RESULT FMOD_System_SetStreamBufferSize(FMOD_SYSTEM *system, unsigned int filebuffersize, FMOD_TIMEUNIT filebuffersizetype)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->setStreamBufferSize(filebuffersize, filebuffersizetype);
}

extern "C" FMOD_RESULT FMOD_System_GetStreamBufferSize(FMOD_SYSTEM *system, unsigned int *filebuffersize, FMOD_TIMEUNIT *filebuffersizetype)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getStreamBufferSize(filebuffersize, filebuffersizetype);
}

extern "C" FMOD_RESULT FMOD_System_GetVersion(FMOD_SYSTEM *system, unsigned int *version)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getVersion(version);
}

extern "C" FMOD_RESULT FMOD_System_GetOutputHandle(FMOD_SYSTEM *system, void **handle)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getOutputHandle(handle);
}

extern "C" FMOD_RESULT FMOD_System_GetChannelsPlaying(FMOD_SYSTEM *system, int *channels)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getChannelsPlaying(channels);
}

extern "C" FMOD_RESULT FMOD_System_GetHardwareChannels(FMOD_SYSTEM *system, int *num2d, int *num3d, int *total)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getHardwareChannels(num2d, num3d, total);
}

extern "C" FMOD_RESULT FMOD_System_GetCPUUsage(FMOD_SYSTEM *system, float *dsp, float *stream, float *update, float *total)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getCPUUsage(dsp, stream, update, total);
}

extern "C" FMOD_RESULT FMOD_System_GetSoundRAM(FMOD_SYSTEM *system, int *currentalloced, int *maxalloced, int *total)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getSoundRAM(currentalloced, maxalloced, total);
}

extern "C" FMOD_RESULT FMOD_System_GetNumCDROMDrives(FMOD_SYSTEM *system, int *numdrives)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getNumCDROMDrives(numdrives);
}

extern "C" FMOD_RESULT FMOD_System_GetCDROMDriveName(FMOD_SYSTEM *system, int drive, char *drivename, int drivenamelen, char *scsiname, int scsinamelen, char *devicename, int devicenamelen)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getCDROMDriveName(drive, drivename, drivenamelen, scsiname, scsinamelen, devicename, devicenamelen);
}

extern "C" FMOD_RESULT FMOD_System_GetSpectrum(FMOD_SYSTEM *system, float *spectrumarray, int numvalues, int channeloffset, FMOD_DSP_FFT_WINDOW windowtype)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getSpectrum(spectrumarray, numvalues, channeloffset, windowtype);
}

extern "C" FMOD_RESULT FMOD_System_GetWaveData(FMOD_SYSTEM *system, float *wavearray, int numvalues, int channeloffset)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getWaveData(wavearray, numvalues, channeloffset);
}

extern "C" FMOD_RESULT FMOD_System_CreateSound(FMOD_SYSTEM *system, const char *name_or_data, FMOD_MODE mode, FMOD_CREATESOUNDEXINFO *exinfo, FMOD_SOUND **sound)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->createSound(name_or_data, mode, exinfo, (Sound **)sound);
}

extern "C" FMOD_RESULT FMOD_System_CreateStream(FMOD_SYSTEM *system, const char *name_or_data, FMOD_MODE mode, FMOD_CREATESOUNDEXINFO *exinfo, FMOD_SOUND **sound)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->createStream(name_or_data, mode, exinfo, (Sound **)sound);
}

extern "C" FMOD_RESULT FMOD_System_CreateDSP(FMOD_SYSTEM *system, FMOD_DSP_DESCRIPTION *description, FMOD_DSP **dsp)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->createDSP(description, (DSP **)dsp);
}

extern "C" FMOD_RESULT FMOD_System_CreateDSPByType(FMOD_SYSTEM *system, FMOD_DSP_TYPE type, FMOD_DSP **dsp)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->createDSPByType(type, (DSP **)dsp);
}

extern "C" FMOD_RESULT FMOD_System_CreateDSPByIndex(FMOD_SYSTEM *system, int index, FMOD_DSP **dsp)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->createDSPByIndex(index, (DSP **)dsp);
}

extern "C" FMOD_RESULT FMOD_System_CreateChannelGroup(FMOD_SYSTEM *system, const char *name, FMOD_CHANNELGROUP **channelgroup)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->createChannelGroup(name, (ChannelGroup **)channelgroup);
}

extern "C" FMOD_RESULT FMOD_System_CreateSoundGroup(FMOD_SYSTEM *system, const char *name, FMOD_SOUNDGROUP **soundgroup)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->createSoundGroup(name, (SoundGroup **)soundgroup);
}

extern "C" FMOD_RESULT FMOD_System_CreateReverb(FMOD_SYSTEM *system, FMOD_REVERB **reverb)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->createReverb((Reverb **)reverb);
}

extern "C" FMOD_RESULT FMOD_System_PlaySound(FMOD_SYSTEM *system, FMOD_CHANNELINDEX channelid, FMOD_SOUND *sound, FMOD_BOOL paused, FMOD_CHANNEL **channel)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->playSound(channelid, (Sound *)sound, paused != 0, (Channel **)channel);
}

extern "C" FMOD_RESULT FMOD_System_PlayDSP(FMOD_SYSTEM *system, FMOD_CHANNELINDEX channelid, FMOD_DSP *dsp, FMOD_BOOL paused, FMOD_CHANNEL **channel)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->playDSP(channelid, (DSP *)dsp, paused != 0, (Channel **)channel);
}

extern "C" FMOD_RESULT FMOD_System_GetChannel(FMOD_SYSTEM *system, int channelid, FMOD_CHANNEL **channel)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getChannel(channelid, (Channel **)channel);
}

extern "C" FMOD_RESULT FMOD_System_GetMasterChannelGroup(FMOD_SYSTEM *system, FMOD_CHANNELGROUP **channelgroup)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getMasterChannelGroup((ChannelGroup **)channelgroup);
}

extern "C" FMOD_RESULT FMOD_System_GetMasterSoundGroup(FMOD_SYSTEM *system, FMOD_SOUNDGROUP **soundgroup)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getMasterSoundGroup((SoundGroup **)soundgroup);
}

extern "C" FMOD_RESULT FMOD_System_SetReverbProperties(FMOD_SYSTEM *system, const FMOD_REVERB_PROPERTIES *prop)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->setReverbProperties(prop);
}

extern "C" FMOD_RESULT FMOD_System_GetReverbProperties(FMOD_SYSTEM *system, FMOD_REVERB_PROPERTIES *prop)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getReverbProperties(prop);
}

extern "C" FMOD_RESULT FMOD_System_SetReverbAmbientProperties(FMOD_SYSTEM *system, FMOD_REVERB_PROPERTIES *prop)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->setReverbAmbientProperties(prop);
}

extern "C" FMOD_RESULT FMOD_System_GetReverbAmbientProperties(FMOD_SYSTEM *system, FMOD_REVERB_PROPERTIES *prop)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getReverbAmbientProperties(prop);
}

extern "C" FMOD_RESULT FMOD_System_GetDSPHead(FMOD_SYSTEM *system, FMOD_DSP **dsp)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getDSPHead((DSP **)dsp);
}

extern "C" FMOD_RESULT FMOD_System_AddDSP(FMOD_SYSTEM *system, FMOD_DSP *dsp, FMOD_DSPCONNECTION **connection)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->addDSP((DSP *)dsp, (DSPConnection **)connection);
}

extern "C" FMOD_RESULT FMOD_System_LockDSP(FMOD_SYSTEM *system)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->lockDSP();
}

extern "C" FMOD_RESULT FMOD_System_UnlockDSP(FMOD_SYSTEM *system)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->unlockDSP();
}

extern "C" FMOD_RESULT FMOD_System_GetDSPClock(FMOD_SYSTEM *system, unsigned int *hi, unsigned int *lo)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getDSPClock(hi, lo);
}

extern "C" FMOD_RESULT FMOD_System_SetRecordDriver(FMOD_SYSTEM *system, int driver)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->setRecordDriver(driver);
}

extern "C" FMOD_RESULT FMOD_System_GetRecordDriver(FMOD_SYSTEM *system, int *driver)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getRecordDriver(driver);
}

extern "C" FMOD_RESULT FMOD_System_GetRecordNumDrivers(FMOD_SYSTEM *system, int *numdrivers)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getRecordNumDrivers(numdrivers);
}

extern "C" FMOD_RESULT FMOD_System_GetRecordDriverInfo(FMOD_SYSTEM *system, int id, char *name, int namelen, FMOD_GUID *guid)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getRecordDriverInfo(id, name, namelen, guid);
}

extern "C" FMOD_RESULT FMOD_System_GetRecordDriverCaps(FMOD_SYSTEM *system, int id, FMOD_CAPS *caps, int *minfrequency, int *maxfrequency)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getRecordDriverCaps(id, caps, minfrequency, maxfrequency);
}

extern "C" FMOD_RESULT FMOD_System_GetRecordPosition(FMOD_SYSTEM *system, unsigned int *position)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getRecordPosition(position);
}

extern "C" FMOD_RESULT FMOD_System_RecordStart(FMOD_SYSTEM *system, FMOD_SOUND *sound, FMOD_BOOL loop)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->recordStart((Sound *)sound, loop != 0);
}

extern "C" FMOD_RESULT FMOD_System_RecordStop(FMOD_SYSTEM *system)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->recordStop();
}

extern "C" FMOD_RESULT FMOD_System_IsRecording(FMOD_SYSTEM *system, FMOD_BOOL *recording)
{
    bool isRecording;
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    FMOD_RESULT result = ((System *)system)->isRecording(&isRecording);
    if (result == FMOD_OK)
    {
        if (recording)
        {
            *recording = isRecording != 0;
        }
    }
    return result;
}

extern "C" FMOD_RESULT FMOD_System_CreateGeometry(FMOD_SYSTEM *system, int maxpolygons, int maxvertices, FMOD_GEOMETRY **geometry)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->createGeometry(maxpolygons, maxvertices, (Geometry **)geometry);
}

extern "C" FMOD_RESULT FMOD_System_SetGeometrySettings(FMOD_SYSTEM *system, float maxworldsize)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->setGeometrySettings(maxworldsize);
}

extern "C" FMOD_RESULT FMOD_System_GetGeometrySettings(FMOD_SYSTEM *system, float *maxworldsize)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getGeometrySettings(maxworldsize);
}

extern "C" FMOD_RESULT FMOD_System_LoadGeometry(FMOD_SYSTEM *system, const void *data, int datasize, FMOD_GEOMETRY **geometry)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->loadGeometry(data, datasize, (Geometry **)geometry);
}

extern "C" FMOD_RESULT FMOD_System_SetNetworkProxy(FMOD_SYSTEM *system, const char *proxy)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->setNetworkProxy(proxy);
}

extern "C" FMOD_RESULT FMOD_System_GetNetworkProxy(FMOD_SYSTEM *system, char *proxy, int proxylen)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getNetworkProxy(proxy, proxylen);
}

extern "C" FMOD_RESULT FMOD_System_SetNetworkTimeout(FMOD_SYSTEM *system, int timeout)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->setNetworkTimeout(timeout);
}

extern "C" FMOD_RESULT FMOD_System_GetNetworkTimeout(FMOD_SYSTEM *system, int *timeout)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getNetworkTimeout(timeout);
}

extern "C" FMOD_RESULT FMOD_System_SetUserData(FMOD_SYSTEM *system, void *userdata)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->setUserData(userdata);
}

extern "C" FMOD_RESULT FMOD_System_GetUserData(FMOD_SYSTEM *system, void **userdata)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->getUserData(userdata);
}

extern "C" FMOD_RESULT FMOD_Sound_Release(FMOD_SOUND *sound)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->release();
}

extern "C" FMOD_RESULT FMOD_Sound_GetSystemObject(FMOD_SOUND *sound, FMOD_SYSTEM **system)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->getSystemObject((System **)system);
}

extern "C" FMOD_RESULT FMOD_Sound_Lock(FMOD_SOUND *sound, unsigned int offset, unsigned int length, void **ptr1, void **ptr2, unsigned int *len1, unsigned int *len2)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->lock(offset, length, ptr1, ptr2, len1, len2);
}

extern "C" FMOD_RESULT FMOD_Sound_Unlock(FMOD_SOUND *sound, void *ptr1, void *ptr2, unsigned int len1, unsigned int len2)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->unlock(ptr1, ptr2, len1, len2);
}

extern "C" FMOD_RESULT FMOD_Sound_SetDefaults(FMOD_SOUND *sound, float frequency, float volume, float pan, int priority)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->setDefaults(frequency, volume, pan, priority);
}

extern "C" FMOD_RESULT FMOD_Sound_GetDefaults(FMOD_SOUND *sound, float *frequency, float *volume, float *pan, int *priority)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->getDefaults(frequency, volume, pan, priority);
}

extern "C" FMOD_RESULT FMOD_Sound_SetVariations(FMOD_SOUND *sound, float frequencyvar, float volumevar, float panvar)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->setVariations(frequencyvar, volumevar, panvar);
}

extern "C" FMOD_RESULT FMOD_Sound_GetVariations(FMOD_SOUND *sound, float *frequencyvar, float *volumevar, float *panvar)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->getVariations(frequencyvar, volumevar, panvar);
}

extern "C" FMOD_RESULT FMOD_Sound_Set3DMinMaxDistance(FMOD_SOUND *sound, float min, float max)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->set3DMinMaxDistance(min, max);
}

extern "C" FMOD_RESULT FMOD_Sound_Get3DMinMaxDistance(FMOD_SOUND *sound, float *min, float *max)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->get3DMinMaxDistance(min, max);
}

extern "C" FMOD_RESULT FMOD_Sound_Set3DConeSettings(FMOD_SOUND *sound, float insideconeangle, float outsideconeangle, float outsidevolume)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->set3DConeSettings(insideconeangle, outsideconeangle, outsidevolume);
}

extern "C" FMOD_RESULT FMOD_Sound_Get3DConeSettings(FMOD_SOUND *sound, float *insideconeangle, float *outsideconeangle, float *outsidevolume)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->get3DConeSettings(insideconeangle, outsideconeangle, outsidevolume);
}

extern "C" FMOD_RESULT FMOD_Sound_Set3DCustomRolloff(FMOD_SOUND *sound, FMOD_VECTOR *points, int numpoints)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->set3DCustomRolloff(points, numpoints);
}

extern "C" FMOD_RESULT FMOD_Sound_Get3DCustomRolloff(FMOD_SOUND *sound, FMOD_VECTOR **points, int *numpoints)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->get3DCustomRolloff(points, numpoints);
}

extern "C" FMOD_RESULT FMOD_Sound_SetSubSound(FMOD_SOUND *sound, int index, FMOD_SOUND *subsound)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->setSubSound(index, (Sound *)subsound);
}

extern "C" FMOD_RESULT FMOD_Sound_GetSubSound(FMOD_SOUND *sound, int index, FMOD_SOUND **subsound)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->getSubSound(index, (Sound **)subsound);
}

extern "C" FMOD_RESULT FMOD_Sound_SetSubSoundSentence(FMOD_SOUND *sound, int *subsoundlist, int numsubsounds)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->setSubSoundSentence(subsoundlist, numsubsounds);
}

extern "C" FMOD_RESULT FMOD_Sound_GetName(FMOD_SOUND *sound, char *name, int namelen)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->getName(name, namelen);
}

extern "C" FMOD_RESULT FMOD_Sound_GetLength(FMOD_SOUND *sound, unsigned int *length, FMOD_TIMEUNIT lengthtype)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->getLength(length, lengthtype);
}

extern "C" FMOD_RESULT FMOD_Sound_GetFormat(FMOD_SOUND *sound, FMOD_SOUND_TYPE *type, FMOD_SOUND_FORMAT *format, int *channels, int *bits)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->getFormat(type, format, channels, bits);
}

extern "C" FMOD_RESULT FMOD_Sound_GetNumSubSounds(FMOD_SOUND *sound, int *numsubsounds)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->getNumSubSounds(numsubsounds);
}

extern "C" FMOD_RESULT FMOD_Sound_GetNumTags(FMOD_SOUND *sound, int *numtags, int *numtagsupdated)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->getNumTags(numtags, numtagsupdated);
}

extern "C" FMOD_RESULT FMOD_Sound_GetTag(FMOD_SOUND *sound, const char *name, int index, FMOD_TAG *tag)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->getTag(name, index, tag);
}

extern "C" FMOD_RESULT FMOD_Sound_GetOpenState(FMOD_SOUND *sound, FMOD_OPENSTATE *openstate, unsigned int *percentbuffered, FMOD_BOOL *starving)
{
    bool isStarving;
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    FMOD_RESULT result = ((Sound *)sound)->getOpenState(openstate, percentbuffered, &isStarving);
    if (result == FMOD_OK)
    {
        if (starving)
        {
            *starving = isStarving != 0;
        }
    }
    return result;
}

extern "C" FMOD_RESULT FMOD_Sound_ReadData(FMOD_SOUND *sound, void *buffer, unsigned int lenbytes, unsigned int *read)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->readData(buffer, lenbytes, read);
}

extern "C" FMOD_RESULT FMOD_Sound_SeekData(FMOD_SOUND *sound, unsigned int pcm)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->seekData(pcm);
}

extern "C" FMOD_RESULT FMOD_Sound_SetSoundGroup(FMOD_SOUND *sound, FMOD_SOUNDGROUP *soundgroup)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->setSoundGroup((SoundGroup *)soundgroup);
}

extern "C" FMOD_RESULT FMOD_Sound_GetSoundGroup(FMOD_SOUND *sound, FMOD_SOUNDGROUP **soundgroup)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->getSoundGroup((SoundGroup **)soundgroup);
}

extern "C" FMOD_RESULT FMOD_Sound_GetNumSyncPoints(FMOD_SOUND *sound, int *numsyncpoints)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->getNumSyncPoints(numsyncpoints);
}

extern "C" FMOD_RESULT FMOD_Sound_GetSyncPoint(FMOD_SOUND *sound, int index, FMOD_SYNCPOINT **point)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->getSyncPoint(index, point);
}

extern "C" FMOD_RESULT FMOD_Sound_GetSyncPointInfo(FMOD_SOUND *sound, FMOD_SYNCPOINT *point, char *name, int namelen, unsigned int *offset, FMOD_TIMEUNIT offsettype)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->getSyncPointInfo(point, name, namelen, offset, offsettype);
}

extern "C" FMOD_RESULT FMOD_Sound_AddSyncPoint(FMOD_SOUND *sound, unsigned int offset, FMOD_TIMEUNIT offsettype, const char *name, FMOD_SYNCPOINT **point)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->addSyncPoint(offset, offsettype, name, point);
}

extern "C" FMOD_RESULT FMOD_Sound_DeleteSyncPoint(FMOD_SOUND *sound, FMOD_SYNCPOINT *point)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->deleteSyncPoint(point);
}

extern "C" FMOD_RESULT FMOD_Sound_SetMode(FMOD_SOUND *sound, FMOD_MODE mode)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->setMode(mode);
}

extern "C" FMOD_RESULT FMOD_Sound_GetMode(FMOD_SOUND *sound, FMOD_MODE *mode)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->getMode(mode);
}

extern "C" FMOD_RESULT FMOD_Sound_SetLoopCount(FMOD_SOUND *sound, int loopcount)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->setLoopCount(loopcount);
}

extern "C" FMOD_RESULT FMOD_Sound_GetLoopCount(FMOD_SOUND *sound, int *loopcount)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->getLoopCount(loopcount);
}

extern "C" FMOD_RESULT FMOD_Sound_SetLoopPoints(FMOD_SOUND *sound, unsigned int loopstart, FMOD_TIMEUNIT loopstarttype, unsigned int loopend, FMOD_TIMEUNIT loopendtype)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->setLoopPoints(loopstart, loopstarttype, loopend, loopendtype);
}

extern "C" FMOD_RESULT FMOD_Sound_GetLoopPoints(FMOD_SOUND *sound, unsigned int *loopstart, FMOD_TIMEUNIT loopstarttype, unsigned int *loopend, FMOD_TIMEUNIT loopendtype)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->getLoopPoints(loopstart, loopstarttype, loopend, loopendtype);
}

extern "C" FMOD_RESULT FMOD_Sound_GetMusicNumChannels(FMOD_SOUND *sound, int *numchannels)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->getMusicNumChannels(numchannels);
}

extern "C" FMOD_RESULT FMOD_Sound_SetMusicChannelVolume(FMOD_SOUND *sound, int channel, float volume)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->setMusicChannelVolume(channel, volume);
}

extern "C" FMOD_RESULT FMOD_Sound_GetMusicChannelVolume(FMOD_SOUND *sound, int channel, float *volume)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->getMusicChannelVolume(channel, volume);
}

extern "C" FMOD_RESULT FMOD_Sound_SetUserData(FMOD_SOUND *sound, void *userdata)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->setUserData(userdata);
}

extern "C" FMOD_RESULT FMOD_Sound_GetUserData(FMOD_SOUND *sound, void **userdata)
{
    if (!sound)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Sound *)sound)->getUserData(userdata);
}

extern "C" FMOD_RESULT FMOD_Channel_GetSystemObject(FMOD_CHANNEL *channel, FMOD_SYSTEM **system)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->getSystemObject((System **)system);
}

extern "C" FMOD_RESULT FMOD_Channel_Stop(FMOD_CHANNEL *channel)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->stop();
}

extern "C" FMOD_RESULT FMOD_Channel_SetPaused(FMOD_CHANNEL *channel, FMOD_BOOL paused)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->setPaused(paused != 0);
}

extern "C" FMOD_RESULT FMOD_Channel_GetPaused(FMOD_CHANNEL *channel, FMOD_BOOL *paused)
{
    bool isPaused;
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    FMOD_RESULT result = ((Channel *)channel)->getPaused(&isPaused);
    if (paused)
    {
        *paused = isPaused != 0;
    }
    return result;
}

extern "C" FMOD_RESULT FMOD_Channel_SetVolume(FMOD_CHANNEL *channel, float volume)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->setVolume(volume);
}

extern "C" FMOD_RESULT FMOD_Channel_GetVolume(FMOD_CHANNEL *channel, float *volume)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->getVolume(volume);
}

extern "C" FMOD_RESULT FMOD_Channel_SetFrequency(FMOD_CHANNEL *channel, float frequency)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->setFrequency(frequency);
}

extern "C" FMOD_RESULT FMOD_Channel_GetFrequency(FMOD_CHANNEL *channel, float *frequency)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->getFrequency(frequency);
}

extern "C" FMOD_RESULT FMOD_Channel_SetPan(FMOD_CHANNEL *channel, float pan)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->setPan(pan);
}

extern "C" FMOD_RESULT FMOD_Channel_GetPan(FMOD_CHANNEL *channel, float *pan)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->getPan(pan);
}

extern "C" FMOD_RESULT FMOD_Channel_SetDelay(FMOD_CHANNEL *channel, FMOD_DELAYTYPE delaytype, unsigned int delayhi, unsigned int delaylo)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->setDelay(delaytype, delayhi, delaylo);
}

extern "C" FMOD_RESULT FMOD_Channel_GetDelay(FMOD_CHANNEL *channel, FMOD_DELAYTYPE delaytype, unsigned int *delayhi, unsigned int *delaylo)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->getDelay(delaytype, delayhi, delaylo);
}

extern "C" FMOD_RESULT FMOD_Channel_SetSpeakerMix(FMOD_CHANNEL *channel, float frontleft, float frontright, float center, float lfe, float backleft, float backright, float sideleft, float sideright)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->setSpeakerMix(frontleft, frontright, center, lfe, backleft, backright, sideleft, sideright);
}

extern "C" FMOD_RESULT FMOD_Channel_GetSpeakerMix(FMOD_CHANNEL *channel, float *frontleft, float *frontright, float *center, float *lfe, float *backleft, float *backright, float *sideleft, float *sideright)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->getSpeakerMix(frontleft, frontright, center, lfe, backleft, backright, sideleft, sideright);
}

extern "C" FMOD_RESULT FMOD_Channel_SetSpeakerLevels(FMOD_CHANNEL *channel, FMOD_SPEAKER speaker, float *levels, int numlevels)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->setSpeakerLevels(speaker, levels, numlevels);
}

extern "C" FMOD_RESULT FMOD_Channel_GetSpeakerLevels(FMOD_CHANNEL *channel, FMOD_SPEAKER speaker, float *levels, int numlevels)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->getSpeakerLevels(speaker, levels, numlevels);
}

extern "C" FMOD_RESULT FMOD_Channel_SetInputChannelMix(FMOD_CHANNEL *channel, float *levels, int numlevels)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->setInputChannelMix(levels, numlevels);
}

extern "C" FMOD_RESULT FMOD_Channel_GetInputChannelMix(FMOD_CHANNEL *channel, float *levels, int numlevels)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->getInputChannelMix(levels, numlevels);
}

extern "C" FMOD_RESULT FMOD_Channel_SetMute(FMOD_CHANNEL *channel, FMOD_BOOL mute)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->setMute(mute != 0);
}

extern "C" FMOD_RESULT FMOD_Channel_GetMute(FMOD_CHANNEL *channel, FMOD_BOOL *mute)
{
    bool isMute;
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    FMOD_RESULT result = ((Channel *)channel)->getMute(&isMute);
    if (mute)
    {
        *mute = isMute != 0;
    }
    return result;
}

extern "C" FMOD_RESULT FMOD_Channel_SetPriority(FMOD_CHANNEL *channel, int priority)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->setPriority(priority);
}

extern "C" FMOD_RESULT FMOD_Channel_GetPriority(FMOD_CHANNEL *channel, int *priority)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->getPriority(priority);
}

extern "C" FMOD_RESULT FMOD_Channel_SetPosition(FMOD_CHANNEL *channel, unsigned int position, FMOD_TIMEUNIT postype)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->setPosition(position, postype);
}

extern "C" FMOD_RESULT FMOD_Channel_GetPosition(FMOD_CHANNEL *channel, unsigned int *position, FMOD_TIMEUNIT postype)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->getPosition(position, postype);
}

extern "C" FMOD_RESULT FMOD_Channel_SetReverbProperties(FMOD_CHANNEL *channel, const FMOD_REVERB_CHANNELPROPERTIES *prop)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->setReverbProperties(prop);
}

extern "C" FMOD_RESULT FMOD_Channel_GetReverbProperties(FMOD_CHANNEL *channel, FMOD_REVERB_CHANNELPROPERTIES *prop)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->getReverbProperties(prop);
}

extern "C" FMOD_RESULT FMOD_Channel_SetChannelGroup(FMOD_CHANNEL *channel, FMOD_CHANNELGROUP *channelgroup)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->setChannelGroup((ChannelGroup *)channelgroup);
}

extern "C" FMOD_RESULT FMOD_Channel_GetChannelGroup(FMOD_CHANNEL *channel, FMOD_CHANNELGROUP **channelgroup)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->getChannelGroup((ChannelGroup **)channelgroup);
}

extern "C" FMOD_RESULT FMOD_Channel_SetCallback(FMOD_CHANNEL *channel, FMOD_CHANNEL_CALLBACKTYPE type, FMOD_CHANNEL_CALLBACK callback, int command)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->setCallback(type, callback, command);
}

extern "C" FMOD_RESULT FMOD_Channel_Set3DAttributes(FMOD_CHANNEL *channel, const FMOD_VECTOR *pos, const FMOD_VECTOR *vel)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->set3DAttributes(pos, vel);
}

extern "C" FMOD_RESULT FMOD_Channel_Get3DAttributes(FMOD_CHANNEL *channel, FMOD_VECTOR *pos, FMOD_VECTOR *vel)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->get3DAttributes(pos, vel);
}

extern "C" FMOD_RESULT FMOD_Channel_Set3DMinMaxDistance(FMOD_CHANNEL *channel, float mindistance, float maxdistance)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->set3DMinMaxDistance(mindistance, maxdistance);
}

extern "C" FMOD_RESULT FMOD_Channel_Get3DMinMaxDistance(FMOD_CHANNEL *channel, float *mindistance, float *maxdistance)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->get3DMinMaxDistance(mindistance, maxdistance);
}

extern "C" FMOD_RESULT FMOD_Channel_Set3DConeSettings(FMOD_CHANNEL *channel, float insideconeangle, float outsideconeangle, float outsidevolume)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->set3DConeSettings(insideconeangle, outsideconeangle, outsidevolume);
}

extern "C" FMOD_RESULT FMOD_Channel_Get3DConeSettings(FMOD_CHANNEL *channel, float *insideconeangle, float *outsideconeangle, float *outsidevolume)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->get3DConeSettings(insideconeangle, outsideconeangle, outsidevolume);
}

extern "C" FMOD_RESULT FMOD_Channel_Set3DConeOrientation(FMOD_CHANNEL *channel, FMOD_VECTOR *orientation)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->set3DConeOrientation(orientation);
}

extern "C" FMOD_RESULT FMOD_Channel_Get3DConeOrientation(FMOD_CHANNEL *channel, FMOD_VECTOR *orientation)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->get3DConeOrientation(orientation);
}

extern "C" FMOD_RESULT FMOD_Channel_Set3DCustomRolloff(FMOD_CHANNEL *channel, FMOD_VECTOR *points, int numpoints)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->set3DCustomRolloff(points, numpoints);
}

extern "C" FMOD_RESULT FMOD_Channel_Get3DCustomRolloff(FMOD_CHANNEL *channel, FMOD_VECTOR **points, int *numpoints)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->get3DCustomRolloff(points, numpoints);
}

extern "C" FMOD_RESULT FMOD_Channel_Set3DOcclusion(FMOD_CHANNEL *channel, float directocclusion, float reverbocclusion)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->set3DOcclusion(directocclusion, reverbocclusion);
}

extern "C" FMOD_RESULT FMOD_Channel_Get3DOcclusion(FMOD_CHANNEL *channel, float *directocclusion, float *reverbocclusion)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->get3DOcclusion(directocclusion, reverbocclusion);
}

extern "C" FMOD_RESULT FMOD_Channel_Set3DSpread(FMOD_CHANNEL *channel, float angle)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->set3DSpread(angle);
}

extern "C" FMOD_RESULT FMOD_Channel_Get3DSpread(FMOD_CHANNEL *channel, float *angle)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->get3DSpread(angle);
}

extern "C" FMOD_RESULT FMOD_Channel_Set3DPanLevel(FMOD_CHANNEL *channel, float level)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->set3DPanLevel(level);
}

extern "C" FMOD_RESULT FMOD_Channel_Get3DPanLevel(FMOD_CHANNEL *channel, float *level)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->get3DPanLevel(level);
}

extern "C" FMOD_RESULT FMOD_Channel_Set3DDopplerLevel(FMOD_CHANNEL *channel, float level)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->set3DDopplerLevel(level);
}

extern "C" FMOD_RESULT FMOD_Channel_Get3DDopplerLevel(FMOD_CHANNEL *channel, float *level)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->get3DDopplerLevel(level);
}

extern "C" FMOD_RESULT FMOD_Channel_GetDSPHead(FMOD_CHANNEL *channel, FMOD_DSP **dsp)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->getDSPHead((DSP **)dsp);
}

extern "C" FMOD_RESULT FMOD_Channel_AddDSP(FMOD_CHANNEL *channel, FMOD_DSP *dsp, FMOD_DSPCONNECTION **connection)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->addDSP((DSP *)dsp, (DSPConnection **)connection);
}

extern "C" FMOD_RESULT FMOD_Channel_IsPlaying(FMOD_CHANNEL *channel, FMOD_BOOL *isplaying)
{
    bool isplayingValue;
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    FMOD_RESULT result = ((Channel *)channel)->isPlaying(&isplayingValue);
    if (isplaying)
    {
        *isplaying = isplayingValue != 0;
    }
    return result;
}

extern "C" FMOD_RESULT FMOD_Channel_IsVirtual(FMOD_CHANNEL *channel, FMOD_BOOL *isvirtual)
{
    bool isvirtualValue;
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    FMOD_RESULT result = ((Channel *)channel)->isVirtual(&isvirtualValue);
    if (isvirtual)
    {
        *isvirtual = isvirtualValue != 0;
    }
    return result;
}

extern "C" FMOD_RESULT FMOD_Channel_GetAudibility(FMOD_CHANNEL *channel, float *audibility)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->getAudibility(audibility);
}

extern "C" FMOD_RESULT FMOD_Channel_GetCurrentSound(FMOD_CHANNEL *channel, FMOD_SOUND **sound)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->getCurrentSound((Sound **)sound);
}

extern "C" FMOD_RESULT FMOD_Channel_GetSpectrum(FMOD_CHANNEL *channel, float *spectrumarray, int numvalues, int channeloffset, FMOD_DSP_FFT_WINDOW windowtype)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->getSpectrum(spectrumarray, numvalues, channeloffset, windowtype);
}

extern "C" FMOD_RESULT FMOD_Channel_GetWaveData(FMOD_CHANNEL *channel, float *wavearray, int numvalues, int channeloffset)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->getWaveData(wavearray, numvalues, channeloffset);
}

extern "C" FMOD_RESULT FMOD_Channel_GetIndex(FMOD_CHANNEL *channel, int *index)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->getIndex(index);
}

extern "C" FMOD_RESULT FMOD_Channel_SetMode(FMOD_CHANNEL *channel, FMOD_MODE mode)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->setMode(mode);
}

extern "C" FMOD_RESULT FMOD_Channel_GetMode(FMOD_CHANNEL *channel, FMOD_MODE *mode)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->getMode(mode);
}

extern "C" FMOD_RESULT FMOD_Channel_SetLoopCount(FMOD_CHANNEL *channel, int loopcount)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->setLoopCount(loopcount);
}

extern "C" FMOD_RESULT FMOD_Channel_GetLoopCount(FMOD_CHANNEL *channel, int *loopcount)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->getLoopCount(loopcount);
}

extern "C" FMOD_RESULT FMOD_Channel_SetLoopPoints(FMOD_CHANNEL *channel, unsigned int loopstart, FMOD_TIMEUNIT loopstarttype, unsigned int loopend, FMOD_TIMEUNIT loopendtype)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->setLoopPoints(loopstart, loopstarttype, loopend, loopendtype);
}

extern "C" FMOD_RESULT FMOD_Channel_GetLoopPoints(FMOD_CHANNEL *channel, unsigned int *loopstart, FMOD_TIMEUNIT loopstarttype, unsigned int *loopend, FMOD_TIMEUNIT loopendtype)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->getLoopPoints(loopstart, loopstarttype, loopend, loopendtype);
}

extern "C" FMOD_RESULT FMOD_Channel_SetUserData(FMOD_CHANNEL *channel, void *userdata)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->setUserData(userdata);
}

extern "C" FMOD_RESULT FMOD_Channel_GetUserData(FMOD_CHANNEL *channel, void **userdata)
{
    if (!channel)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Channel *)channel)->getUserData(userdata);
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_Release(FMOD_CHANNELGROUP *channelgroup)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((ChannelGroup *)channelgroup)->release();
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_GetSystemObject(FMOD_CHANNELGROUP *channelgroup, FMOD_SYSTEM **system)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((ChannelGroup *)channelgroup)->getSystemObject((System **)system);
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_SetVolume(FMOD_CHANNELGROUP *channelgroup, float volume)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((ChannelGroup *)channelgroup)->setVolume(volume);
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_GetVolume(FMOD_CHANNELGROUP *channelgroup, float *volume)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((ChannelGroup *)channelgroup)->getVolume(volume);
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_SetPitch(FMOD_CHANNELGROUP *channelgroup, float pitch)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((ChannelGroup *)channelgroup)->setPitch(pitch);
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_GetPitch(FMOD_CHANNELGROUP *channelgroup, float *pitch)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((ChannelGroup *)channelgroup)->getPitch(pitch);
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_Set3DOcclusion(FMOD_CHANNELGROUP *channelgroup, float directocclusion, float reverbocclusion)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((ChannelGroup *)channelgroup)->set3DOcclusion(directocclusion, reverbocclusion);
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_Get3DOcclusion(FMOD_CHANNELGROUP *channelgroup, float *directocclusion, float *reverbocclusion)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((ChannelGroup *)channelgroup)->get3DOcclusion(directocclusion, reverbocclusion);
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_SetPaused(FMOD_CHANNELGROUP *channelgroup, FMOD_BOOL paused)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((ChannelGroup *)channelgroup)->setPaused(paused != 0);
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_GetPaused(FMOD_CHANNELGROUP *channelgroup, FMOD_BOOL *paused)
{
    bool isPaused;
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    FMOD_RESULT result = ((ChannelGroup *)channelgroup)->getPaused(&isPaused);
    if (result == FMOD_OK)
    {
        if (paused)
        {
            *paused = isPaused != 0;
        }
    }
    return result;
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_SetMute(FMOD_CHANNELGROUP *channelgroup, FMOD_BOOL mute)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((ChannelGroup *)channelgroup)->setMute(mute != 0);
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_GetMute(FMOD_CHANNELGROUP *channelgroup, FMOD_BOOL *mute)
{
    bool isMute;
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    FMOD_RESULT result = ((ChannelGroup *)channelgroup)->getMute(&isMute);
    if (result == FMOD_OK)
    {
        if (mute)
        {
            *mute = isMute != 0;
        }
    }
    return result;
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_Stop(FMOD_CHANNELGROUP *channelgroup)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((ChannelGroup *)channelgroup)->stop();
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_OverrideVolume(FMOD_CHANNELGROUP *channelgroup, float volume)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((ChannelGroup *)channelgroup)->overrideVolume(volume);
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_OverrideFrequency(FMOD_CHANNELGROUP *channelgroup, float frequency)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((ChannelGroup *)channelgroup)->overrideFrequency(frequency);
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_OverridePan(FMOD_CHANNELGROUP *channelgroup, float pan)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((ChannelGroup *)channelgroup)->overridePan(pan);
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_OverrideReverbProperties(FMOD_CHANNELGROUP *channelgroup, const FMOD_REVERB_CHANNELPROPERTIES *prop)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((ChannelGroup *)channelgroup)->overrideReverbProperties(prop);
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_Override3DAttributes(FMOD_CHANNELGROUP *channelgroup, const FMOD_VECTOR *pos, const FMOD_VECTOR *vel)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((ChannelGroup *)channelgroup)->override3DAttributes(pos, vel);
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_OverrideSpeakerMix(FMOD_CHANNELGROUP *channelgroup, float frontleft, float frontright, float center, float lfe, float backleft, float backright, float sideleft, float sideright)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((ChannelGroup *)channelgroup)->overrideSpeakerMix(frontleft, frontright, center, lfe, backleft, backright, sideleft, sideright);
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_AddGroup(FMOD_CHANNELGROUP *channelgroup, FMOD_CHANNELGROUP *group)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((ChannelGroup *)channelgroup)->addGroup((ChannelGroup *)group);
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_GetNumGroups(FMOD_CHANNELGROUP *channelgroup, int *numgroups)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((ChannelGroup *)channelgroup)->getNumGroups(numgroups);
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_GetGroup(FMOD_CHANNELGROUP *channelgroup, int index, FMOD_CHANNELGROUP **group)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((ChannelGroup *)channelgroup)->getGroup(index, (ChannelGroup **)group);
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_GetParentGroup(FMOD_CHANNELGROUP *channelgroup, FMOD_CHANNELGROUP **group)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((ChannelGroup *)channelgroup)->getParentGroup((ChannelGroup **)group);
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_GetDSPHead(FMOD_CHANNELGROUP *channelgroup, FMOD_DSP **dsp)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((ChannelGroup *)channelgroup)->getDSPHead((DSP **)dsp);
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_AddDSP(FMOD_CHANNELGROUP *channelgroup, FMOD_DSP *dsp, FMOD_DSPCONNECTION **connection)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((ChannelGroup *)channelgroup)->addDSP((DSP *)dsp, (DSPConnection **)connection);
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_GetName(FMOD_CHANNELGROUP *channelgroup, char *name, int namelen)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((ChannelGroup *)channelgroup)->getName(name, namelen);
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_GetNumChannels(FMOD_CHANNELGROUP *channelgroup, int *numchannels)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((ChannelGroup *)channelgroup)->getNumChannels(numchannels);
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_GetChannel(FMOD_CHANNELGROUP *channelgroup, int index, FMOD_CHANNEL **channel)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((ChannelGroup *)channelgroup)->getChannel(index, (Channel **)channel);
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_GetSpectrum(FMOD_CHANNELGROUP *channelgroup, float *spectrumarray, int numvalues, int channeloffset, FMOD_DSP_FFT_WINDOW windowtype)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((ChannelGroup *)channelgroup)->getSpectrum(spectrumarray, numvalues, channeloffset, windowtype);
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_GetWaveData(FMOD_CHANNELGROUP *channelgroup, float *wavearray, int numvalues, int channeloffset)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((ChannelGroup *)channelgroup)->getWaveData(wavearray, numvalues, channeloffset);
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_SetUserData(FMOD_CHANNELGROUP *channelgroup, void *userdata)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((ChannelGroup *)channelgroup)->setUserData(userdata);
}

extern "C" FMOD_RESULT FMOD_ChannelGroup_GetUserData(FMOD_CHANNELGROUP *channelgroup, void **userdata)
{
    if (!channelgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((ChannelGroup *)channelgroup)->getUserData(userdata);
}

extern "C" FMOD_RESULT FMOD_SoundGroup_Release(FMOD_SOUNDGROUP *soundgroup)
{
    if (!soundgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((SoundGroup *)soundgroup)->release();
}

extern "C" FMOD_RESULT FMOD_SoundGroup_GetSystemObject(FMOD_SOUNDGROUP *soundgroup, FMOD_SYSTEM **system)
{
    if (!soundgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((SoundGroup *)soundgroup)->getSystemObject((System **)system);
}

extern "C" FMOD_RESULT FMOD_SoundGroup_SetMaxAudible(FMOD_SOUNDGROUP *soundgroup, int maxaudible)
{
    if (!soundgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((SoundGroup *)soundgroup)->setMaxAudible(maxaudible);
}

extern "C" FMOD_RESULT FMOD_SoundGroup_GetMaxAudible(FMOD_SOUNDGROUP *soundgroup, int *maxaudible)
{
    if (!soundgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((SoundGroup *)soundgroup)->getMaxAudible(maxaudible);
}

extern "C" FMOD_RESULT FMOD_SoundGroup_SetMaxAudibleBehavior(FMOD_SOUNDGROUP *soundgroup, FMOD_SOUNDGROUP_BEHAVIOR behavior)
{
    if (!soundgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((SoundGroup *)soundgroup)->setMaxAudibleBehavior(behavior);
}

extern "C" FMOD_RESULT FMOD_SoundGroup_GetMaxAudibleBehavior(FMOD_SOUNDGROUP *soundgroup, FMOD_SOUNDGROUP_BEHAVIOR *behavior)
{
    if (!soundgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((SoundGroup *)soundgroup)->getMaxAudibleBehavior(behavior);
}

extern "C" FMOD_RESULT FMOD_SoundGroup_SetMuteFadeSpeed(FMOD_SOUNDGROUP *soundgroup, float speed)
{
    if (!soundgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((SoundGroup *)soundgroup)->setMuteFadeSpeed(speed);
}

extern "C" FMOD_RESULT FMOD_SoundGroup_GetMuteFadeSpeed(FMOD_SOUNDGROUP *soundgroup, float *speed)
{
    if (!soundgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((SoundGroup *)soundgroup)->getMuteFadeSpeed(speed);
}

extern "C" FMOD_RESULT FMOD_SoundGroup_SetVolume(FMOD_SOUNDGROUP *soundgroup, float volume)
{
    if (!soundgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((SoundGroup *)soundgroup)->setVolume(volume);
}

extern "C" FMOD_RESULT FMOD_SoundGroup_GetVolume(FMOD_SOUNDGROUP *soundgroup, float *volume)
{
    if (!soundgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((SoundGroup *)soundgroup)->getVolume(volume);
}

extern "C" FMOD_RESULT FMOD_SoundGroup_Stop(FMOD_SOUNDGROUP *soundgroup)
{
    if (!soundgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((SoundGroup *)soundgroup)->stop();
}

extern "C" FMOD_RESULT FMOD_SoundGroup_GetName(FMOD_SOUNDGROUP *soundgroup, char *name, int namelen)
{
    if (!soundgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((SoundGroup *)soundgroup)->getName(name, namelen);
}

extern "C" FMOD_RESULT FMOD_SoundGroup_GetNumSounds(FMOD_SOUNDGROUP *soundgroup, int *numsounds)
{
    if (!soundgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((SoundGroup *)soundgroup)->getNumSounds(numsounds);
}

extern "C" FMOD_RESULT FMOD_SoundGroup_GetSound(FMOD_SOUNDGROUP *soundgroup, int index, FMOD_SOUND **sound)
{
    if (!soundgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((SoundGroup *)soundgroup)->getSound(index, (Sound **)sound);
}

extern "C" FMOD_RESULT FMOD_SoundGroup_GetNumPlaying(FMOD_SOUNDGROUP *soundgroup, int *numplaying)
{
    if (!soundgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((SoundGroup *)soundgroup)->getNumPlaying(numplaying);
}

extern "C" FMOD_RESULT FMOD_SoundGroup_SetUserData(FMOD_SOUNDGROUP *soundgroup, void *userdata)
{
    if (!soundgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((SoundGroup *)soundgroup)->setUserData(userdata);
}

extern "C" FMOD_RESULT FMOD_SoundGroup_GetUserData(FMOD_SOUNDGROUP *soundgroup, void **userdata)
{
    if (!soundgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((SoundGroup *)soundgroup)->getUserData(userdata);
}

extern "C" FMOD_RESULT FMOD_DSP_Release(FMOD_DSP *dsp)
{
    if (!dsp)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSP *)dsp)->release();
}

extern "C" FMOD_RESULT FMOD_DSP_GetSystemObject(FMOD_DSP *dsp, FMOD_SYSTEM **system)
{
    if (!dsp)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSP *)dsp)->getSystemObject((System **)system);
}

extern "C" FMOD_RESULT FMOD_DSP_AddInput(FMOD_DSP *dsp, FMOD_DSP *target, FMOD_DSPCONNECTION **connection)
{
    if (!dsp)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSP *)dsp)->addInput((DSP *)target, (DSPConnection **)connection);
}

extern "C" FMOD_RESULT FMOD_DSP_DisconnectFrom(FMOD_DSP *dsp, FMOD_DSP *target)
{
    if (!dsp)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSP *)dsp)->disconnectFrom((DSP *)target);
}

extern "C" FMOD_RESULT FMOD_DSP_DisconnectAll(FMOD_DSP *dsp, FMOD_BOOL inputs, FMOD_BOOL outputs)
{
    if (!dsp)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSP *)dsp)->disconnectAll(inputs != 0, outputs != 0);
}

extern "C" FMOD_RESULT FMOD_DSP_Remove(FMOD_DSP *dsp)
{
    if (!dsp)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSP *)dsp)->remove();
}

extern "C" FMOD_RESULT FMOD_DSP_GetNumInputs(FMOD_DSP *dsp, int *numinputs)
{
    if (!dsp)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSP *)dsp)->getNumInputs(numinputs);
}

extern "C" FMOD_RESULT FMOD_DSP_GetNumOutputs(FMOD_DSP *dsp, int *numoutputs)
{
    if (!dsp)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSP *)dsp)->getNumOutputs(numoutputs);
}

extern "C" FMOD_RESULT FMOD_DSP_GetInput(FMOD_DSP *dsp, int index, FMOD_DSP **input, FMOD_DSPCONNECTION **inputconnection)
{
    if (!dsp)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSP *)dsp)->getInput(index, (DSP **)input, (DSPConnection **)inputconnection);
}

extern "C" FMOD_RESULT FMOD_DSP_GetOutput(FMOD_DSP *dsp, int index, FMOD_DSP **output, FMOD_DSPCONNECTION **outputconnection)
{
    if (!dsp)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSP *)dsp)->getOutput(index, (DSP **)output, (DSPConnection **)outputconnection);
}

extern "C" FMOD_RESULT FMOD_DSP_SetActive(FMOD_DSP *dsp, FMOD_BOOL active)
{
    if (!dsp)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSP *)dsp)->setActive(active != 0);
}

extern "C" FMOD_RESULT FMOD_DSP_GetActive(FMOD_DSP *dsp, FMOD_BOOL *active)
{
    bool isActive;
    if (!dsp)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    FMOD_RESULT result = ((DSP *)dsp)->getActive(&isActive);
    if (result == FMOD_OK)
    {
        if (active)
        {
            *active = isActive != 0;
        }
    }
    return result;
}

extern "C" FMOD_RESULT FMOD_DSP_SetBypass(FMOD_DSP *dsp, FMOD_BOOL bypass)
{
    if (!dsp)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSP *)dsp)->setBypass(bypass != 0);
}

extern "C" FMOD_RESULT FMOD_DSP_GetBypass(FMOD_DSP *dsp, FMOD_BOOL *bypass)
{
    bool isBypass;
    if (!dsp)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    FMOD_RESULT result = ((DSP *)dsp)->getBypass(&isBypass);
    if (result == FMOD_OK)
    {
        if (bypass)
        {
            *bypass = isBypass != 0;
        }
    }
    return result;
}

extern "C" FMOD_RESULT FMOD_DSP_Reset(FMOD_DSP *dsp)
{
    if (!dsp)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSP *)dsp)->reset();
}

extern "C" FMOD_RESULT FMOD_DSP_SetParameter(FMOD_DSP *dsp, int index, float value)
{
    if (!dsp)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSP *)dsp)->setParameter(index, value);
}

extern "C" FMOD_RESULT FMOD_DSP_GetParameter(FMOD_DSP *dsp, int index, float *value, char *valuestr, int valuestrlen)
{
    if (!dsp)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSP *)dsp)->getParameter(index, value, valuestr, valuestrlen);
}

extern "C" FMOD_RESULT FMOD_DSP_GetNumParameters(FMOD_DSP *dsp, int *numparams)
{
    if (!dsp)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSP *)dsp)->getNumParameters(numparams);
}

extern "C" FMOD_RESULT FMOD_DSP_GetParameterInfo(FMOD_DSP *dsp, int index, char *name, char *label, char *description, int descriptionlen, float *min, float *max)
{
    if (!dsp)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSP *)dsp)->getParameterInfo(index, name, label, description, descriptionlen, min, max);
}

extern "C" FMOD_RESULT FMOD_DSP_ShowConfigDialog(FMOD_DSP *dsp, void *hwnd, FMOD_BOOL show)
{
    if (!dsp)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSP *)dsp)->showConfigDialog(hwnd, show != 0);
}

extern "C" FMOD_RESULT FMOD_DSP_GetInfo(FMOD_DSP *dsp, char *name, unsigned int *version, int *channels, int *configwidth, int *configheight)
{
    if (!dsp)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSP *)dsp)->getInfo(name, version, channels, configwidth, configheight);
}

extern "C" FMOD_RESULT FMOD_DSP_GetType(FMOD_DSP *dsp, FMOD_DSP_TYPE *type)
{
    if (!dsp)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSP *)dsp)->getType(type);
}

extern "C" FMOD_RESULT FMOD_DSP_SetDefaults(FMOD_DSP *dsp, float frequency, float volume, float pan, int priority)
{
    if (!dsp)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSP *)dsp)->setDefaults(frequency, volume, pan, priority);
}

extern "C" FMOD_RESULT FMOD_DSP_GetDefaults(FMOD_DSP *dsp, float *frequency, float *volume, float *pan, int *priority)
{
    if (!dsp)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSP *)dsp)->getDefaults(frequency, volume, pan, priority);
}

extern "C" FMOD_RESULT FMOD_DSP_SetUserData(FMOD_DSP *dsp, void *userdata)
{
    if (!dsp)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSP *)dsp)->setUserData(userdata);
}

extern "C" FMOD_RESULT FMOD_DSP_GetUserData(FMOD_DSP *dsp, void **userdata)
{
    if (!dsp)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSP *)dsp)->getUserData(userdata);
}

extern "C" FMOD_RESULT FMOD_DSPConnection_GetInput(FMOD_DSPCONNECTION *dspconnection, FMOD_DSP **input)
{
    if (!dspconnection)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSPConnection *)dspconnection)->getInput((DSP **)input);
}

extern "C" FMOD_RESULT FMOD_DSPConnection_GetOutput(FMOD_DSPCONNECTION *dspconnection, FMOD_DSP **output)
{
    if (!dspconnection)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSPConnection *)dspconnection)->getOutput((DSP **)output);
}

extern "C" FMOD_RESULT FMOD_DSPConnection_SetMix(FMOD_DSPCONNECTION *dspconnection, float volume)
{
    if (!dspconnection)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSPConnection *)dspconnection)->setMix(volume);
}

extern "C" FMOD_RESULT FMOD_DSPConnection_GetMix(FMOD_DSPCONNECTION *dspconnection, float *volume)
{
    if (!dspconnection)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSPConnection *)dspconnection)->getMix(volume);
}

extern "C" FMOD_RESULT FMOD_DSPConnection_SetLevels(FMOD_DSPCONNECTION *dspconnection, FMOD_SPEAKER speaker, float *levels, int numlevels)
{
    if (!dspconnection)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSPConnection *)dspconnection)->setLevels(speaker, levels, numlevels);
}

extern "C" FMOD_RESULT FMOD_DSPConnection_GetLevels(FMOD_DSPCONNECTION *dspconnection, FMOD_SPEAKER speaker, float *levels, int numlevels)
{
    if (!dspconnection)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSPConnection *)dspconnection)->getLevels(speaker, levels, numlevels);
}

extern "C" FMOD_RESULT FMOD_Geometry_Release(FMOD_GEOMETRY *geometry)
{
    if (!geometry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Geometry *)geometry)->release();
}

extern "C" FMOD_RESULT FMOD_Geometry_AddPolygon(FMOD_GEOMETRY *geometry, float directocclusion, float reverbocclusion, FMOD_BOOL doublesided, int numvertices, const FMOD_VECTOR *vertices, int *polygonindex)
{
    if (!geometry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Geometry *)geometry)->addPolygon(directocclusion, reverbocclusion, doublesided != 0, numvertices, vertices, polygonindex);
}

extern "C" FMOD_RESULT FMOD_Geometry_GetNumPolygons(FMOD_GEOMETRY *geometry, int *numpolygons)
{
    if (!geometry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Geometry *)geometry)->getNumPolygons(numpolygons);
}

extern "C" FMOD_RESULT FMOD_Geometry_GetMaxPolygons(FMOD_GEOMETRY *geometry, int *maxpolygons, int *maxvertices)
{
    if (!geometry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Geometry *)geometry)->getMaxPolygons(maxpolygons, maxvertices);
}

extern "C" FMOD_RESULT FMOD_Geometry_GetPolygonNumVertices(FMOD_GEOMETRY *geometry, int index, int *numvertices)
{
    if (!geometry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Geometry *)geometry)->getPolygonNumVertices(index, numvertices);
}

extern "C" FMOD_RESULT FMOD_Geometry_SetPolygonVertex(FMOD_GEOMETRY *geometry, int index, int vertexindex, const FMOD_VECTOR *vertex)
{
    if (!geometry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Geometry *)geometry)->setPolygonVertex(index, vertexindex, vertex);
}

extern "C" FMOD_RESULT FMOD_Geometry_GetPolygonVertex(FMOD_GEOMETRY *geometry, int index, int vertexindex, FMOD_VECTOR *vertex)
{
    if (!geometry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Geometry *)geometry)->getPolygonVertex(index, vertexindex, vertex);
}

extern "C" FMOD_RESULT FMOD_Geometry_SetPolygonAttributes(FMOD_GEOMETRY *geometry, int index, float directocclusion, float reverbocclusion, FMOD_BOOL doublesided)
{
    if (!geometry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Geometry *)geometry)->setPolygonAttributes(index, directocclusion, reverbocclusion, doublesided != 0);
}

extern "C" FMOD_RESULT FMOD_Geometry_GetPolygonAttributes(FMOD_GEOMETRY *geometry, int index, float *directocclusion, float *reverbocclusion, FMOD_BOOL *doublesided)
{
    bool isDoublesided;
    if (!geometry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    FMOD_RESULT result = ((Geometry *)geometry)->getPolygonAttributes(index, directocclusion, reverbocclusion, &isDoublesided);
    if (result == FMOD_OK)
    {
        if (doublesided)
        {
            *doublesided = isDoublesided != 0;
        }
    }
    return result;
}

extern "C" FMOD_RESULT FMOD_Geometry_SetActive(FMOD_GEOMETRY *geometry, FMOD_BOOL active)
{
    if (!geometry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Geometry *)geometry)->setActive(active != 0);
}

extern "C" FMOD_RESULT FMOD_Geometry_GetActive(FMOD_GEOMETRY *geometry, FMOD_BOOL *active)
{
    bool isActive;
    if (!geometry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    FMOD_RESULT result = ((Geometry *)geometry)->getActive(&isActive);
    if (result == FMOD_OK)
    {
        if (active)
        {
            *active = isActive != 0;
        }
    }
    return result;
}

extern "C" FMOD_RESULT FMOD_Geometry_SetRotation(FMOD_GEOMETRY *geometry, const FMOD_VECTOR *forward, const FMOD_VECTOR *up)
{
    if (!geometry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Geometry *)geometry)->setRotation(forward, up);
}

extern "C" FMOD_RESULT FMOD_Geometry_GetRotation(FMOD_GEOMETRY *geometry, FMOD_VECTOR *forward, FMOD_VECTOR *up)
{
    if (!geometry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Geometry *)geometry)->getRotation(forward, up);
}

extern "C" FMOD_RESULT FMOD_Geometry_SetPosition(FMOD_GEOMETRY *geometry, const FMOD_VECTOR *position)
{
    if (!geometry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Geometry *)geometry)->setPosition(position);
}

extern "C" FMOD_RESULT FMOD_Geometry_GetPosition(FMOD_GEOMETRY *geometry, FMOD_VECTOR *position)
{
    if (!geometry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Geometry *)geometry)->getPosition(position);
}

extern "C" FMOD_RESULT FMOD_Geometry_SetScale(FMOD_GEOMETRY *geometry, const FMOD_VECTOR *scale)
{
    if (!geometry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Geometry *)geometry)->setScale(scale);
}

extern "C" FMOD_RESULT FMOD_Geometry_GetScale(FMOD_GEOMETRY *geometry, FMOD_VECTOR *scale)
{
    if (!geometry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Geometry *)geometry)->getScale(scale);
}

extern "C" FMOD_RESULT FMOD_Geometry_Save(FMOD_GEOMETRY *geometry, void *data, int *datasize)
{
    if (!geometry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Geometry *)geometry)->save(data, datasize);
}

extern "C" FMOD_RESULT FMOD_Geometry_SetUserData(FMOD_GEOMETRY *geometry, void *userdata)
{
    if (!geometry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Geometry *)geometry)->setUserData(userdata);
}

extern "C" FMOD_RESULT FMOD_Geometry_GetUserData(FMOD_GEOMETRY *geometry, void **userdata)
{
    if (!geometry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((Geometry *)geometry)->getUserData(userdata);
}

extern "C" FMOD_RESULT FMOD_Reverb_Release(FMOD_REVERB *reverb)
{
    return FMOD_ERR_UNSUPPORTED;
}

extern "C" FMOD_RESULT FMOD_Reverb_Set3DAttributes(FMOD_REVERB *reverb, const FMOD_VECTOR *position, float mindistance, float maxdistance)
{
    return FMOD_ERR_UNSUPPORTED;
}

extern "C" FMOD_RESULT FMOD_Reverb_Get3DAttributes(FMOD_REVERB *reverb, FMOD_VECTOR *position, float *mindistance, float *maxdistance)
{
    return FMOD_ERR_UNSUPPORTED;
}

extern "C" FMOD_RESULT FMOD_Reverb_SetProperties(FMOD_REVERB *reverb, const FMOD_REVERB_PROPERTIES *properties)
{
    return FMOD_ERR_UNSUPPORTED;
}

extern "C" FMOD_RESULT FMOD_Reverb_GetProperties(FMOD_REVERB *reverb, FMOD_REVERB_PROPERTIES *properties)
{
    return FMOD_ERR_UNSUPPORTED;
}

extern "C" FMOD_RESULT FMOD_Reverb_SetActive(FMOD_REVERB *reverb, FMOD_BOOL active)
{
    return FMOD_ERR_UNSUPPORTED;
}

extern "C" FMOD_RESULT FMOD_Reverb_GetActive(FMOD_REVERB *reverb, FMOD_BOOL *active)
{
    return FMOD_ERR_UNSUPPORTED;
}

extern "C" FMOD_RESULT FMOD_Reverb_SetUserData(FMOD_REVERB *reverb, void *userdata)
{
    return FMOD_ERR_UNSUPPORTED;
}

extern "C" FMOD_RESULT FMOD_Reverb_GetUserData(FMOD_REVERB *reverb, void **userdata)
{
    return FMOD_ERR_UNSUPPORTED;
}

extern "C" FMOD_RESULT FMOD_DSP_SetSpeakerActive(FMOD_DSP *dsp, FMOD_SPEAKER speaker, FMOD_BOOL active)
{
    if (!dsp)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSP *)dsp)->setSpeakerActive(speaker, active != 0);
}

extern "C" FMOD_RESULT FMOD_DSP_GetSpeakerActive(FMOD_DSP *dsp, FMOD_SPEAKER speaker, FMOD_BOOL *active)
{
    bool isActive;
    if (!dsp)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    FMOD_RESULT result = ((DSP *)dsp)->getSpeakerActive(speaker, &isActive);
    if (result == FMOD_OK)
    {
        if (active)
        {
            *active = isActive != 0;
        }
    }
    return result;
}

extern "C" FMOD_RESULT FMOD_DSPConnection_SetUserData(FMOD_DSPCONNECTION *dspconnection, void *userdata)
{
    if (!dspconnection)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSPConnection *)dspconnection)->setUserData(userdata);
}

extern "C" FMOD_RESULT FMOD_DSPConnection_GetUserData(FMOD_DSPCONNECTION *dspconnection, void **userdata)
{
    if (!dspconnection)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((DSPConnection *)dspconnection)->getUserData(userdata);
}

extern "C" FMOD_RESULT FMOD_Memory_Initialize(void *poolmem, int poollen, FMOD_MEMORY_ALLOCCALLBACK useralloc, FMOD_MEMORY_REALLOCCALLBACK userrealloc, FMOD_MEMORY_FREECALLBACK userfree, FMOD_MEMORY_TYPE memtypeflags)
{
    if (!gGlobal->mSystemHead->isEmpty())
    {
        return FMOD_ERR_INITIALIZED;
    }

    if (poollen & 15)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    gGlobal->mMemTypeFlags = memtypeflags | 0x100000;

    if (poollen && poolmem)
    {
        if (useralloc || userrealloc || userfree)
        {
            return FMOD_ERR_INVALID_PARAM;
        }

        if (poollen < 16)
        {
            return FMOD_ERR_INVALID_PARAM;
        }

        FMOD_RESULT result = gGlobal->mMemPool->init(poolmem, poollen, 16);
        if (result != FMOD_OK)
        {
            return result;
        }

        gGlobal->mMemPool->mFree = 0;
        gGlobal->mMemPool->mAlloc = 0;
        gGlobal->mMemPool->mRealloc = 0;
    }
    else if (poolmem || poollen)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    else if (useralloc && userrealloc && userfree)
    {
        gGlobal->mMemPool->mFree = userfree;
        gGlobal->mMemPool->mAlloc = useralloc;
        gGlobal->mMemPool->mRealloc = userrealloc;
    }
    else if (useralloc || userrealloc || userfree)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    else
    {
        gGlobal->mMemPool->mFree = Memory_DefaultFree;
        gGlobal->mMemPool->mAlloc = Memory_DefaultMalloc;
        gGlobal->mMemPool->mRealloc = Memory_DefaultRealloc;
    }

    return FMOD_OK;
}

extern "C" FMOD_RESULT FMOD_Memory_GetStats(int *currentalloced, int *maxalloced)
{
    if (currentalloced)
    {
        *currentalloced = gGlobal->mMemPool->mCurrentAllocated[0];
    }
    if (maxalloced)
    {
        *maxalloced = gGlobal->mMemPool->mMaxAllocated;
    }
    return FMOD_OK;
}

extern "C" FMOD_RESULT FMOD_System_SetCallback(FMOD_SYSTEM *system, FMOD_SYSTEM_CALLBACK callback)
{
    if (!FMOD_IsSystem((System *)system))
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    return ((System *)system)->setCallback(callback);
}
