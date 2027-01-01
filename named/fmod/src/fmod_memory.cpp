// fmod_memory.cpp -- FMOD's pool of memory and the functions that use it.
#include "fmod_memory.h"

using namespace FMOD;

/*
================
FMOD_Memory_allocC
================
*/
extern "C" void *FMOD_Memory_allocC(int size, const char *file, int line)
{
    return gGlobal->mMemPool->alloc(size, file, line, 0, false);
}

/*
================
FMOD_Memory_callocC
================
*/
extern "C" void *FMOD_Memory_callocC(int size, const char *file, int line)
{
    void *memory = gGlobal->mMemPool->alloc(size, file, line, 0, true);
    if (!memory)
    {
        return 0;
    }
    return memory;
}

/*
================
FMOD_Memory_reallocC
================
*/
extern "C" void *FMOD_Memory_reallocC(void *ptr, int size, const char *file, int line)
{
    return gGlobal->mMemPool->realloc(ptr, size, file, line, 0);
}

/*
================
FMOD_Memory_freeC
================
*/
extern "C" void FMOD_Memory_freeC(void *ptr, const char *file, int line)
{
    gGlobal->mMemPool->free(ptr, file, line, 0);
}

namespace FMOD
{
/*
================
MemSingleton::alloc

The first user asks the pool for the memory; the others get the same
================
*/
void *MemSingleton::alloc(int size, const char *file, int line)
{
    if (!mCount)
    {
        mMemory = gGlobal->mMemPool->alloc(size, file, line, 0, false);
    }
    mCount++;

    return mMemory;
}

/*
================
MemSingleton::free

The last user gives the memory back
================
*/
void MemSingleton::free(const char *file, int line)
{
    if (mCount && --mCount)
    {
        return;
    }
    if (mMemory)
    {
        gGlobal->mMemPool->free(mMemory, file, line, 0);
        mMemory = 0;
    }
}

/*
================
LocalMemoryCounter::LocalMemoryCounter
================
*/
LocalMemoryCounter::LocalMemoryCounter()
{
    MemPool *pool = gGlobal->mMemPool;

    mStart = pool->mCurrentAllocated[pool->getCurrentThreadID(0)];
}

/*
================
LocalMemoryCounter::getMemoryUsed
================
*/
int LocalMemoryCounter::getMemoryUsed()
{
    MemPool *pool = gGlobal->mMemPool;

    return pool->mCurrentAllocated[pool->getCurrentThreadID(0)] - mStart;
}

/*
================
Memory_DefaultMalloc
================
*/
void *Memory_DefaultMalloc(unsigned int size, FMOD_MEMORY_TYPE type)
{
    return FMOD_OS_Memory_Alloc(size);
}

/*
================
Memory_DefaultRealloc
================
*/
void *Memory_DefaultRealloc(void *ptr, unsigned int size, FMOD_MEMORY_TYPE type)
{
    return FMOD_OS_Memory_Realloc(ptr, size);
}

/*
================
Memory_DefaultFree
================
*/
void Memory_DefaultFree(void *ptr, FMOD_MEMORY_TYPE type)
{
    FMOD_OS_Memory_Free(ptr);
}

/*
================
MemPool::MemPool
================
*/
MemPool::MemPool()
{
    mCrit = 0;
    mAlloc = Memory_DefaultMalloc;
    mRealloc = Memory_DefaultRealloc;
    mFree = Memory_DefaultFree;

    for (int i = 0; i < 32; i++)
    {
        mCurrentAllocated[i] = 0;
        mThreadID[i] = 0;
    }
}

/*
================
MemPool::close

Gives back the pool's memory and returns to the machine's own functions
================
*/
void MemPool::close()
{
    if (mCustom && mData)
    {
        FMOD_Memory_Free(311, mData);
    }

    mData = 0;
    mUnknown04 = 0;
    mUnknown0C = 0;
    mUnknown10 = 0;
    mUnknown14 = 0;
    mUnknown18 = 0;
    mMaxAllocated = 0;
    for (int i = 0; i < 32; i++)
    {
        mCurrentAllocated[i] = 0;
        mThreadID[i] = 0;
    }
    mCustom = false;
    mAlloc = Memory_DefaultMalloc;
    mRealloc = Memory_DefaultRealloc;
    mFree = Memory_DefaultFree;
    if (mCrit)
    {
        FMOD_OS_CriticalSection_Free(mCrit);
        mCrit = 0;
    }
}

/*
================
MemPool::calloc
================
*/
void *MemPool::calloc(int size, const char *file, int line, unsigned int type)
{
    return alloc(size, file, line, type, true);
}

/*
================
MemPool::getSize
================
*/
int MemPool::getSize(void *ptr, const char *file, int line)
{
    MemBlockHeader *block = (MemBlockHeader *)ptr;
    if (!mCustom)
    {
        block--;
    }

    return block->mSize;
}
}
