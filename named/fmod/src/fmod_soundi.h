// fmod_soundi.h -- The object behind a Sound handle.
#ifndef FMOD_SOUNDI_H
#define FMOD_SOUNDI_H

#include "fmod.hpp"
#include "fmod_linkedlist.h"

namespace FMOD
{
class Codec;
class SoundGroupI;
class SystemI;
class SoundI : public LinkedListNode // the table of virtual functions stands at +0x00, the node at +0x04
{
public:
    static FMOD_RESULT getBitsFromFormat(FMOD_SOUND_FORMAT format, int *bits);
    static FMOD_RESULT getSamplesFromBytes(unsigned int bytes, unsigned int *samples, int channels, FMOD_SOUND_FORMAT format)
    {
        int bits = 0;

        if (!channels)
        {
            return FMOD_ERR_INVALID_PARAM;
        }

        getBitsFromFormat(format, &bits);

        if (bits)
        {
            *samples = (unsigned int)((unsigned long)bytes * 8 / bits);
        }
        else
        {
            switch (format)
            {
                case FMOD_SOUND_FORMAT_GCADPCM:
                    *samples = bytes * 14 / 8;
                    break;
                case FMOD_SOUND_FORMAT_NONE:
                    *samples = 0;
                    break;
                case FMOD_SOUND_FORMAT_IMAADPCM:
                    *samples = bytes * 64 / 36;
                    break;
                case FMOD_SOUND_FORMAT_VAG:
                    *samples = bytes * 28 / 16;
                    break;
                case FMOD_SOUND_FORMAT_XMA:
                case FMOD_SOUND_FORMAT_MPEG:
                    *samples = bytes;
                    return FMOD_OK;
                default:
                    return FMOD_ERR_FORMAT;
            }
        }

        *samples /= channels;

        return FMOD_OK;
    }
    static FMOD_RESULT validate(Sound *sound, SoundI **soundi);
    virtual bool isStream();
    virtual FMOD_RESULT setPosition(unsigned int);
    virtual FMOD_RESULT getPosition(unsigned int*);
    virtual FMOD_RESULT release(bool);
    virtual FMOD_RESULT getSystemObject(System**);
    virtual FMOD_RESULT lock(unsigned int, unsigned int, void**, void**, unsigned int*, unsigned int*);
    virtual FMOD_RESULT unlock(void*, void*, unsigned int, unsigned int);
    virtual FMOD_RESULT setDefaults(float, float, float, int);
    virtual FMOD_RESULT getDefaults(float*, float*, float*, int*);
    virtual FMOD_RESULT setVariations(float, float, float);
    virtual FMOD_RESULT getVariations(float*, float*, float*);
    virtual FMOD_RESULT set3DMinMaxDistance(float, float);
    virtual FMOD_RESULT get3DMinMaxDistance(float*, float*);
    virtual FMOD_RESULT set3DConeSettings(float, float, float);
    virtual FMOD_RESULT get3DConeSettings(float*, float*, float*);
    virtual FMOD_RESULT set3DCustomRolloff(FMOD_VECTOR*, int);
    virtual FMOD_RESULT get3DCustomRolloff(FMOD_VECTOR**, int*);
    virtual FMOD_RESULT setSubSound(int, SoundI*);
    virtual FMOD_RESULT getSubSound(int, SoundI**);
    virtual FMOD_RESULT setSubSoundSentence(int*, int);
    virtual FMOD_RESULT getName(char*, int);
    virtual FMOD_RESULT getLength(unsigned int*, unsigned int);
    virtual FMOD_RESULT getFormat(FMOD_SOUND_TYPE*, FMOD_SOUND_FORMAT*, int*, int*);
    virtual FMOD_RESULT getNumSubSounds(int*);
    virtual FMOD_RESULT getNumTags(int*, int*);
    virtual FMOD_RESULT getTag(char const*, int, FMOD_TAG*);
    virtual FMOD_RESULT getOpenState(FMOD_OPENSTATE*, unsigned int*, bool*);
    virtual FMOD_RESULT readData(void*, unsigned int, unsigned int*);
    virtual FMOD_RESULT seekData(unsigned int);
    virtual FMOD_RESULT setSoundGroup(SoundGroupI*);
    virtual FMOD_RESULT getSoundGroup(SoundGroupI**);
    virtual FMOD_RESULT getNumSyncPoints(int*);
    virtual FMOD_RESULT getSyncPoint(int, FMOD_SYNCPOINT**);
    virtual FMOD_RESULT getSyncPointInfo(FMOD_SYNCPOINT*, char*, int, unsigned int*, unsigned int);
    virtual FMOD_RESULT addSyncPoint(unsigned int, unsigned int, char const*, FMOD_SYNCPOINT**, int, bool);
    virtual FMOD_RESULT deleteSyncPoint(FMOD_SYNCPOINT*);
    virtual FMOD_RESULT setMode(unsigned int);
    virtual FMOD_RESULT getMode(unsigned int*);
    virtual FMOD_RESULT setLoopCount(int);
    virtual FMOD_RESULT getLoopCount(int*);
    virtual FMOD_RESULT setLoopPoints(unsigned int, unsigned int, unsigned int, unsigned int);
    virtual FMOD_RESULT getLoopPoints(unsigned int*, unsigned int, unsigned int*, unsigned int);
    virtual FMOD_RESULT getMusicNumChannels(int*);
    virtual FMOD_RESULT setMusicChannelVolume(int, float);
    virtual FMOD_RESULT getMusicChannelVolume(int, float*);
    virtual FMOD_RESULT setUserData(void*);
    virtual FMOD_RESULT getUserData(void**);

    // our names; 0x130 bytes: Stream's own members start there, and SystemI holds one from +0x18 to +0x148
    FMOD_SOUND_TYPE mType; // getFormat; +0x10
    FMOD_SOUND_FORMAT mFormat; // +0x14
    unsigned int mMode; // getMode; +0x18
    char *mName; // +0x1c
    unsigned int mPosition; // setPosition; +0x20
    unsigned int mLength; // getLength; +0x24
    char mUnknown28[0x2c - 0x28];
    unsigned int mLoopStart; // +0x2c
    unsigned int mLoopLength; // +0x30
    int mLoopCount; // +0x34
    unsigned int mFlags; // +0x38
    Codec *mCodec; // +0x3c
    int mChannels; // +0x40
    float mDefaultVolume; // +0x44
    float mDefaultFrequency; // +0x48
    float mDefaultPan; // +0x4c
    int mDefaultPriority; // +0x50
    char mUnknown54[0x58 - 0x54];
    float mFrequencyVariation; // +0x58
    float mVolumeVariation; // +0x5c
    float mPanVariation; // +0x60
    float mMinDistance; // +0x64
    float mMaxDistance; // +0x68
    float mConeInsideAngle; // +0x6c
    float mConeOutsideAngle; // +0x70
    float mConeOutsideVolume; // +0x74
    FMOD_VECTOR *mRolloffPoints; // +0x78
    int mNumRolloffPoints; // +0x7c
    SoundI **mSubSound; // +0x80
    void *mSyncPoints; // +0x84
    int mNumSubSounds; // +0x88
    char mUnknown8C[0x90 - 0x8c];
    SoundI *mSubSoundParent; // +0x90
    int mSubSoundIndex; // +0x94
    void *mSubSoundList; // +0x98
    int mSubSoundListCount; // +0x9c
    char mUnknownA0[0xec - 0xa0];
    void *mUserData; // +0xec
    void *mUserDataInternal; // +0xf0
    SystemI *mSystem; // +0xf4
    unsigned int mMemoryUsed; // EventSystemI::getSoundMemoryUsed; +0xf8
    int mNumSyncPoints; // +0xfc
    LinkedListNode *mSyncPointHead; // +0x100
    LinkedListNode *mSyncPointTail; // +0x104
    void *mAsyncData; // what the thread of a non-blocking load knows; +0x108
    FMOD_OPENSTATE mOpenState; // +0x10c
    SoundGroupI *mSoundGroup; // +0x110
    LinkedListNode mSoundGroupNode; // +0x114
    int mNumPlaying; // SoundGroupI::getNumPlaying adds them up; +0x120
    void *mPCMReadCallback; // createSound's exinfo; its type is still to be written; +0x124
    void *mPCMSetPosCallback; // +0x128
    SoundI *mCallbackSound; // what the two get; +0x12c
};
}

#endif
