// ZoeSoundErrors.cpp -- the error check of the FMOD calls

#include "types.h"
#include "base.h"
#include "fmod/ZoeSoundFmodConstants.h"
#include "ZoeSoundConstants.h"
#include "fmod_event_calls.h"
#include "fmod_errors.h"
#include "fmod/ZoeSoundErrors.h"

namespace ZoeSound
{

/*
================
ZoeSoundErrors::ErrorCheck

Stops the game on a failed FMOD call, unless the line is 0
================
*/
void ZoeSoundErrors::ErrorCheck(int result, const char *pFile, int line)
{
    if (result)
    {
        const char *pError = FMOD_ErrorString(static_cast<FMOD_RESULT>(result));  // our name
        if (line)
        {
            ASSERT(18, false);
        }
    }
}
}
