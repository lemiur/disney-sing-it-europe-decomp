// fmod_file_disk.h -- A kind of file.
#ifndef FMOD_FILE_DISK_H
#define FMOD_FILE_DISK_H

#include "fmod_file.h"

namespace FMOD
{
class DiskFile : public File
{
public:
    virtual FMOD_RESULT reallyOpen(const char *name, unsigned int *filesize);
    virtual FMOD_RESULT reallyClose();
    virtual FMOD_RESULT reallyRead(void *buffer, unsigned int size, unsigned int *read);
    virtual FMOD_RESULT reallySeek(unsigned int position);
    virtual FMOD_RESULT reallyCancel();

    void *mDiskHandle; // our name; +0x194
};
}

#endif
