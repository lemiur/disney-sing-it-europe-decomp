// fmod_channelgroup.cpp -- The public channel group: each method finds the object behind the handle and asks it.
#include "fmod_channelgroupi.h"

using namespace FMOD;

/*
================
ChannelGroup::release
================
*/
FMOD_RESULT ChannelGroup::release()
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->release();
}

/*
================
ChannelGroup::getSystemObject
================
*/
FMOD_RESULT ChannelGroup::getSystemObject(System **system)
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->getSystemObject(system);
}

/*
================
ChannelGroup::setVolume
================
*/
FMOD_RESULT ChannelGroup::setVolume(float volume)
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->setVolume(volume);
}

/*
================
ChannelGroup::getVolume
================
*/
FMOD_RESULT ChannelGroup::getVolume(float *volume)
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->getVolume(volume);
}

/*
================
ChannelGroup::setPitch
================
*/
FMOD_RESULT ChannelGroup::setPitch(float pitch)
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->setPitch(pitch);
}

/*
================
ChannelGroup::getPitch
================
*/
FMOD_RESULT ChannelGroup::getPitch(float *pitch)
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->getPitch(pitch);
}

/*
================
ChannelGroup::set3DOcclusion
================
*/
FMOD_RESULT ChannelGroup::set3DOcclusion(float directocclusion, float reverbocclusion)
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->set3DOcclusion(directocclusion, reverbocclusion);
}

/*
================
ChannelGroup::get3DOcclusion
================
*/
FMOD_RESULT ChannelGroup::get3DOcclusion(float *directocclusion, float *reverbocclusion)
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->get3DOcclusion(directocclusion, reverbocclusion);
}

/*
================
ChannelGroup::setPaused
================
*/
FMOD_RESULT ChannelGroup::setPaused(bool paused)
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->setPaused(paused, true);
}

/*
================
ChannelGroup::getPaused
================
*/
FMOD_RESULT ChannelGroup::getPaused(bool *paused)
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->getPaused(paused);
}

/*
================
ChannelGroup::setMute
================
*/
FMOD_RESULT ChannelGroup::setMute(bool mute)
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->setMute(mute, true);
}

/*
================
ChannelGroup::getMute
================
*/
FMOD_RESULT ChannelGroup::getMute(bool *mute)
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->getMute(mute);
}

/*
================
ChannelGroup::stop
================
*/
FMOD_RESULT ChannelGroup::stop()
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->stop();
}

/*
================
ChannelGroup::overrideVolume
================
*/
FMOD_RESULT ChannelGroup::overrideVolume(float volume)
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->overrideVolume(volume);
}

/*
================
ChannelGroup::overrideFrequency
================
*/
FMOD_RESULT ChannelGroup::overrideFrequency(float frequency)
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->overrideFrequency(frequency);
}

/*
================
ChannelGroup::overridePan
================
*/
FMOD_RESULT ChannelGroup::overridePan(float pan)
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->overridePan(pan);
}

/*
================
ChannelGroup::overrideReverbProperties
================
*/
FMOD_RESULT ChannelGroup::overrideReverbProperties(FMOD_REVERB_CHANNELPROPERTIES const *prop)
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->overrideReverbProperties(prop);
}

/*
================
ChannelGroup::override3DAttributes
================
*/
FMOD_RESULT ChannelGroup::override3DAttributes(FMOD_VECTOR const *pos, FMOD_VECTOR const *vel)
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->override3DAttributes(pos, vel);
}

/*
================
ChannelGroup::overrideSpeakerMix
================
*/
FMOD_RESULT ChannelGroup::overrideSpeakerMix(float frontleft, float frontright, float center, float lfe, float backleft, float backright, float sideleft, float sideright)
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->overrideSpeakerMix(frontleft, frontright, center, lfe, backleft, backright, sideleft, sideright);
}

/*
================
ChannelGroup::addGroup
================
*/
FMOD_RESULT ChannelGroup::addGroup(ChannelGroup *group)
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->addGroup((ChannelGroupI *)group);
}

/*
================
ChannelGroup::getNumGroups
================
*/
FMOD_RESULT ChannelGroup::getNumGroups(int *numgroups)
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->getNumGroups(numgroups);
}

/*
================
ChannelGroup::getGroup
================
*/
FMOD_RESULT ChannelGroup::getGroup(int index, ChannelGroup **group)
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->getGroup(index, (ChannelGroupI **)group);
}

/*
================
ChannelGroup::getParentGroup
================
*/
FMOD_RESULT ChannelGroup::getParentGroup(ChannelGroup **group)
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->getParentGroup((ChannelGroupI **)group);
}

/*
================
ChannelGroup::getDSPHead
================
*/
FMOD_RESULT ChannelGroup::getDSPHead(DSP **dsp)
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->getDSPHead((DSPI **)dsp);
}

/*
================
ChannelGroup::addDSP
================
*/
FMOD_RESULT ChannelGroup::addDSP(DSP *dsp, DSPConnection **connection)
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->addDSP((DSPI *)dsp, (DSPConnectionI **)connection);
}

/*
================
ChannelGroup::getName
================
*/
FMOD_RESULT ChannelGroup::getName(char *name, int namelen)
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->getName(name, namelen);
}

/*
================
ChannelGroup::getNumChannels
================
*/
FMOD_RESULT ChannelGroup::getNumChannels(int *numchannels)
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->getNumChannels(numchannels);
}

/*
================
ChannelGroup::getChannel
================
*/
FMOD_RESULT ChannelGroup::getChannel(int index, Channel **channel)
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->getChannel(index, channel);
}

/*
================
ChannelGroup::getSpectrum
================
*/
FMOD_RESULT ChannelGroup::getSpectrum(float *spectrumarray, int numvalues, int channeloffset, FMOD_DSP_FFT_WINDOW windowtype)
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->getSpectrum(spectrumarray, numvalues, channeloffset, windowtype);
}

/*
================
ChannelGroup::getWaveData
================
*/
FMOD_RESULT ChannelGroup::getWaveData(float *wavearray, int numvalues, int channeloffset)
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->getWaveData(wavearray, numvalues, channeloffset);
}

/*
================
ChannelGroup::setUserData
================
*/
FMOD_RESULT ChannelGroup::setUserData(void *userdata)
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->setUserData(userdata);
}

/*
================
ChannelGroup::getUserData
================
*/
FMOD_RESULT ChannelGroup::getUserData(void **userdata)
{
    ChannelGroupI *channelgroupi;
    FMOD_RESULT result = ChannelGroupI::validate(this, &channelgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channelgroupi->getUserData(userdata);
}
