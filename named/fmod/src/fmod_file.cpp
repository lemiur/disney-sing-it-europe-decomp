// fmod_file.cpp -- Reading a file through a buffer, whatever its kind.
#include <string.h>

#include "fmod_file.h"
#include "fmod_systemi.h"

namespace FMOD
{
/*
================
File::File
================
*/
File::File()
{
    init(0, gBufferSize);
}

/*
================
File::init
================
*/
FMOD_RESULT File::init(unsigned int length, int buffersize)
{
    mFlags = 3;
    mBufferSize = buffersize;
    mLengthAfterOpen = length;
    mLength = length;
    mFileSize = length;
    mFileThread = 0;
    mHandle = 0;
    mUserData = 0;
    mSystem = 0;
    mStartOffset = 0;
    mBuffer = 0;
    mBufferMemory = 0;
    mBlockSize = 0;
    mCurrentPosition = 0;
    mNextPosition = 0;
    mSeekPosition = 0;
    mUnknown160 = 0;
    mBlockPosition = 0;
    mUnknown158 = 0;
    mAsyncResult = FMOD_OK;
    mEncryptionKeyLength = 0;
    mUnknown14C = 0;
    mSemaphore = 0;
    mUnknown174 = 0;
    memset(mName, 0, sizeof(mName));

    return FMOD_OK;
}

/*
================
File::cancel
================
*/
FMOD_RESULT File::cancel()
{
    mFlags |= FILE_FLAG_CANCELLED;

    return reallyCancel();
}

/*
================
File::seekAndReset
================
*/
FMOD_RESULT File::seekAndReset()
{
    FMOD_RESULT result;
    unsigned int position;

    if (mSemaphore && (mFlags & FILE_FLAG_CANDOUBLEBUFFER))
    {
        FMOD_OS_Semaphore_Wait(mSemaphore);
        FMOD_OS_Semaphore_Signal(mSemaphore, false);
    }

    mFlags &= ~FILE_FLAG_ENDOFFILE;
    position = mCurrentPosition / mBlockSize * mBlockSize;
    mFlags &= ~FILE_FLAG_ENDOFFILE2;
    mUnknown160 = 0;
    mUnknown158 = 0;
    mNextPosition = position;
    mSeekPosition = position;
    mBlockPosition = mCurrentPosition - position;

    result = reallySeek(position);

    if (mSystem && mSystem->mUserFileSeek)
    {
        mSystem->mUserFileSeek(mHandle, position, mUserData);
    }

    return result;
}

/*
================
File::tell
================
*/
FMOD_RESULT File::tell(unsigned int *position)
{
    if (!position)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *position = mCurrentPosition;
    *position -= mStartOffset;

    return FMOD_OK;
}

/*
================
File::setStartOffset
================
*/
FMOD_RESULT File::setStartOffset(unsigned int offset)
{
    mStartOffset = offset;
    mLength = mLengthAfterOpen;
    if (offset + mLength > mFileSize)
    {
        mLength = mFileSize - offset;
    }

    return FMOD_OK;
}

/*
================
File::getStartOffset
================
*/
FMOD_RESULT File::getStartOffset(unsigned int *offset)
{
    if (!offset)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *offset = mStartOffset;

    return FMOD_OK;
}
}
