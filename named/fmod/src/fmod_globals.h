// fmod_globals.h -- What FMOD keeps for all of its objects.
#ifndef FMOD_GLOBALS_H
#define FMOD_GLOBALS_H

#include "fmod.h"
#include "fmod_linkedlist.h"
#include "fmod_os_misc.h"

namespace FMOD
{
struct MemBlockHeader // our name; in front of each piece of memory from the pool
{
    int mSize; // our name; +0x00
    char mUnknown04[0x10 - 0x04];
};

class MemPool
{
public:
    MemPool();
    void close();
    int getSize(void *ptr, const char *file, int line);                                        // our parameter names
    void *alloc(int size, const char *file, int line, unsigned int type, bool clear);          // our parameter names
    void *calloc(int size, const char *file, int line, unsigned int type);
    void *realloc(void *ptr, int size, const char *file, int line, unsigned int type);
    void free(void *ptr, const char *file, int line, unsigned int type);
    FMOD_RESULT init(void *poolmem, int poollen, int blocksize);
    int getCurrentThreadID(unsigned int id);

    // our names
    void *mData; // +0x00
    int mUnknown04;
    bool mCustom; // +0x08
    int mUnknown0C;
    int mUnknown10;
    int mUnknown14;
    int mUnknown18;
    int mCurrentAllocated[32];    // +0x1c, by thread; 0 is the total
    int mUnknown9C;
    unsigned int mThreadID[32];   // +0xa0
    int mMaxAllocated;            // +0x120
    char mUnknown124[0x130 - 0x124];
    FMOD_MEMORY_ALLOCCALLBACK mAlloc;     // +0x130
    FMOD_MEMORY_REALLOCCALLBACK mRealloc; // +0x134
    FMOD_MEMORY_FREECALLBACK mFree;       // +0x138
    FMOD_OS_CRITICALSECTION *mCrit;       // +0x13c
};

class Global
{
public:
    void init();

    LinkedListNode *mSystemHead; // our name; +0x00, the systems that exist
    MemPool *mMemPool;           // our name; +0x04
    int mUnknown08;
    char mUnknown0C[0x10 - 0x0C];
    int mUnknown10;
    int mUnknown14;
    int mUnknown18;
    int mUnknown1C;
    int mUnknown20;
    FMOD_MEMORY_TYPE mMemTypeFlags; // our name; +0x24
};

extern Global *gGlobal;
extern char gSystemHeadMem[]; // the SystemI that heads the list of systems
extern char gSystemPoolMem[]; // the MemPool of all of them
extern Global gGlobalMem;
}

#endif
