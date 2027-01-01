// fmod_musicengine.h -- The music system's engine: which themes play, and which cues are active.
#ifndef FMOD_MUSICENGINE_H
#define FMOD_MUSICENGINE_H

#include "fmod.hpp"
#include "fmod_linkedlist.h"

namespace FMOD
{
// our name; how often a cue was started
class CueState : public LinkedListNode
{
public:
    unsigned int mCueID;  // our name; +0x0c
    unsigned int mCount;  // our name; +0x10
};

class CueStateTable
{
public:
    FMOD_RESULT deactivateCue(unsigned int cue);
    unsigned int getActivationCount(unsigned int cue) const;

    // our name
    CueState *findCue(unsigned int cue) const
    {
        CueState *state = static_cast<CueState *>(mHead.mNodeNext);
        while (state != &mHead)
        {
            if (state->mCueID == cue)
            {
                break;
            }
            state = static_cast<CueState *>(state->mNodeNext);
        }

        if (state == &mHead)
        {
            state = 0;
        }
        return state;
    }

    LinkedListNode mHead; // our name; +0x00
};

class MusicEngine
{
public:
    FMOD_RESULT endTheme(unsigned int theme); // our parameter name
    FMOD_RESULT endCue(unsigned int cue);     // our parameter name
};

class ThemeStack
{
public:
    // our name
    struct Item
    {
        unsigned int mThemeID; // our name
        int mUnknown4;
    };

    void removeItem(unsigned int theme);

    int mUnknown0;
    unsigned int mCount; // our name; +0x04
    int mUnknown8;
    Item *mItem;         // our name; +0x0c
};
}

#endif
