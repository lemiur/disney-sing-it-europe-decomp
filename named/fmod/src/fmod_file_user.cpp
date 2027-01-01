// fmod_file_user.cpp -- A file behind the callbacks of FMOD's user.
#include "fmod_file_user.h"

namespace FMOD
{
/*
================
UserFile::reallyOpen

This file's own callback goes before the common one
================
*/
FMOD_RESULT UserFile::reallyOpen(const char *name, unsigned int *filesize)
{
    FMOD_RESULT result = FMOD_OK;

    if (mOpen)
    {
        result = mOpen(name, (mFlags >> 2) & 1, filesize, &mUserHandle, &mCallbackData);
    }
    else if (gOpenCallback)
    {
        result = gOpenCallback(name, (mFlags >> 2) & 1, filesize, &mUserHandle, &mCallbackData);
    }

    return result;
}

/*
================
UserFile::reallyClose
================
*/
FMOD_RESULT UserFile::reallyClose()
{
    if (mClose)
    {
        mClose(mUserHandle, mCallbackData);
    }
    else if (gCloseCallback)
    {
        gCloseCallback(mUserHandle, mCallbackData);
    }

    return FMOD_OK;
}

/*
================
UserFile::reallyRead
================
*/
FMOD_RESULT UserFile::reallyRead(void *buffer, unsigned int size, unsigned int *read)
{
    FMOD_RESULT result = FMOD_OK;

    if (mRead)
    {
        result = mRead(mUserHandle, buffer, size, read, mCallbackData);
    }
    else if (gReadCallback)
    {
        result = gReadCallback(mUserHandle, buffer, size, read, mCallbackData);
    }

    return result;
}

/*
================
UserFile::reallySeek
================
*/
FMOD_RESULT UserFile::reallySeek(unsigned int position)
{
    if (mSeek)
    {
        FMOD_RESULT result = mSeek(mUserHandle, position, mCallbackData);
        if (result != FMOD_OK)
        {
            return result;
        }
    }
    else if (gSeekCallback)
    {
        FMOD_RESULT result = gSeekCallback(mUserHandle, position, mCallbackData);
        if (result != FMOD_OK)
        {
            return result;
        }
    }
    return FMOD_OK;
}
}
