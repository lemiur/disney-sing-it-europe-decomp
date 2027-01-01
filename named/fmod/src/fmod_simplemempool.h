// fmod_simplemempool.h -- A piece of memory that is handed out from front to end and given back as a whole.
#ifndef FMOD_SIMPLEMEMPOOL_H
#define FMOD_SIMPLEMEMPOOL_H

#include "fmod.h"

namespace FMOD
{
class SimpleMemPool // the methods work on FMOD's own pool when `this` is 0
{
public:
    SimpleMemPool();

    void release();
    bool init(int length, void *memory);
    void *alloc(int size, const char *file, int line);
    void *calloc(int size, const char *file, int line);
    char *strdup(char *string, const char *file, int line);
    void free(void *ptr, const char *file, int line);

    unsigned int mLength; // our name; +0x00
    char *mStart;         // our name; +0x04
    char *mCurrent;       // our name; +0x08
};
}

#endif
