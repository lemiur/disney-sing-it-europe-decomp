// fmod_eventsystemi.cpp -- The event system.
#include "fmod_eventsystemi.h"

namespace FMOD
{
/*
================
EventSystemI::getSystemObject
================
*/
FMOD_RESULT EventSystemI::getSystemObject(System **system)
{
    if (!system)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    *system = mSystem;
    return FMOD_OK;
}

/*
================
EventSystemI::getUserData
================
*/
FMOD_RESULT EventSystemI::getUserData(void **userdata)
{
    if (!userdata)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    *userdata = mUserData;
    return FMOD_OK;
}
}
