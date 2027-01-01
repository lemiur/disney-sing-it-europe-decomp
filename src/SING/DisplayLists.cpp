// DisplayLists.cpp -- double-buffered display list memory for drawing each frame

#include "game.h"

static const int SIZE = 561152;
static char *g_lists[2];
static int g_frame;
static char *AllocateListMemory();
static bool ThisPlatformHasDListsInAssetMem();

/*
================
InitDisplayLists

Allocates the two frame display list buffers, selects the first one, and logs heap usage before and after
================
*/
void InitDisplayLists()
{
    zoePrintf("InitDisplayLists\n");
    zoePrintf("Before\n:");
    HeapReport();
    for (int i = 0; i < 2; i++)
    {
        zoePrintf("list %d\n", i);
        char *list = AllocateListMemory();
        zoePrintf("%x\n", list);
        ASSERT(33, list);
        g_lists[i] = list;
    }
    g_frame = 0;
    zoePrintf("After Display Lists:\n");
    HeapReport();
}

/*
================
AllocateListMemory

Allocates one display list buffer from asset memory or the general heap depending on the platform
================
*/
static char *AllocateListMemory()
{
    char *mem = NULL;
    bool assetMem = ThisPlatformHasDListsInAssetMem();
    if (assetMem)
    {
        mem = (char *) AllocateAssetMemory(SIZE);
    }
    else
    {
        mem = new char[SIZE];
    }
    ASSERT(53, mem);
    return mem;
}

/*
================
ThisPlatformHasDListsInAssetMem

Selects asset memory for display lists on PS2
================
*/
static bool ThisPlatformHasDListsInAssetMem()
{
    bool asset = false;
    asset = true;
    return asset;
}

/*
================
GetDisplayList

Returns the display list buffer for the current frame
================
*/
char *GetDisplayList()
{
    return g_lists[g_frame];
}

/*
================
GetDisplayListSize
================
*/
unsigned int GetDisplayListSize()
{
    return SIZE;
}

/*
================
CacheFlushDisplayList

Flushes the whole cache, not only the display list. Nothing calls it.
================
*/
void CacheFlushDisplayList()
{
    FlushCache(0);
}

/*
================
SwapDisplayList

Switches between the two display list buffers for the next frame
================
*/
void SwapDisplayList()
{
    g_frame = 1 - g_frame;
}
