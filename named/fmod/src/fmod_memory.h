// fmod_memory.h -- FMOD's own memory: every piece is asked for and given back with the file and line.
#ifndef FMOD_MEMORY_H
#define FMOD_MEMORY_H

#include <stddef.h>

#include "fmod_globals.h"

inline void *operator new(size_t size, void *place) throw() // as in the C++ library's <new>
{
    return place;
}

// our names; the line is a number in the original's code
#define FMOD_Memory_Calloc(line, size) FMOD::gGlobal->mMemPool->calloc(size, __FILE__, line, 0)
#define FMOD_Memory_Free(line, ptr) FMOD::gGlobal->mMemPool->free(ptr, __FILE__, line, 0)
// our name; an object in memory from Calloc, or 0
#define FMOD_Object_Calloc(line, type) new (FMOD_Memory_Calloc(line, sizeof(type))) type

namespace FMOD
{
void *Memory_DefaultMalloc(unsigned int size, FMOD_MEMORY_TYPE type);
void *Memory_DefaultRealloc(void *ptr, unsigned int size, FMOD_MEMORY_TYPE type);
void Memory_DefaultFree(void *ptr, FMOD_MEMORY_TYPE type);

/*
================
MemPool::getCurrentThreadID
================
*/
inline int MemPool::getCurrentThreadID(unsigned int id)
{
    unsigned int i;

    if (!id)
    {
        FMOD_OS_Thread_GetCurrentID(&id);
    }
    for (i = 1; i < 32; i++)
    {
        if (id == mThreadID[i])
        {
            break;
        }
        if (!mThreadID[i])
        {
            mThreadID[i] = id;
            mCurrentAllocated[i] = 0;
            break;
        }
    }

    return i;
}

class MemSingleton // one piece of memory that several users share
{
public:
    void *alloc(int size, const char *file, int line); // our parameter names
    void free(const char *file, int line);

    // our names
    void *mMemory; // +0x00
    int mCount;    // +0x04, users
};

class LocalMemoryCounter // what the current thread takes from the pool while this exists
{
public:
    LocalMemoryCounter();
    int getMemoryUsed();

    int mStart; // our name; +0x00
};
}

#endif
