// fmod_simplemempool.cpp -- A piece of memory that is handed out from front to end.
#include <string.h>

#include "fmod_memory.h"
#include "fmod_simplemempool.h"
#include "fmod_string.h"

namespace FMOD
{
/*
================
SimpleMemPool::SimpleMemPool
================
*/
SimpleMemPool::SimpleMemPool()
{
    mLength = 0;
    mStart = 0;
    mCurrent = 0;
}

/*
================
SimpleMemPool::release

Gives back the memory and the pool itself
================
*/
void SimpleMemPool::release()
{
    if (mStart)
    {
        FMOD_Memory_Free(26, mStart);
    }
    FMOD_Memory_Free(29, this);
}

/*
================
SimpleMemPool::init

Takes the memory it is given, or asks for it; false without memory
================
*/
bool SimpleMemPool::init(int length, void *memory)
{
    mLength = length;
    mStart = (char *)memory;
    if (!memory)
    {
        mStart = (char *)gGlobal->mMemPool->alloc(length, __FILE__, 40, 0, false);
        if (!mStart)
        {
            return false;
        }
    }
    mCurrent = mStart;

    return true;
}

/*
================
SimpleMemPool::alloc

The next bytes, rounded up to a multiple of 4, or 0 when they run out
================
*/
void *SimpleMemPool::alloc(int size, const char *file, int line)
{
    void *memory = 0;
    if (this)
    {
        if (size)
        {
            size = (size + 3) & ~3;
            if (mCurrent < mStart + mLength && mCurrent + size <= mStart + mLength)
            {
                memory = mCurrent;
                mCurrent += size;
            }
        }
    }
    else
    {
        memory = gGlobal->mMemPool->alloc(size, __FILE__, 76, 0, false);
    }
    return memory;
}

/*
================
SimpleMemPool::calloc

As alloc, with the bytes set to 0
================
*/
void *SimpleMemPool::calloc(int size, const char *file, int line)
{
    void *memory;

    if (this)
    {
        memory = alloc(size, file, line);
        if (memory)
        {
            memset(memory, 0, size);
        }
    }
    else
    {
        memory = FMOD_Memory_Calloc(97, size);
    }

    return memory;
}

/*
================
SimpleMemPool::strdup

A copy of the text in the pool, or 0
================
*/
char *SimpleMemPool::strdup(char *string, const char *file, int line)
{
    char *copy = 0;

    if (this)
    {
        int length = 0;
        if (string)
        {
            length = FMOD_strlen(string);
        }
        if (length)
        {
            copy = (char *)alloc(length + 1, file, line);
            if (copy)
            {
                FMOD_strcpy(copy, string);
            }
        }
    }
    else
    {
        copy = FMOD_strdup(string);
    }

    return copy;
}

/*
================
SimpleMemPool::free

Memory of the pool is not given back one by one
================
*/
void SimpleMemPool::free(void *ptr, const char *file, int line)
{
    if (!this)
    {
        FMOD_Memory_Free(137, ptr);
    }
}
}
