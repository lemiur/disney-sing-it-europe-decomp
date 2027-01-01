// fmod_dspconnectioni.h -- The object behind a DSPConnection handle.
#ifndef FMOD_DSPCONNECTIONI_H
#define FMOD_DSPCONNECTIONI_H

#include "fmod.hpp"
#include "fmod_plugin.h"

namespace FMOD
{
class DSPI;
class DSPConnectionI
{
public:
    static FMOD_RESULT validate(DSPConnection *dspconnection, DSPConnectionI **dspconnectioni);
    FMOD_RESULT getInput(DSPI**);
    FMOD_RESULT getLevels(FMOD_SPEAKER, float*, int);
    FMOD_RESULT getMix(float*);
    FMOD_RESULT getOutput(DSPI**);
    FMOD_RESULT getUserData(void**);
    FMOD_RESULT setLevels(FMOD_SPEAKER, float*, int);
    FMOD_RESULT setMix(float);
    FMOD_RESULT setUserData(void*);
};
}

#endif
