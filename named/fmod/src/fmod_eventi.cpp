// fmod_eventi.cpp -- An event and its instances.
#include "fmod_eventi.h"
#include "fmod_eventgroupi.h"
#include <string.h>

namespace FMOD
{
/*
================
EventI::getUserData
================
*/
FMOD_RESULT EventI::getUserData(void **userdata)
{
    if (!userdata)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    *userdata = mUserData;
    return FMOD_OK;
}

/*
================
EventI::getVolume
================
*/
FMOD_RESULT EventI::getVolume(float *volume)
{
    if (!volume)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    *volume = mVolume;
    return FMOD_OK;
}

/*
================
EventI::getParentGroup
================
*/
FMOD_RESULT EventI::getParentGroup(EventGroup **group)
{
    if (!group)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    *group = mParentGroup;
    return FMOD_OK;
}

/*
================
EventI::get3DAttributes
================
*/
FMOD_RESULT EventI::get3DAttributes(FMOD_VECTOR *position, FMOD_VECTOR *velocity, FMOD_VECTOR *orientation)
{
    if (position)
    {
        memcpy(position, &mPosition, sizeof(mPosition));
    }
    if (velocity)
    {
        memcpy(velocity, &mVelocity, sizeof(mVelocity));
    }
    if (orientation)
    {
        memcpy(orientation, &mOrientation, sizeof(mOrientation));
    }
    return FMOD_OK;
}
}
