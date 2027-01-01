// fmod_musicengine.cpp -- The music system's engine.
#include "fmod_musicengine.h"

namespace FMOD
{
/*
================
CueStateTable::deactivateCue
================
*/
FMOD_RESULT CueStateTable::deactivateCue(unsigned int cue)
{
    CueState *state = findCue(cue);
    if (state)
    {
        state->mCount--;
    }

    return FMOD_OK;
}

/*
================
CueStateTable::getActivationCount
================
*/
unsigned int CueStateTable::getActivationCount(unsigned int cue) const
{
    CueState *state = findCue(cue);
    if (state)
    {
        return state->mCount;
    }

    return 0;
}

/*
================
ThemeStack::removeItem
================
*/
void ThemeStack::removeItem(unsigned int theme)
{
    unsigned int i;

    for (i = 0; i < mCount; i++)
    {
        if (mItem[i].mThemeID == theme)
        {
            break;
        }
    }

    if (i < mCount)
    {
        mCount--;
        for (; i < mCount; i++)
        {
            mItem[i] = mItem[i + 1];
        }
    }
}
}
