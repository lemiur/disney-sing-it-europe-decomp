// fmod_reverb.cpp -- The public Reverb: each method finds the object behind the handle and asks it.
#include "fmod_reverbi.h"

using namespace FMOD;

/*
================
Reverb::release
================
*/
FMOD_RESULT Reverb::release()
{
    ReverbI *reverbi;
    FMOD_RESULT result = ReverbI::validate(this, &reverbi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return reverbi->release(true);
}

/*
================
Reverb::set3DAttributes
================
*/
FMOD_RESULT Reverb::set3DAttributes(FMOD_VECTOR const *position, float mindistance, float maxdistance)
{
    ReverbI *reverbi;
    FMOD_RESULT result = ReverbI::validate(this, &reverbi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return reverbi->set3DAttributes(position, mindistance, maxdistance);
}

/*
================
Reverb::get3DAttributes
================
*/
FMOD_RESULT Reverb::get3DAttributes(FMOD_VECTOR *position, float *mindistance, float *maxdistance)
{
    ReverbI *reverbi;
    FMOD_RESULT result = ReverbI::validate(this, &reverbi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return reverbi->get3DAttributes(position, mindistance, maxdistance);
}

/*
================
Reverb::setProperties
================
*/
FMOD_RESULT Reverb::setProperties(FMOD_REVERB_PROPERTIES const *properties)
{
    ReverbI *reverbi;
    FMOD_RESULT result = ReverbI::validate(this, &reverbi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return reverbi->setProperties(properties);
}

/*
================
Reverb::getProperties
================
*/
FMOD_RESULT Reverb::getProperties(FMOD_REVERB_PROPERTIES *properties)
{
    ReverbI *reverbi;
    FMOD_RESULT result = ReverbI::validate(this, &reverbi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return reverbi->getProperties(properties);
}

/*
================
Reverb::setActive
================
*/
FMOD_RESULT Reverb::setActive(bool active)
{
    ReverbI *reverbi;
    FMOD_RESULT result = ReverbI::validate(this, &reverbi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return reverbi->setActive(active);
}

/*
================
Reverb::getActive
================
*/
FMOD_RESULT Reverb::getActive(bool *active)
{
    ReverbI *reverbi;
    FMOD_RESULT result = ReverbI::validate(this, &reverbi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return reverbi->getActive(active);
}

/*
================
Reverb::setUserData
================
*/
FMOD_RESULT Reverb::setUserData(void *userdata)
{
    ReverbI *reverbi;
    FMOD_RESULT result = ReverbI::validate(this, &reverbi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return reverbi->setUserData(userdata);
}

/*
================
Reverb::getUserData
================
*/
FMOD_RESULT Reverb::getUserData(void **userdata)
{
    ReverbI *reverbi;
    FMOD_RESULT result = ReverbI::validate(this, &reverbi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return reverbi->getUserData(userdata);
}
