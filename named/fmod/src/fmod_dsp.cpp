// fmod_dsp.cpp -- The public DSP: each method finds the object behind the handle and asks it.
#include "fmod_dspi.h"

using namespace FMOD;

/*
================
DSP::release
================
*/
FMOD_RESULT DSP::release()
{
    DSPI *dspi;
    FMOD_RESULT result = DSPI::validate(this, &dspi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspi->release(true);
}

/*
================
DSP::getSystemObject
================
*/
FMOD_RESULT DSP::getSystemObject(System **system)
{
    DSPI *dspi;
    FMOD_RESULT result = DSPI::validate(this, &dspi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspi->getSystemObject(system);
}

/*
================
DSP::addInput
================
*/
FMOD_RESULT DSP::addInput(DSP *target, DSPConnection **connection)
{
    DSPI *dspi;
    FMOD_RESULT result = DSPI::validate(this, &dspi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspi->addInput((DSPI *)target, (DSPConnectionI **)connection);
}

/*
================
DSP::disconnectFrom
================
*/
FMOD_RESULT DSP::disconnectFrom(DSP *target)
{
    DSPI *dspi;
    FMOD_RESULT result = DSPI::validate(this, &dspi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspi->disconnectFrom((DSPI *)target);
}

/*
================
DSP::disconnectAll
================
*/
FMOD_RESULT DSP::disconnectAll(bool inputs, bool outputs)
{
    DSPI *dspi;
    FMOD_RESULT result = DSPI::validate(this, &dspi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspi->disconnectAll(inputs, outputs);
}

/*
================
DSP::remove
================
*/
FMOD_RESULT DSP::remove()
{
    DSPI *dspi;
    FMOD_RESULT result = DSPI::validate(this, &dspi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspi->remove();
}

/*
================
DSP::getNumInputs
================
*/
FMOD_RESULT DSP::getNumInputs(int *numinputs)
{
    DSPI *dspi;
    FMOD_RESULT result = DSPI::validate(this, &dspi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspi->getNumInputs(numinputs, true);
}

/*
================
DSP::getNumOutputs
================
*/
FMOD_RESULT DSP::getNumOutputs(int *numoutputs)
{
    DSPI *dspi;
    FMOD_RESULT result = DSPI::validate(this, &dspi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspi->getNumOutputs(numoutputs, true);
}

/*
================
DSP::getInput
================
*/
FMOD_RESULT DSP::getInput(int index, DSP **input, DSPConnection **inputconnection)
{
    DSPI *dspi;
    FMOD_RESULT result = DSPI::validate(this, &dspi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspi->getInput(index, (DSPI **)input, (DSPConnectionI **)inputconnection, true);
}

/*
================
DSP::getOutput
================
*/
FMOD_RESULT DSP::getOutput(int index, DSP **output, DSPConnection **outputconnection)
{
    DSPI *dspi;
    FMOD_RESULT result = DSPI::validate(this, &dspi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspi->getOutput(index, (DSPI **)output, (DSPConnectionI **)outputconnection, true);
}

/*
================
DSP::reset
================
*/
FMOD_RESULT DSP::reset()
{
    DSPI *dspi;
    FMOD_RESULT result = DSPI::validate(this, &dspi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspi->reset();
}

/*
================
DSP::setParameter
================
*/
FMOD_RESULT DSP::setParameter(int index, float value)
{
    DSPI *dspi;
    FMOD_RESULT result = DSPI::validate(this, &dspi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspi->setParameter(index, value);
}

/*
================
DSP::getParameter
================
*/
FMOD_RESULT DSP::getParameter(int index, float *value, char *valuestr, int valuestrlen)
{
    DSPI *dspi;
    FMOD_RESULT result = DSPI::validate(this, &dspi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspi->getParameter(index, value, valuestr, valuestrlen);
}

/*
================
DSP::getNumParameters
================
*/
FMOD_RESULT DSP::getNumParameters(int *numparams)
{
    DSPI *dspi;
    FMOD_RESULT result = DSPI::validate(this, &dspi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspi->getNumParameters(numparams);
}

/*
================
DSP::getParameterInfo
================
*/
FMOD_RESULT DSP::getParameterInfo(int index, char *name, char *label, char *description, int descriptionlen, float *min, float *max)
{
    DSPI *dspi;
    FMOD_RESULT result = DSPI::validate(this, &dspi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspi->getParameterInfo(index, name, label, description, descriptionlen, min, max);
}

/*
================
DSP::showConfigDialog
================
*/
FMOD_RESULT DSP::showConfigDialog(void *hwnd, bool show)
{
    DSPI *dspi;
    FMOD_RESULT result = DSPI::validate(this, &dspi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspi->showConfigDialog(hwnd, show);
}

/*
================
DSP::getInfo
================
*/
FMOD_RESULT DSP::getInfo(char *name, unsigned int *version, int *channels, int *configwidth, int *configheight)
{
    DSPI *dspi;
    FMOD_RESULT result = DSPI::validate(this, &dspi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspi->getInfo(name, version, channels, configwidth, configheight);
}

/*
================
DSP::getType
================
*/
FMOD_RESULT DSP::getType(FMOD_DSP_TYPE *type)
{
    DSPI *dspi;
    FMOD_RESULT result = DSPI::validate(this, &dspi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspi->getType(type);
}

/*
================
DSP::setDefaults
================
*/
FMOD_RESULT DSP::setDefaults(float frequency, float volume, float pan, int priority)
{
    DSPI *dspi;
    FMOD_RESULT result = DSPI::validate(this, &dspi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspi->setDefaults(frequency, volume, pan, priority);
}

/*
================
DSP::getDefaults
================
*/
FMOD_RESULT DSP::getDefaults(float *frequency, float *volume, float *pan, int *priority)
{
    DSPI *dspi;
    FMOD_RESULT result = DSPI::validate(this, &dspi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspi->getDefaults(frequency, volume, pan, priority);
}

/*
================
DSP::setUserData
================
*/
FMOD_RESULT DSP::setUserData(void *userdata)
{
    DSPI *dspi;
    FMOD_RESULT result = DSPI::validate(this, &dspi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspi->setUserData(userdata);
}

/*
================
DSP::getUserData
================
*/
FMOD_RESULT DSP::getUserData(void **userdata)
{
    DSPI *dspi;
    FMOD_RESULT result = DSPI::validate(this, &dspi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspi->getUserData(userdata);
}

/*
================
DSP::setActive
================
*/
FMOD_RESULT DSP::setActive(bool active)
{
    DSPI *dspi;
    FMOD_RESULT result = DSPI::validate(this, &dspi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspi->setActive(active);
}

/*
================
DSP::getActive
================
*/
FMOD_RESULT DSP::getActive(bool *active)
{
    DSPI *dspi;
    FMOD_RESULT result = DSPI::validate(this, &dspi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspi->getActive(active);
}

/*
================
DSP::setBypass
================
*/
FMOD_RESULT DSP::setBypass(bool bypass)
{
    DSPI *dspi;
    FMOD_RESULT result = DSPI::validate(this, &dspi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspi->setBypass(bypass);
}

/*
================
DSP::getBypass
================
*/
FMOD_RESULT DSP::getBypass(bool *bypass)
{
    DSPI *dspi;
    FMOD_RESULT result = DSPI::validate(this, &dspi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspi->getBypass(bypass);
}

/*
================
DSP::setSpeakerActive
================
*/
FMOD_RESULT DSP::setSpeakerActive(FMOD_SPEAKER speaker, bool active)
{
    DSPI *dspi;
    FMOD_RESULT result = DSPI::validate(this, &dspi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspi->setSpeakerActive(speaker, active);
}

/*
================
DSP::getSpeakerActive
================
*/
FMOD_RESULT DSP::getSpeakerActive(FMOD_SPEAKER speaker, bool *active)
{
    DSPI *dspi;
    FMOD_RESULT result = DSPI::validate(this, &dspi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return dspi->getSpeakerActive(speaker, active);
}
