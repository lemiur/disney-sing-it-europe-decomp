// fmod_file_disk.cpp -- A file of the machine's file system.
#include "fmod_file_disk.h"
#include "fmod_string.h"
#include "fmod_systemi.h"

namespace FMOD
{
/*
================
DiskFile::reallyOpen

Keeps the name and opens the file; an empty name finds nothing
================
*/
FMOD_RESULT DiskFile::reallyOpen(const char *name, unsigned int *filesize)
{
    FMOD_RESULT result;
    char namecopy[2048]; // our name
    int length;

    if (mFlags & 4)
    {
        length = FMOD_strlenW((const short *)name);
    }
    else
    {
        length = FMOD_strlen(name);
    }
    if (!length)
    {
        return FMOD_ERR_FILE_NOTFOUND;
    }

    FMOD_strcpy(namecopy, name);

    result = setName(namecopy);
    if (result != FMOD_OK)
    {
        return result;
    }

    result = FMOD_OS_File_Open(name, "rb", (mFlags >> 2) & 1, filesize, &mDiskHandle);
    if (result != FMOD_OK)
    {
        return result;
    }

    return FMOD_OK;
}

/*
================
DiskFile::reallyClose
================
*/
FMOD_RESULT DiskFile::reallyClose()
{
    FMOD_RESULT result = FMOD_OK;

    if (mDiskHandle)
    {
        result = FMOD_OS_File_Close(mDiskHandle);
        mDiskHandle = 0;
    }

    return result;
}

/*
================
DiskFile::reallyRead

Reads from the disk, and marks it busy while a thread other than the file thread does so
================
*/
FMOD_RESULT DiskFile::reallyRead(void *buffer, unsigned int size, unsigned int *read)
{
    FMOD_RESULT result;
    unsigned int thread = 0; // our name
    unsigned int bytesread;

    FMOD_OS_Thread_GetCurrentID(&thread);
    if (mSystem && thread != mSystem->mFileThreadID)
    {
        FMOD_File_SetDiskBusy(1);
    }

    result = FMOD_OS_File_Read(mDiskHandle, buffer, size, &bytesread);

    if (mSystem && thread != mSystem->mFileThreadID)
    {
        FMOD_File_SetDiskBusy(0);
    }

    if (read)
    {
        *read = bytesread;
    }

    if (result == FMOD_OK && size != bytesread)
    {
        return FMOD_ERR_FILE_EOF;
    }

    return result;
}

/*
================
DiskFile::reallySeek
================
*/
FMOD_RESULT DiskFile::reallySeek(unsigned int position)
{
    return FMOD_OS_File_Seek(mDiskHandle, position);
}

/*
================
DiskFile::reallyCancel
================
*/
FMOD_RESULT DiskFile::reallyCancel()
{
    return FMOD_OS_File_Cancel(mDiskHandle);
}
}
