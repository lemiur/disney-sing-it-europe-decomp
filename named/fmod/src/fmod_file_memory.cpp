// fmod_file_memory.cpp -- A file that is a piece of memory: the name is its address.
#include <string.h>

#include "fmod_file_memory.h"

namespace FMOD
{
/*
================
MemoryFile::reallyOpen
================
*/
FMOD_RESULT MemoryFile::reallyOpen(const char *name, unsigned int *filesize)
{
    mData = name;
    mPosition = 0;
    mFlags &= ~2;

    return FMOD_OK;
}

/*
================
MemoryFile::reallyClose
================
*/
FMOD_RESULT MemoryFile::reallyClose()
{
    return FMOD_OK;
}

/*
================
MemoryFile::reallyRead

Copies the next bytes, and says so when the end comes first
================
*/
FMOD_RESULT MemoryFile::reallyRead(void *buffer, unsigned int size, unsigned int *read)
{
    FMOD_RESULT result = FMOD_OK;
    if (mPosition + size > mLength)
    {
        size = mLength - mPosition;
        result = FMOD_ERR_FILE_EOF;
    }

    memcpy(buffer, mData + mPosition, size);
    *read = size;
    mPosition += size;

    return result;
}

/*
================
MemoryFile::reallySeek
================
*/
FMOD_RESULT MemoryFile::reallySeek(unsigned int position)
{
    mPosition = position;
    if (mPosition > mLength)
    {
        mPosition = mLength;
    }

    return FMOD_OK;
}
}
