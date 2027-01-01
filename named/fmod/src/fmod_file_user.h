// fmod_file_user.h -- A kind of file.
#ifndef FMOD_FILE_USER_H
#define FMOD_FILE_USER_H

#include "fmod_file.h"

namespace FMOD
{
class UserFile : public File
{
public:
    virtual FMOD_RESULT reallyOpen(const char *name, unsigned int *filesize);
    virtual FMOD_RESULT reallyClose();
    virtual FMOD_RESULT reallyRead(void *buffer, unsigned int size, unsigned int *read);
    virtual FMOD_RESULT reallySeek(unsigned int position);

    // our names
    FMOD_FILE_OPENCALLBACK mOpen;   // +0x194, of this file alone
    FMOD_FILE_CLOSECALLBACK mClose; // +0x198
    FMOD_FILE_READCALLBACK mRead;   // +0x19c
    FMOD_FILE_SEEKCALLBACK mSeek;   // +0x1a0
    void *mUserHandle;              // +0x1a4
    void *mCallbackData;            // +0x1a8

    static FMOD_FILE_OPENCALLBACK gOpenCallback;
    static FMOD_FILE_CLOSECALLBACK gCloseCallback;
    static FMOD_FILE_READCALLBACK gReadCallback;
    static FMOD_FILE_SEEKCALLBACK gSeekCallback;
};
}

#endif
