// fmod_globals.cpp -- What FMOD keeps for all of its objects.
#include "fmod_globals.h"

namespace FMOD
{
// OPEN: the file's objects (the head of the systems and the pool of memory) and their construction are not written; SystemI has to be complete first
/*
================
Global::init

An empty list of systems, and the pool that goes with it
================
*/
void Global::init()
{
    mSystemHead = (LinkedListNode *)gSystemHeadMem;
    mMemPool = (MemPool *)gSystemPoolMem;
    mUnknown14 = 0;
    mUnknown10 = 0;
    mUnknown18 = 0;
    mUnknown08 = 0;
    mUnknown1C = 0;
    mUnknown20 = 0;
    mMemTypeFlags = 0;
}
}
