// fmod_file.h -- The file that a codec reads from; its kinds (disk, memory, user, null) are behind virtual functions.
#ifndef FMOD_FILE_H
#define FMOD_FILE_H

#include "fmod.hpp"
#include "fmod_linkedlist.h"
#include "fmod_os_misc.h"

// our names, by the use of the bits
#define FILE_FLAG_CANDOUBLEBUFFER 0x10
#define FILE_FLAG_CANCELLED 0x40
#define FILE_FLAG_ENDOFFILE 0x100
#define FILE_FLAG_ENDOFFILE2 0x200

namespace FMOD
{
class FileThread;
class Metadata;
class SystemI;

class File : public LinkedListNode // the table of virtual functions stands at +0x00, the node at +0x04
{
public:
    File();

    virtual FMOD_RESULT getMetadata(Metadata **metadata)
    {
        return FMOD_ERR_TAGNOTFOUND;
    }
    virtual FMOD_RESULT getSize(unsigned int *size)
    {
        *size = mLength;
        return FMOD_OK;
    }
    virtual FMOD_RESULT reallyOpen(const char *name, unsigned int *filesize) = 0;
    virtual FMOD_RESULT reallyClose() = 0;
    virtual FMOD_RESULT reallyRead(void *buffer, unsigned int size, unsigned int *read) = 0;
    virtual FMOD_RESULT reallySeek(unsigned int position) = 0;
    virtual FMOD_RESULT reallyCancel()
    {
        return FMOD_OK;
    }

    FMOD_RESULT init(unsigned int length, int buffersize);
    FMOD_RESULT cancel();
    FMOD_RESULT setName(char *name);
    FMOD_RESULT seekAndReset();
    FMOD_RESULT seek(int position, int mode);
    FMOD_RESULT read(void *buffer, unsigned int size, unsigned int count, unsigned int *read);
    FMOD_RESULT tell(unsigned int *position);
    FMOD_RESULT close();
    FMOD_RESULT setStartOffset(unsigned int offset);
    FMOD_RESULT getStartOffset(unsigned int *offset);

    static int gBufferSize;

    // our names
    unsigned int mLength;                 // +0x10, after the start offset
    unsigned int mLengthAfterOpen;        // +0x14
    unsigned int mFileSize;               // +0x18, of the whole file
    void *mUserData;                      // +0x1c, for the callbacks
    void *mHandle;                        // +0x20, of the user's open callback
    int mUnknown24;
    char mName[256];                      // +0x28
    char mEncryptionKey[32];              // +0x128
    int mEncryptionKeyLength;             // +0x148
    int mUnknown14C;
    unsigned int mBlockPosition;          // +0x150, where in the block the next byte stands
    unsigned int mBlockSize;              // +0x154
    int mUnknown158;
    unsigned int mBufferSize;             // +0x15c
    int mUnknown160;
    unsigned int mCurrentPosition;        // +0x164
    unsigned int mNextPosition;           // +0x168
    unsigned int mSeekPosition;           // +0x16c
    unsigned int mStartOffset;            // +0x170
    int mUnknown174;
    FMOD_RESULT mAsyncResult;             // +0x178
    FileThread *mFileThread;              // +0x17c
    FMOD_OS_SEMAPHORE *mSemaphore;        // +0x180
    int mFlags;                           // +0x184
    SystemI *mSystem;                     // +0x188
    unsigned char *mBuffer;               // +0x18c
    void *mBufferMemory;                  // +0x190
};
}

// our parameter name
extern "C" FMOD_RESULT FMOD_File_SetDiskBusy(int busy);

#endif
