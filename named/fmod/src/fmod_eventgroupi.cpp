// fmod_eventgroupi.cpp -- A group of events.
#include "fmod_eventgroupi.h"

namespace FMOD
{
/*
================
EventGroupI::getState
================
*/
FMOD_RESULT EventGroupI::getState(unsigned int *state)
{
    if (!state)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    *state = 0;
    if (mLoadResult != FMOD_OK)
    {
        *state = 4;
        return mLoadResult;
    }
    if (mNumPlaying > 0)
    {
        *state = 8;
    }
    if (mLoadCount > 0)
    {
        *state |= 2;
    }
    return FMOD_OK;
}

/*
================
EventGroupI::getUserData
================
*/
FMOD_RESULT EventGroupI::getUserData(void **userdata)
{
    if (!userdata)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    *userdata = mUserData;
    return FMOD_OK;
}
}
