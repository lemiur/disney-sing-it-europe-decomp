// fmod_plugin.cpp -- The base of all plugins.
#include "fmod_plugin.h"
#include "fmod_memory.h"

namespace FMOD
{
/*
================
Plugin::release
================
*/
FMOD_RESULT Plugin::release()
{
    FMOD_Memory_Free(30, this);

    return FMOD_OK;
}
}
