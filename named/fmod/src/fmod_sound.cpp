// fmod_sound.cpp -- The public Sound: each method finds the object behind the handle and asks it.
#include "fmod_soundi.h"

using namespace FMOD;

/*
================
Sound::release
================
*/
FMOD_RESULT Sound::release()
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return soundi->release(true);
}

/*
================
Sound::getSystemObject
================
*/
FMOD_RESULT Sound::getSystemObject(System **system)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return soundi->getSystemObject(system);
}

/*
================
Sound::lock
================
*/
FMOD_RESULT Sound::lock(unsigned int offset, unsigned int length, void **ptr1, void **ptr2, unsigned int *len1, unsigned int *len2)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->lock(offset, length, ptr1, ptr2, len1, len2);
}

/*
================
Sound::unlock
================
*/
FMOD_RESULT Sound::unlock(void *ptr1, void *ptr2, unsigned int len1, unsigned int len2)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->unlock(ptr1, ptr2, len1, len2);
}

/*
================
Sound::setDefaults
================
*/
FMOD_RESULT Sound::setDefaults(float frequency, float volume, float pan, int priority)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->setDefaults(frequency, volume, pan, priority);
}

/*
================
Sound::getDefaults
================
*/
FMOD_RESULT Sound::getDefaults(float *frequency, float *volume, float *pan, int *priority)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->getDefaults(frequency, volume, pan, priority);
}

/*
================
Sound::setVariations
================
*/
FMOD_RESULT Sound::setVariations(float frequencyvar, float volumevar, float panvar)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->setVariations(frequencyvar, volumevar, panvar);
}

/*
================
Sound::getVariations
================
*/
FMOD_RESULT Sound::getVariations(float *frequencyvar, float *volumevar, float *panvar)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->getVariations(frequencyvar, volumevar, panvar);
}

/*
================
Sound::set3DMinMaxDistance
================
*/
FMOD_RESULT Sound::set3DMinMaxDistance(float min, float max)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->set3DMinMaxDistance(min, max);
}

/*
================
Sound::get3DMinMaxDistance
================
*/
FMOD_RESULT Sound::get3DMinMaxDistance(float *min, float *max)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->get3DMinMaxDistance(min, max);
}

/*
================
Sound::set3DConeSettings
================
*/
FMOD_RESULT Sound::set3DConeSettings(float insideconeangle, float outsideconeangle, float outsidevolume)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->set3DConeSettings(insideconeangle, outsideconeangle, outsidevolume);
}

/*
================
Sound::get3DConeSettings
================
*/
FMOD_RESULT Sound::get3DConeSettings(float *insideconeangle, float *outsideconeangle, float *outsidevolume)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->get3DConeSettings(insideconeangle, outsideconeangle, outsidevolume);
}

/*
================
Sound::set3DCustomRolloff
================
*/
FMOD_RESULT Sound::set3DCustomRolloff(FMOD_VECTOR *points, int numpoints)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->set3DCustomRolloff(points, numpoints);
}

/*
================
Sound::get3DCustomRolloff
================
*/
FMOD_RESULT Sound::get3DCustomRolloff(FMOD_VECTOR **points, int *numpoints)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->get3DCustomRolloff(points, numpoints);
}

/*
================
Sound::setSubSound
================
*/
FMOD_RESULT Sound::setSubSound(int index, Sound *subsound)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->setSubSound(index, (SoundI *)subsound);
}

/*
================
Sound::getSubSound
================
*/
FMOD_RESULT Sound::getSubSound(int index, Sound **subsound)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->getSubSound(index, (SoundI **)subsound);
}

/*
================
Sound::setSubSoundSentence
================
*/
FMOD_RESULT Sound::setSubSoundSentence(int *subsoundlist, int numsubsounds)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->setSubSoundSentence(subsoundlist, numsubsounds);
}

/*
================
Sound::getName
================
*/
FMOD_RESULT Sound::getName(char *name, int namelen)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->getName(name, namelen);
}

/*
================
Sound::getLength
================
*/
FMOD_RESULT Sound::getLength(unsigned int *length, unsigned int lengthtype)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->getLength(length, lengthtype);
}

/*
================
Sound::getFormat
================
*/
FMOD_RESULT Sound::getFormat(FMOD_SOUND_TYPE *type, FMOD_SOUND_FORMAT *format, int *channels, int *bits)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->getFormat(type, format, channels, bits);
}

/*
================
Sound::getNumSubSounds
================
*/
FMOD_RESULT Sound::getNumSubSounds(int *numsubsounds)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->getNumSubSounds(numsubsounds);
}

/*
================
Sound::getNumTags
================
*/
FMOD_RESULT Sound::getNumTags(int *numtags, int *numtagsupdated)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->getNumTags(numtags, numtagsupdated);
}

/*
================
Sound::getTag
================
*/
FMOD_RESULT Sound::getTag(char const *name, int index, FMOD_TAG *tag)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->getTag(name, index, tag);
}

/*
================
Sound::getOpenState
================
*/
FMOD_RESULT Sound::getOpenState(FMOD_OPENSTATE *openstate, unsigned int *percentbuffered, bool *starving)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return soundi->getOpenState(openstate, percentbuffered, starving);
}

/*
================
Sound::readData
================
*/
FMOD_RESULT Sound::readData(void *buffer, unsigned int lenbytes, unsigned int *read)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->readData(buffer, lenbytes, read);
}

/*
================
Sound::seekData
================
*/
FMOD_RESULT Sound::seekData(unsigned int pcm)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->seekData(pcm);
}

/*
================
Sound::setSoundGroup
================
*/
FMOD_RESULT Sound::setSoundGroup(SoundGroup *soundgroup)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->setSoundGroup((SoundGroupI *)soundgroup);
}

/*
================
Sound::getSoundGroup
================
*/
FMOD_RESULT Sound::getSoundGroup(SoundGroup **soundgroup)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->getSoundGroup((SoundGroupI **)soundgroup);
}

/*
================
Sound::getNumSyncPoints
================
*/
FMOD_RESULT Sound::getNumSyncPoints(int *numsyncpoints)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->getNumSyncPoints(numsyncpoints);
}

/*
================
Sound::getSyncPoint
================
*/
FMOD_RESULT Sound::getSyncPoint(int index, FMOD_SYNCPOINT **point)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->getSyncPoint(index, point);
}

/*
================
Sound::getSyncPointInfo
================
*/
FMOD_RESULT Sound::getSyncPointInfo(FMOD_SYNCPOINT *point, char *name, int namelen, unsigned int *offset, unsigned int offsettype)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->getSyncPointInfo(point, name, namelen, offset, offsettype);
}

/*
================
Sound::addSyncPoint
================
*/
FMOD_RESULT Sound::addSyncPoint(unsigned int offset, unsigned int offsettype, char const *name, FMOD_SYNCPOINT **point)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->addSyncPoint(offset, offsettype, name, point, -1, true);
}

/*
================
Sound::deleteSyncPoint
================
*/
FMOD_RESULT Sound::deleteSyncPoint(FMOD_SYNCPOINT *point)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->deleteSyncPoint(point);
}

/*
================
Sound::setMode
================
*/
FMOD_RESULT Sound::setMode(unsigned int mode)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->setMode(mode);
}

/*
================
Sound::getMode
================
*/
FMOD_RESULT Sound::getMode(unsigned int *mode)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->getMode(mode);
}

/*
================
Sound::setLoopCount
================
*/
FMOD_RESULT Sound::setLoopCount(int loopcount)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->setLoopCount(loopcount);
}

/*
================
Sound::getLoopCount
================
*/
FMOD_RESULT Sound::getLoopCount(int *loopcount)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->getLoopCount(loopcount);
}

/*
================
Sound::setLoopPoints
================
*/
FMOD_RESULT Sound::setLoopPoints(unsigned int loopstart, unsigned int loopstarttype, unsigned int loopend, unsigned int loopendtype)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->setLoopPoints(loopstart, loopstarttype, loopend, loopendtype);
}

/*
================
Sound::getLoopPoints
================
*/
FMOD_RESULT Sound::getLoopPoints(unsigned int *loopstart, unsigned int loopstarttype, unsigned int *loopend, unsigned int loopendtype)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->getLoopPoints(loopstart, loopstarttype, loopend, loopendtype);
}

/*
================
Sound::getMusicNumChannels
================
*/
FMOD_RESULT Sound::getMusicNumChannels(int *numchannels)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->getMusicNumChannels(numchannels);
}

/*
================
Sound::setMusicChannelVolume
================
*/
FMOD_RESULT Sound::setMusicChannelVolume(int channel, float volume)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->setMusicChannelVolume(channel, volume);
}

/*
================
Sound::getMusicChannelVolume
================
*/
FMOD_RESULT Sound::getMusicChannelVolume(int channel, float *volume)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->getMusicChannelVolume(channel, volume);
}

/*
================
Sound::setUserData
================
*/
FMOD_RESULT Sound::setUserData(void *userdata)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (soundi->mOpenState != FMOD_OPENSTATE_READY)
    {
        return FMOD_ERR_NOTREADY;
    }
    return soundi->setUserData(userdata);
}

/*
================
Sound::getUserData
================
*/
FMOD_RESULT Sound::getUserData(void **userdata)
{
    SoundI *soundi;
    FMOD_RESULT result = SoundI::validate(this, &soundi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return soundi->getUserData(userdata);
}
