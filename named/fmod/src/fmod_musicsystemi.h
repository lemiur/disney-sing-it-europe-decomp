// fmod_musicsystemi.h -- The objects behind the handles of the music system.
#ifndef FMOD_MUSICSYSTEMI_H
#define FMOD_MUSICSYSTEMI_H

#include "fmod_event.hpp"

namespace FMOD
{
class MusicEngine;

class MusicPromptI : public MusicPrompt
{
public:
    MusicPromptI();

    FMOD_RESULT init(MusicEngine *engine); // our parameter name
    virtual FMOD_RESULT release();
    virtual FMOD_RESULT begin();
    virtual FMOD_RESULT end();
    virtual FMOD_RESULT isActive(bool *active);

    bool mActive;         // our name; +0x04
    MusicEngine *mEngine; // our name; +0x08
};

class CuePrompt : public MusicPromptI
{
public:
    CuePrompt();

    FMOD_RESULT init(unsigned int cue, MusicEngine *engine); // our parameter names
    virtual FMOD_RESULT release();
    virtual FMOD_RESULT end();

    unsigned int mCueID;   // our name; +0x0c
    unsigned int mThemeID; // our name; +0x10, 0 if no theme was begun
};
}

#endif
