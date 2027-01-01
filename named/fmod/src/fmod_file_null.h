// fmod_file_null.h -- A kind of file.
#ifndef FMOD_FILE_NULL_H
#define FMOD_FILE_NULL_H

#include "fmod_file.h"

namespace FMOD
{
class NullFile : public File
{
public:
    virtual FMOD_RESULT reallyOpen(const char *name, unsigned int *filesize);
    virtual FMOD_RESULT reallyClose();
    virtual FMOD_RESULT reallyRead(void *buffer, unsigned int size, unsigned int *read);
    virtual FMOD_RESULT reallySeek(unsigned int position);

    unsigned int mPosition; // our name; +0x194
};
}

#endif
