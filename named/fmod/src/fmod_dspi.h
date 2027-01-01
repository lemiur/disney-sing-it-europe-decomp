// fmod_dspi.h -- The object behind a DSP handle.
#ifndef FMOD_DSPI_H
#define FMOD_DSPI_H

#include "fmod.hpp"
#include "fmod_plugin.h"

struct FMOD_DSP_PARAMETERDESC
{
    float min;
    float max;
    float defaultval;
    char name[16];
    char label[16];
    const char *description;
};

struct FMOD_DSP_DESCRIPTION
{
    char name[32];
    unsigned int version;
    int channels;
    void *create; // the callbacks' types are still to be written
    void *release;
    void *reset;
    void *read;
    void *setposition;
    int numparameters;
    FMOD_DSP_PARAMETERDESC *paramdesc;
    void *setparameter;
    void *getparameter;
    void *config;
    int configwidth;
    int configheight;
    void *userdata;
};

namespace FMOD
{
class DSPConnectionI;

// 0x84 bytes (the getDescriptionEx functions clear them)
struct FMOD_DSP_DESCRIPTION_EX : public FMOD_DSP_DESCRIPTION
{
    // our names
    LinkedListNode mNode; // +0x5c
    int mCategory; // +0x68
    FMOD_DSP_TYPE mType; // +0x6c
    int mSize; // of the unit's object; +0x70
    char mUnknown74[0x84 - 0x74];
};


enum FMOD_DSP_OSCILLATOR
{
    FMOD_DSP_OSCILLATOR_TYPE,
    FMOD_DSP_OSCILLATOR_RATE
};

enum FMOD_DSP_NORMALIZE
{
    FMOD_DSP_NORMALIZE_FADETIME,
    FMOD_DSP_NORMALIZE_THRESHHOLD,
    FMOD_DSP_NORMALIZE_MAXAMP
};

// the part of a DSPI that its plugin sees
struct FMOD_DSP_STATE
{
    FMOD_DSP *instance;
    void *plugindata;
    unsigned short speakermask;
};
class DSPI : public Plugin, public FMOD_DSP_STATE
{
public:
    static FMOD_RESULT validate(DSP *dsp, DSPI **dspi);
    virtual FMOD_RESULT execute(void*, void**, unsigned int*, int, int*, FMOD_SPEAKERMODE);
    virtual FMOD_RESULT execute(float*, float**, unsigned int*, int, int*, FMOD_SPEAKERMODE);
    virtual FMOD_RESULT alloc(FMOD_DSP_DESCRIPTION_EX*);
    virtual FMOD_RESULT setPosition(unsigned int, bool);
    virtual FMOD_RESULT release(bool);
    virtual FMOD_RESULT getSystemObject(System**);
    virtual FMOD_RESULT addInput(DSPI*, DSPConnectionI**);
    virtual FMOD_RESULT remove();
    virtual FMOD_RESULT reset();
    virtual FMOD_RESULT setParameter(int, float);
    virtual FMOD_RESULT getParameter(int, float*, char*, int);
    virtual FMOD_RESULT getNumParameters(int*);
    virtual FMOD_RESULT getParameterInfo(int, char*, char*, char*, int, float*, float*);
    virtual FMOD_RESULT showConfigDialog(void*, bool);
    virtual FMOD_RESULT getInfo(char*, unsigned int*, int*, int*, int*);
    virtual FMOD_RESULT getType(FMOD_DSP_TYPE*);
    virtual FMOD_RESULT setDefaults(float, float, float, int);
    virtual FMOD_RESULT getDefaults(float*, float*, float*, int*);
    virtual FMOD_RESULT setTargetFrequency(int);
    virtual FMOD_RESULT getTargetFrequency(int*);
    FMOD_RESULT disconnectAll(bool, bool);
    FMOD_RESULT disconnectFrom(DSPI*);
    FMOD_RESULT getInput(int, DSPI**, DSPConnectionI**, bool);
    FMOD_RESULT getNumInputs(int*, bool);
    FMOD_RESULT getNumOutputs(int*, bool);
    FMOD_RESULT getOutput(int, DSPI**, DSPConnectionI**, bool);
    FMOD_RESULT getUserData(void**);
    FMOD_RESULT setUserData(void*);
    FMOD_RESULT setActive(bool active)
    {
        if (active)
        {
            mFlags |= 2;
        }
        else
        {
            mFlags &= ~2;
        }
        return FMOD_OK;
    }
    FMOD_RESULT getActive(bool *active)
    {
        if (mFlags & 2)
        {
            *active = true;
        }
        else
        {
            *active = false;
        }
        return FMOD_OK;
    }
    FMOD_RESULT setBypass(bool bypass)
    {
        if (bypass)
        {
            mFlags |= 4;
        }
        else
        {
            mFlags &= ~4;
        }
        return FMOD_OK;
    }
    FMOD_RESULT getBypass(bool *bypass)
    {
        if (mFlags & 4)
        {
            *bypass = true;
        }
        else
        {
            *bypass = false;
        }
        return FMOD_OK;
    }
    FMOD_RESULT setSpeakerActive(FMOD_SPEAKER speaker, bool active)
    {
        if (active)
        {
            speakermask |= 1 << speaker;
        }
        else
        {
            speakermask &= ~(1 << speaker);
        }
        return FMOD_OK;
    }
    FMOD_RESULT getSpeakerActive(FMOD_SPEAKER speaker, bool *active)
    {
        bool isActive = (speakermask >> speaker) & 1;
        if (isActive)
        {
            *active = true;
        }
        else
        {
            *active = false;
        }
        return FMOD_OK;
    }

    // our names; Plugin ends at 0x18, FMOD_DSP_STATE at 0x24. 0x10c bytes: DSPFilter adds no members, and theirs start there
    LinkedListNode mInputHead; // +0x24
    LinkedListNode mOutputHead; // +0x30
    int mNumInputs; // +0x3c
    int mNumOutputs; // +0x40
    char mUnknown44[0x48 - 0x44];
    int mTargetFrequency; // +0x48
    int mTreeLevel; // +0x4c
    char mUnknown50[0x54 - 0x50];
    FMOD_DSP_DESCRIPTION_EX mDescription; // getType reads its mType; +0x54
    float mDefaultVolume; // +0xd8
    float mDefaultFrequency; // +0xdc
    float mDefaultPan; // +0xe0
    int mDefaultPriority; // +0xe4
    char mUnknownE8[0xf0 - 0xe8];
    int mFlags; // +0xf0
    bool *mVisited; // resetVisited; the constructor points it at +0xf8; +0xf4
    char mUnknownF8[0x10c - 0xf8];
};
}

#endif
