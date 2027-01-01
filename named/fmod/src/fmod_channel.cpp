// fmod_channel.cpp -- The public Channel: each method finds the object behind the handle and asks it.
#include "fmod_channeli.h"

using namespace FMOD;

static inline void FMOD_Vector_Set(FMOD_VECTOR *vector, float x, float y, float z) // our name
{
    vector->x = vector->y = vector->z = 0.0f;
}

/*
================
Channel::getSystemObject
================
*/
FMOD_RESULT Channel::getSystemObject(System **system)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (system)
        {
            *system = 0;
        }
        return result;
    }
    return channeli->getSystemObject(system);
}

/*
================
Channel::stop
================
*/
FMOD_RESULT Channel::stop()
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channeli->stop();
}

/*
================
Channel::setPaused
================
*/
FMOD_RESULT Channel::setPaused(bool paused)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channeli->setPaused(paused);
}

/*
================
Channel::getPaused
================
*/
FMOD_RESULT Channel::getPaused(bool *paused)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (paused)
        {
            *paused = 0;
        }
        return result;
    }
    return channeli->getPaused(paused);
}

/*
================
Channel::setVolume
================
*/
FMOD_RESULT Channel::setVolume(float volume)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channeli->setVolume(volume, false);
}

/*
================
Channel::getVolume
================
*/
FMOD_RESULT Channel::getVolume(float *volume)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (volume)
        {
            *volume = 0;
        }
        return result;
    }
    return channeli->getVolume(volume);
}

/*
================
Channel::setFrequency
================
*/
FMOD_RESULT Channel::setFrequency(float frequency)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channeli->setFrequency(frequency);
}

/*
================
Channel::getFrequency
================
*/
FMOD_RESULT Channel::getFrequency(float *frequency)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (frequency)
        {
            *frequency = 0;
        }
        return result;
    }
    return channeli->getFrequency(frequency);
}

/*
================
Channel::setPan
================
*/
FMOD_RESULT Channel::setPan(float pan)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channeli->setPan(pan, true);
}

/*
================
Channel::getPan
================
*/
FMOD_RESULT Channel::getPan(float *pan)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (pan)
        {
            *pan = 0;
        }
        return result;
    }
    return channeli->getPan(pan);
}

/*
================
Channel::setDelay
================
*/
FMOD_RESULT Channel::setDelay(FMOD_DELAYTYPE delaytype, unsigned int delayhi, unsigned int delaylo)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channeli->setDelay(delaytype, delayhi, delaylo);
}

/*
================
Channel::getDelay
================
*/
FMOD_RESULT Channel::getDelay(FMOD_DELAYTYPE delaytype, unsigned int *delayhi, unsigned int *delaylo)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (delayhi)
        {
            *delayhi = 0;
        }
        if (delaylo)
        {
            *delaylo = 0;
        }
        return result;
    }
    return channeli->getDelay(delaytype, delayhi, delaylo);
}

/*
================
Channel::setSpeakerMix
================
*/
FMOD_RESULT Channel::setSpeakerMix(float frontleft, float frontright, float center, float lfe, float backleft, float backright, float sideleft, float sideright)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channeli->setSpeakerMix(frontleft, frontright, center, lfe, backleft, backright, sideleft, sideright, true);
}

/*
================
Channel::setSpeakerLevels
================
*/
FMOD_RESULT Channel::setSpeakerLevels(FMOD_SPEAKER speaker, float *levels, int numlevels)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channeli->setSpeakerLevels(speaker, levels, numlevels, true);
}

/*
================
Channel::getSpeakerLevels
================
*/
FMOD_RESULT Channel::getSpeakerLevels(FMOD_SPEAKER speaker, float *levels, int numlevels)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (levels)
        {
            *levels = 0;
        }
        return result;
    }
    return channeli->getSpeakerLevels(speaker, levels, numlevels);
}

/*
================
Channel::setInputChannelMix
================
*/
FMOD_RESULT Channel::setInputChannelMix(float *levels, int numlevels)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channeli->setInputChannelMix(levels, numlevels);
}

/*
================
Channel::getInputChannelMix
================
*/
FMOD_RESULT Channel::getInputChannelMix(float *levels, int numlevels)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (levels)
        {
            *levels = 0;
        }
        return result;
    }
    return channeli->getInputChannelMix(levels, numlevels);
}

/*
================
Channel::setMute
================
*/
FMOD_RESULT Channel::setMute(bool mute)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channeli->setMute(mute);
}

/*
================
Channel::getMute
================
*/
FMOD_RESULT Channel::getMute(bool *mute)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (mute)
        {
            *mute = 0;
        }
        return result;
    }
    return channeli->getMute(mute);
}

/*
================
Channel::setPriority
================
*/
FMOD_RESULT Channel::setPriority(int priority)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channeli->setPriority(priority);
}

/*
================
Channel::getPriority
================
*/
FMOD_RESULT Channel::getPriority(int *priority)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (priority)
        {
            *priority = 0;
        }
        return result;
    }
    return channeli->getPriority(priority);
}

/*
================
Channel::setPosition
================
*/
FMOD_RESULT Channel::setPosition(unsigned int position, unsigned int postype)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channeli->setPosition(position, postype);
}

/*
================
Channel::getPosition
================
*/
FMOD_RESULT Channel::getPosition(unsigned int *position, unsigned int postype)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (position)
        {
            *position = 0;
        }
        return result;
    }
    return channeli->getPosition(position, postype);
}

/*
================
Channel::setReverbProperties
================
*/
FMOD_RESULT Channel::setReverbProperties(FMOD_REVERB_CHANNELPROPERTIES const *prop)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channeli->setReverbProperties(prop);
}

/*
================
Channel::getReverbProperties
================
*/
FMOD_RESULT Channel::getReverbProperties(FMOD_REVERB_CHANNELPROPERTIES *prop)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channeli->getReverbProperties(prop);
}

/*
================
Channel::setChannelGroup
================
*/
FMOD_RESULT Channel::setChannelGroup(ChannelGroup *channelgroup)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channeli->setChannelGroup((ChannelGroupI *)channelgroup);
}

/*
================
Channel::getChannelGroup
================
*/
FMOD_RESULT Channel::getChannelGroup(ChannelGroup **channelgroup)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (channelgroup)
        {
            *channelgroup = 0;
        }
        return result;
    }
    return channeli->getChannelGroup((ChannelGroupI **)channelgroup);
}

/*
================
Channel::setCallback
================
*/
FMOD_RESULT Channel::setCallback(FMOD_CHANNEL_CALLBACKTYPE type, FMOD_RESULT (*callback)(FMOD_CHANNEL*, FMOD_CHANNEL_CALLBACKTYPE, int, unsigned int, unsigned int), int command)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channeli->setCallback(type, callback, command);
}

/*
================
Channel::set3DAttributes
================
*/
FMOD_RESULT Channel::set3DAttributes(FMOD_VECTOR const *pos, FMOD_VECTOR const *vel)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channeli->set3DAttributes(pos, vel);
}

/*
================
Channel::set3DMinMaxDistance
================
*/
FMOD_RESULT Channel::set3DMinMaxDistance(float mindistance, float maxdistance)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channeli->set3DMinMaxDistance(mindistance, maxdistance);
}

/*
================
Channel::get3DMinMaxDistance
================
*/
FMOD_RESULT Channel::get3DMinMaxDistance(float *mindistance, float *maxdistance)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (mindistance)
        {
            *mindistance = 0;
        }
        if (maxdistance)
        {
            *maxdistance = 0;
        }
        return result;
    }
    return channeli->get3DMinMaxDistance(mindistance, maxdistance);
}

/*
================
Channel::set3DConeSettings
================
*/
FMOD_RESULT Channel::set3DConeSettings(float insideconeangle, float outsideconeangle, float outsidevolume)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channeli->set3DConeSettings(insideconeangle, outsideconeangle, outsidevolume);
}

/*
================
Channel::get3DConeSettings
================
*/
FMOD_RESULT Channel::get3DConeSettings(float *insideconeangle, float *outsideconeangle, float *outsidevolume)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (insideconeangle)
        {
            *insideconeangle = 0;
        }
        if (outsideconeangle)
        {
            *outsideconeangle = 0;
        }
        if (outsidevolume)
        {
            *outsidevolume = 0;
        }
        return result;
    }
    return channeli->get3DConeSettings(insideconeangle, outsideconeangle, outsidevolume);
}

/*
================
Channel::set3DConeOrientation
================
*/
FMOD_RESULT Channel::set3DConeOrientation(FMOD_VECTOR *orientation)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channeli->set3DConeOrientation(orientation);
}

/*
================
Channel::set3DCustomRolloff
================
*/
FMOD_RESULT Channel::set3DCustomRolloff(FMOD_VECTOR *points, int numpoints)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channeli->set3DCustomRolloff(points, numpoints);
}

/*
================
Channel::get3DCustomRolloff
================
*/
FMOD_RESULT Channel::get3DCustomRolloff(FMOD_VECTOR **points, int *numpoints)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (points)
        {
            *points = 0;
        }
        if (numpoints)
        {
            *numpoints = 0;
        }
        return result;
    }
    return channeli->get3DCustomRolloff(points, numpoints);
}

/*
================
Channel::set3DOcclusion
================
*/
FMOD_RESULT Channel::set3DOcclusion(float directocclusion, float reverbocclusion)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channeli->set3DOcclusion(directocclusion, reverbocclusion);
}

/*
================
Channel::get3DOcclusion
================
*/
FMOD_RESULT Channel::get3DOcclusion(float *directocclusion, float *reverbocclusion)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (directocclusion)
        {
            *directocclusion = 0;
        }
        if (reverbocclusion)
        {
            *reverbocclusion = 0;
        }
        return result;
    }
    return channeli->get3DOcclusion(directocclusion, reverbocclusion);
}

/*
================
Channel::set3DSpread
================
*/
FMOD_RESULT Channel::set3DSpread(float angle)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channeli->set3DSpread(angle);
}

/*
================
Channel::get3DSpread
================
*/
FMOD_RESULT Channel::get3DSpread(float *angle)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (angle)
        {
            *angle = 0;
        }
        return result;
    }
    return channeli->get3DSpread(angle);
}

/*
================
Channel::set3DPanLevel
================
*/
FMOD_RESULT Channel::set3DPanLevel(float level)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channeli->set3DPanLevel(level);
}

/*
================
Channel::get3DPanLevel
================
*/
FMOD_RESULT Channel::get3DPanLevel(float *level)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (level)
        {
            *level = 0;
        }
        return result;
    }
    return channeli->get3DPanLevel(level);
}

/*
================
Channel::set3DDopplerLevel
================
*/
FMOD_RESULT Channel::set3DDopplerLevel(float level)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channeli->set3DDopplerLevel(level);
}

/*
================
Channel::get3DDopplerLevel
================
*/
FMOD_RESULT Channel::get3DDopplerLevel(float *level)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (level)
        {
            *level = 0;
        }
        return result;
    }
    return channeli->get3DDopplerLevel(level);
}

/*
================
Channel::getDSPHead
================
*/
FMOD_RESULT Channel::getDSPHead(DSP **dsp)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (dsp)
        {
            *dsp = 0;
        }
        return result;
    }
    return channeli->getDSPHead((DSPI **)dsp);
}

/*
================
Channel::addDSP
================
*/
FMOD_RESULT Channel::addDSP(DSP *dsp, DSPConnection **connection)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channeli->addDSP((DSPI *)dsp, (DSPConnectionI **)connection);
}

/*
================
Channel::isPlaying
================
*/
FMOD_RESULT Channel::isPlaying(bool *isplaying)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (isplaying)
        {
            *isplaying = 0;
        }
        return result;
    }
    return channeli->isPlaying(isplaying);
}

/*
================
Channel::isVirtual
================
*/
FMOD_RESULT Channel::isVirtual(bool *isvirtual)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (isvirtual)
        {
            *isvirtual = 0;
        }
        return result;
    }
    return channeli->isVirtual(isvirtual);
}

/*
================
Channel::getAudibility
================
*/
FMOD_RESULT Channel::getAudibility(float *audibility)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (audibility)
        {
            *audibility = 0;
        }
        return result;
    }
    return channeli->getAudibility(audibility);
}

/*
================
Channel::getCurrentSound
================
*/
FMOD_RESULT Channel::getCurrentSound(Sound **sound)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (sound)
        {
            *sound = 0;
        }
        return result;
    }
    return channeli->getCurrentSound((SoundI **)sound);
}

/*
================
Channel::getSpectrum
================
*/
FMOD_RESULT Channel::getSpectrum(float *spectrumarray, int numvalues, int channeloffset, FMOD_DSP_FFT_WINDOW windowtype)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (spectrumarray)
        {
            *spectrumarray = 0;
        }
        return result;
    }
    return channeli->getSpectrum(spectrumarray, numvalues, channeloffset, windowtype);
}

/*
================
Channel::getWaveData
================
*/
FMOD_RESULT Channel::getWaveData(float *wavearray, int numvalues, int channeloffset)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (wavearray)
        {
            *wavearray = 0;
        }
        return result;
    }
    return channeli->getWaveData(wavearray, numvalues, channeloffset);
}

/*
================
Channel::getIndex
================
*/
FMOD_RESULT Channel::getIndex(int *index)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (index)
        {
            *index = 0;
        }
        return result;
    }
    return channeli->getIndex(index);
}

/*
================
Channel::setMode
================
*/
FMOD_RESULT Channel::setMode(unsigned int mode)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channeli->setMode(mode);
}

/*
================
Channel::getMode
================
*/
FMOD_RESULT Channel::getMode(unsigned int *mode)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (mode)
        {
            *mode = 0;
        }
        return result;
    }
    return channeli->getMode(mode);
}

/*
================
Channel::setLoopCount
================
*/
FMOD_RESULT Channel::setLoopCount(int loopcount)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channeli->setLoopCount(loopcount);
}

/*
================
Channel::getLoopCount
================
*/
FMOD_RESULT Channel::getLoopCount(int *loopcount)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (loopcount)
        {
            *loopcount = 0;
        }
        return result;
    }
    return channeli->getLoopCount(loopcount);
}

/*
================
Channel::setLoopPoints
================
*/
FMOD_RESULT Channel::setLoopPoints(unsigned int loopstart, unsigned int loopstarttype, unsigned int loopend, unsigned int loopendtype)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channeli->setLoopPoints(loopstart, loopstarttype, loopend, loopendtype);
}

/*
================
Channel::getLoopPoints
================
*/
FMOD_RESULT Channel::getLoopPoints(unsigned int *loopstart, unsigned int loopstarttype, unsigned int *loopend, unsigned int loopendtype)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (loopstart)
        {
            *loopstart = 0;
        }
        if (loopend)
        {
            *loopend = 0;
        }
        return result;
    }
    return channeli->getLoopPoints(loopstart, loopstarttype, loopend, loopendtype);
}

/*
================
Channel::setUserData
================
*/
FMOD_RESULT Channel::setUserData(void *userdata)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        return result;
    }
    return channeli->setUserData(userdata);
}

/*
================
Channel::getUserData
================
*/
FMOD_RESULT Channel::getUserData(void **userdata)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (userdata)
        {
            *userdata = 0;
        }
        return result;
    }
    return channeli->getUserData(userdata);
}

/*
================
Channel::getSpeakerMix
================
*/
FMOD_RESULT Channel::getSpeakerMix(float *frontleft, float *frontright, float *center, float *lfe, float *backleft, float *backright, float *sideleft, float *sideright)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (frontleft)
        {
            *frontleft = 0;
        }
        if (frontright)
        {
            *frontright = 0;
        }
        if (center)
        {
            *center = 0;
        }
        if (lfe)
        {
            *lfe = 0;
        }
        if (backleft)
        {
            *backleft = 0;
        }
        if (backright)
        {
            *backright = 0;
        }
        if (sideleft)
        {
            *sideleft = 0;
        }
        if (sideright)
        {
            *sideright = 0;
        }
        return result;
    }
    return channeli->getSpeakerMix(frontleft, frontright, center, lfe, backleft, backright, sideleft, sideright);
}

/*
================
Channel::get3DAttributes
================
*/
FMOD_RESULT Channel::get3DAttributes(FMOD_VECTOR *pos, FMOD_VECTOR *vel)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (pos)
        {
            FMOD_Vector_Set(pos, 0.0f, 0.0f, 0.0f);
        }
        if (vel)
        {
            FMOD_Vector_Set(vel, 0.0f, 0.0f, 0.0f);
        }
        return result;
    }
    return channeli->get3DAttributes(pos, vel);
}

/*
================
Channel::get3DConeOrientation
================
*/
FMOD_RESULT Channel::get3DConeOrientation(FMOD_VECTOR *orientation)
{
    ChannelI *channeli;
    FMOD_RESULT result = ChannelI::validate(this, &channeli);
    if (result != FMOD_OK)
    {
        if (orientation)
        {
            FMOD_Vector_Set(orientation, 0.0f, 0.0f, 0.0f);
        }
        return result;
    }
    return channeli->get3DConeOrientation(orientation);
}
