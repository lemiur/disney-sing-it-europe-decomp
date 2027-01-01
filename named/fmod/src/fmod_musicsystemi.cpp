// fmod_musicsystemi.cpp -- The music system: cues, prompts and parameters.
#include "fmod_musicsystemi.h"
#include "fmod_event_memory.h"
#include "fmod_eventsystemi.h"
#include "fmod_musicengine.h"

namespace FMOD
{
/*
================
MusicPromptI::MusicPromptI
================
*/
MusicPromptI::MusicPromptI()
    : mActive(false), mEngine(0)
{
}

/*
================
MusicPromptI::init
================
*/
FMOD_RESULT MusicPromptI::init(MusicEngine *engine)
{
    mEngine = engine;
    mActive = false;

    return FMOD_OK;
}

/*
================
MusicPromptI::release
================
*/
FMOD_RESULT MusicPromptI::release()
{
    FMOD_ES_Memory_Free(31, this);

    return FMOD_OK;
}

/*
================
MusicPromptI::begin
================
*/
FMOD_RESULT MusicPromptI::begin()
{
    mActive = true;

    return FMOD_OK;
}

/*
================
MusicPromptI::end
================
*/
FMOD_RESULT MusicPromptI::end()
{
    mActive = false;

    return FMOD_OK;
}

/*
================
MusicPromptI::isActive
================
*/
FMOD_RESULT MusicPromptI::isActive(bool *active)
{
    if (!active)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *active = mActive;

    return FMOD_OK;
}

/*
================
CuePrompt::CuePrompt
================
*/
CuePrompt::CuePrompt()
    : mCueID(0), mThemeID(0)
{
}

/*
================
CuePrompt::init
================
*/
FMOD_RESULT CuePrompt::init(unsigned int cue, MusicEngine *engine)
{
    MusicPromptI::init(engine);

    mCueID = cue;
    mThemeID = 0;

    return FMOD_OK;
}

/*
================
CuePrompt::release
================
*/
FMOD_RESULT CuePrompt::release()
{
    return MusicPromptI::release();
}

/*
================
CuePrompt::end
================
*/
FMOD_RESULT CuePrompt::end()
{
    if (!mActive)
    {
        return FMOD_OK;
    }

    if (!mEngine)
    {
        return FMOD_ERR_UNINITIALIZED;
    }

    FMOD_RESULT result;

    if (mThemeID)
    {
        result = mEngine->endTheme(mThemeID);
        if (result != FMOD_OK)
        {
            return result;
        }
        mThemeID = 0;
    }

    result = mEngine->endCue(mCueID);
    if (result != FMOD_OK)
    {
        return result;
    }

    mActive = false;

    return FMOD_OK;
}
}
