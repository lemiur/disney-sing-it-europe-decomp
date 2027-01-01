// fmod_reverbi.h -- The object behind a Reverb handle.
#ifndef FMOD_REVERBI_H
#define FMOD_REVERBI_H

#include "fmod.hpp"
#include "fmod_plugin.h"

namespace FMOD
{
class ReverbI
{
public:
    static FMOD_RESULT validate(Reverb *reverb, ReverbI **reverbi);
    FMOD_RESULT get3DAttributes(FMOD_VECTOR*, float*, float*);
    FMOD_RESULT getActive(bool*);
    FMOD_RESULT getProperties(FMOD_REVERB_PROPERTIES*);
    FMOD_RESULT getUserData(void**);
    FMOD_RESULT release(bool);
    FMOD_RESULT set3DAttributes(FMOD_VECTOR const*, float, float);
    FMOD_RESULT setActive(bool);
    FMOD_RESULT setProperties(FMOD_REVERB_PROPERTIES const*);
    FMOD_RESULT setUserData(void*);
};
}

#endif
