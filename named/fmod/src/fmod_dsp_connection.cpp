// fmod_dsp_connection.cpp -- The public DSPConnection: each method finds the object behind the handle and asks it.
#include "fmod_dspconnectioni.h"

using namespace FMOD;

/*
================
DSPConnection::getInput
================
*/
FMOD_RESULT DSPConnection::getInput(DSP **input)
{
    DSPConnectionI *dspconnectioni;
    FMOD_RESULT result = DSPConnectionI::validate(this, &dspconnectioni);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspconnectioni->getInput((DSPI **)input);
}

/*
================
DSPConnection::getOutput
================
*/
FMOD_RESULT DSPConnection::getOutput(DSP **output)
{
    DSPConnectionI *dspconnectioni;
    FMOD_RESULT result = DSPConnectionI::validate(this, &dspconnectioni);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspconnectioni->getOutput((DSPI **)output);
}

/*
================
DSPConnection::setMix
================
*/
FMOD_RESULT DSPConnection::setMix(float volume)
{
    DSPConnectionI *dspconnectioni;
    FMOD_RESULT result = DSPConnectionI::validate(this, &dspconnectioni);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspconnectioni->setMix(volume);
}

/*
================
DSPConnection::getMix
================
*/
FMOD_RESULT DSPConnection::getMix(float *volume)
{
    DSPConnectionI *dspconnectioni;
    FMOD_RESULT result = DSPConnectionI::validate(this, &dspconnectioni);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspconnectioni->getMix(volume);
}

/*
================
DSPConnection::setLevels
================
*/
FMOD_RESULT DSPConnection::setLevels(FMOD_SPEAKER speaker, float *levels, int numlevels)
{
    DSPConnectionI *dspconnectioni;
    FMOD_RESULT result = DSPConnectionI::validate(this, &dspconnectioni);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspconnectioni->setLevels(speaker, levels, numlevels);
}

/*
================
DSPConnection::getLevels
================
*/
FMOD_RESULT DSPConnection::getLevels(FMOD_SPEAKER speaker, float *levels, int numlevels)
{
    DSPConnectionI *dspconnectioni;
    FMOD_RESULT result = DSPConnectionI::validate(this, &dspconnectioni);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspconnectioni->getLevels(speaker, levels, numlevels);
}

/*
================
DSPConnection::setUserData
================
*/
FMOD_RESULT DSPConnection::setUserData(void *userdata)
{
    DSPConnectionI *dspconnectioni;
    FMOD_RESULT result = DSPConnectionI::validate(this, &dspconnectioni);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspconnectioni->setUserData(userdata);
}

/*
================
DSPConnection::getUserData
================
*/
FMOD_RESULT DSPConnection::getUserData(void **userdata)
{
    DSPConnectionI *dspconnectioni;
    FMOD_RESULT result = DSPConnectionI::validate(this, &dspconnectioni);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspconnectioni->getUserData(userdata);
}
