// fmod_file_null.cpp -- A file without contents.
#include "fmod_file_null.h"

namespace FMOD
{
/*
================
NullFile::reallyOpen
================
*/
FMOD_RESULT NullFile::reallyOpen(const char *name, unsigned int *filesize)
{
    mPosition = 0;
    *filesize = 0;

    return FMOD_OK;
}

/*
================
NullFile::reallyClose
================
*/
FMOD_RESULT NullFile::reallyClose()
{
    return FMOD_OK;
}

/*
================
NullFile::reallyRead

Moves on as if the bytes had been read; the buffer is left as it is
================
*/
FMOD_RESULT NullFile::reallyRead(void *buffer, unsigned int size, unsigned int *read)
{
    FMOD_RESULT result = FMOD_OK;
    if (mPosition + size > mLength)
    {
        size = mLength - mPosition;
        result = FMOD_ERR_INVALID_PARAM;
    }

    *read = size;
    mPosition += size;

    return result;
}

/*
================
NullFile::reallySeek
================
*/
FMOD_RESULT NullFile::reallySeek(unsigned int position)
{
    mPosition = position;
    if (mPosition > mLength)
    {
        mPosition = mLength;
    }

    return FMOD_OK;
}
}
