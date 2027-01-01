// fmod_soundgroup.cpp -- The public SoundGroup: each method finds the object behind the handle and asks it.
#include "fmod_soundgroupi.h"

using namespace FMOD;

/*
================
SoundGroup::release
================
*/
FMOD_RESULT SoundGroup::release()
{
    SoundGroupI *soundgroupi;
    FMOD_RESULT result = SoundGroupI::validate(this, &soundgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return soundgroupi->release();
}

/*
================
SoundGroup::getSystemObject
================
*/
FMOD_RESULT SoundGroup::getSystemObject(System **system)
{
    SoundGroupI *soundgroupi;
    FMOD_RESULT result = SoundGroupI::validate(this, &soundgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return soundgroupi->getSystemObject(system);
}

/*
================
SoundGroup::setMaxAudible
================
*/
FMOD_RESULT SoundGroup::setMaxAudible(int maxaudible)
{
    SoundGroupI *soundgroupi;
    FMOD_RESULT result = SoundGroupI::validate(this, &soundgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return soundgroupi->setMaxAudible(maxaudible);
}

/*
================
SoundGroup::getMaxAudible
================
*/
FMOD_RESULT SoundGroup::getMaxAudible(int *maxaudible)
{
    SoundGroupI *soundgroupi;
    FMOD_RESULT result = SoundGroupI::validate(this, &soundgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return soundgroupi->getMaxAudible(maxaudible);
}

/*
================
SoundGroup::setMaxAudibleBehavior
================
*/
FMOD_RESULT SoundGroup::setMaxAudibleBehavior(FMOD_SOUNDGROUP_BEHAVIOR behavior)
{
    SoundGroupI *soundgroupi;
    FMOD_RESULT result = SoundGroupI::validate(this, &soundgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return soundgroupi->setMaxAudibleBehavior(behavior);
}

/*
================
SoundGroup::getMaxAudibleBehavior
================
*/
FMOD_RESULT SoundGroup::getMaxAudibleBehavior(FMOD_SOUNDGROUP_BEHAVIOR *behavior)
{
    SoundGroupI *soundgroupi;
    FMOD_RESULT result = SoundGroupI::validate(this, &soundgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return soundgroupi->getMaxAudibleBehavior(behavior);
}

/*
================
SoundGroup::setMuteFadeSpeed
================
*/
FMOD_RESULT SoundGroup::setMuteFadeSpeed(float speed)
{
    SoundGroupI *soundgroupi;
    FMOD_RESULT result = SoundGroupI::validate(this, &soundgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return soundgroupi->setMuteFadeSpeed(speed);
}

/*
================
SoundGroup::getMuteFadeSpeed
================
*/
FMOD_RESULT SoundGroup::getMuteFadeSpeed(float *speed)
{
    SoundGroupI *soundgroupi;
    FMOD_RESULT result = SoundGroupI::validate(this, &soundgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return soundgroupi->getMuteFadeSpeed(speed);
}

/*
================
SoundGroup::setVolume
================
*/
FMOD_RESULT SoundGroup::setVolume(float volume)
{
    SoundGroupI *soundgroupi;
    FMOD_RESULT result = SoundGroupI::validate(this, &soundgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return soundgroupi->setVolume(volume);
}

/*
================
SoundGroup::getVolume
================
*/
FMOD_RESULT SoundGroup::getVolume(float *volume)
{
    SoundGroupI *soundgroupi;
    FMOD_RESULT result = SoundGroupI::validate(this, &soundgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return soundgroupi->getVolume(volume);
}

/*
================
SoundGroup::stop
================
*/
FMOD_RESULT SoundGroup::stop()
{
    SoundGroupI *soundgroupi;
    FMOD_RESULT result = SoundGroupI::validate(this, &soundgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return soundgroupi->stop();
}

/*
================
SoundGroup::getName
================
*/
FMOD_RESULT SoundGroup::getName(char *name, int namelen)
{
    SoundGroupI *soundgroupi;
    FMOD_RESULT result = SoundGroupI::validate(this, &soundgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return soundgroupi->getName(name, namelen);
}

/*
================
SoundGroup::getNumSounds
================
*/
FMOD_RESULT SoundGroup::getNumSounds(int *numsounds)
{
    SoundGroupI *soundgroupi;
    FMOD_RESULT result = SoundGroupI::validate(this, &soundgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return soundgroupi->getNumSounds(numsounds);
}

/*
================
SoundGroup::getSound
================
*/
FMOD_RESULT SoundGroup::getSound(int index, Sound **sound)
{
    SoundGroupI *soundgroupi;
    FMOD_RESULT result = SoundGroupI::validate(this, &soundgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return soundgroupi->getSound(index, sound);
}

/*
================
SoundGroup::getNumPlaying
================
*/
FMOD_RESULT SoundGroup::getNumPlaying(int *numplaying)
{
    SoundGroupI *soundgroupi;
    FMOD_RESULT result = SoundGroupI::validate(this, &soundgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return soundgroupi->getNumPlaying(numplaying);
}

/*
================
SoundGroup::setUserData
================
*/
FMOD_RESULT SoundGroup::setUserData(void *userdata)
{
    SoundGroupI *soundgroupi;
    FMOD_RESULT result = SoundGroupI::validate(this, &soundgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return soundgroupi->setUserData(userdata);
}

/*
================
SoundGroup::getUserData
================
*/
FMOD_RESULT SoundGroup::getUserData(void **userdata)
{
    SoundGroupI *soundgroupi;
    FMOD_RESULT result = SoundGroupI::validate(this, &soundgroupi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return soundgroupi->getUserData(userdata);
}
