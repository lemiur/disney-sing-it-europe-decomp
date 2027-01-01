// asset_memory_ps2.cpp -- PlayStation 2 asset memory heap allocation and watermarks

#include "game.h"

static const unsigned int DEFAULT_ALIGN = 16;

/*
================
InitAssetMemory

Binds the asset memory heap and logs how many bytes are free
================
*/
void InitAssetMemory()
{
    shellMemoryBindHeap(SHELLMEMORY_HEAP0);
    unsigned int avail = shellMemoryAvail();
    zoePrintf("InitAssetMemory %d bytes avail\n", avail);
}

/*
================
AllocateAssetMemory

Requests a 16-byte aligned block only if the size is strictly below the available space. Otherwise logs both sizes and returns NULL.
================
*/
void *AllocateAssetMemory(unsigned int amount)
{
    void *mem = NULL;
    int available = shellMemoryAvail();
    if (amount < available)
    {
        mem = shellMemoryAllocate(DEFAULT_ALIGN, amount);
    }
    else
    {
        zoePrintf("Failed to allocate %d bytes of asset memory\n", amount);
        zoePrintf("Only %d remain\n", available);
    }
    return mem;
}

/*
================
PlaceAssetMemoryWaterMark

Creates and binds a sub-heap at the current allocation point and returns its handle as a watermark
================
*/
unsigned int PlaceAssetMemoryWaterMark()
{
    int h = shellMemoryCreateHeap(NULL, 0);
    shellMemoryBindHeap(h);
    unsigned int u = h;
    return u;
}

/*
================
RestoreAssetMemoryWaterMark

Binds and resets the heap identified by the watermark
================
*/
void RestoreAssetMemoryWaterMark(unsigned int u)
{
    int h = u;
    shellMemoryBindHeap(h);
    shellMemoryResetHeap();
}

/*
================
AssetMemoryRemaining

Returns the number of free bytes left in the current asset heap
================
*/
unsigned int AssetMemoryRemaining()
{
    unsigned int size = shellMemoryAvail();
    return size;
}
