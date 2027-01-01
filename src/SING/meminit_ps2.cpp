// meminit_ps2.cpp -- PlayStation 2 heap initialisation and devkit detection

#include "game.h"

static bool g_initted = false;
static const unsigned int ONE_MEGABYTE = 1048576;
static bool DiscoverDevkit();

/*
================
MemInit

Initialises the shell heap once. Reserves 96 MiB on a detected devkit and selects a disc build otherwise.
================
*/
void MemInit()
{
    if (g_initted)
    {
        return;
    }
    unsigned int heapSize = 12 * ONE_MEGABYTE;
    shellMemoryInit(heapSize);
    bool devkit = DiscoverDevkit();
    g_diskbuild = !devkit;
    if (devkit)
    {
        unsigned int extra_size = 96 * ONE_MEGABYTE;
        zoePrintf("Running on a devkit. Allocating %d bytes\n", extra_size);
        void *extra_mem = shellMemoryAllocate(4, extra_size);
        ASSERT(38, extra_mem);
    }
    zoePrintf("shellMemoryInit called. %d bytes availble to shell\n", shellMemoryAvail());
    g_initted = true;
}

/*
================
DiscoverDevkit

Returns true if more than 32 MiB of shell memory is available, indicating a devkit
================
*/
static bool DiscoverDevkit()
{
    unsigned int available = shellMemoryAvail();
    bool devkit = available > 32 * ONE_MEGABYTE;
    return devkit;
}
