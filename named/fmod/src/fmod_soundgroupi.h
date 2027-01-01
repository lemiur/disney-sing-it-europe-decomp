// fmod_soundgroupi.h -- The object behind a SoundGroup handle.
#ifndef FMOD_SOUNDGROUPI_H
#define FMOD_SOUNDGROUPI_H

#include "fmod.hpp"
#include "fmod_plugin.h"

namespace FMOD
{
class SystemI;

class SoundGroupI : public LinkedListNode // 0x38 bytes (createSoundGroup)
{
public:
    static FMOD_RESULT validate(SoundGroup *soundgroup, SoundGroupI **soundgroupi);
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

    // our names
    SystemI *mSystem; // +0xc
    void *mUserData; // +0x10
    LinkedListNode mSoundHead; // the sounds' mSoundGroupNode; +0x14
    char *mName; // +0x20
    int mMaxAudible; // +0x24
    FMOD_SOUNDGROUP_BEHAVIOR mMaxAudibleBehavior; // +0x28
    int mPlayCount; // updateSoundGroups counts here; +0x2c
    float mMuteFadeSpeed; // +0x30
    float mVolume; // +0x34
};
}

#endif
