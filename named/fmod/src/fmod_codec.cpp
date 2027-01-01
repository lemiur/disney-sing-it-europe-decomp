// fmod_codec.cpp -- What all codecs share.
#include "fmod_codeci.h"
#include "fmod_memory.h"
#include "fmod_metadata.h"

namespace FMOD
{
/*
================
Codec::release
================
*/
FMOD_RESULT Codec::release()
{
    if (mDescription.close)
    {
        mDescription.close(this);
    }

    if (mFile)
    {
        mFile->close();
        FMOD_Memory_Free(44, mFile);
        mFile = 0;
    }

    if (mUnknown38 && mType == 8)
    {
        FMOD_Memory_Free(50, mUnknown38);
        mUnknown38 = 0;
    }

    if (mMetadata)
    {
        mMetadata->release();
        mMetadata = 0;
    }

    return Plugin::release();
}

/*
================
Codec::getLength
================
*/
FMOD_RESULT Codec::getLength(unsigned int *length, FMOD_TIMEUNIT lengthtype)
{
    if (lengthtype == FMOD_TIMEUNIT_RAWBYTES)
    {
        FMOD_CODEC_WAVEFORMAT waveformat;
        FMOD_RESULT result = mDescription.getwaveformat(this, mSubSoundIndex, &waveformat);
        if (result != FMOD_OK)
        {
            return result;
        }

        *length = waveformat.lengthbytes;
        return FMOD_OK;
    }

    if (!mDescription.getlength)
    {
        *length = 0;
        return FMOD_ERR_UNSUPPORTED;
    }

    return mDescription.getlength(this, length, lengthtype);
}

/*
================
Codec::getPosition
================
*/
FMOD_RESULT Codec::getPosition(unsigned int *position, FMOD_TIMEUNIT postype)
{
    if (postype == FMOD_TIMEUNIT_RAWBYTES)
    {
        if (!mFile)
        {
            *position = 0;
        }

        FMOD_RESULT result = mFile->tell(position);
        if (result != FMOD_OK)
        {
            *position = 0;
            return result;
        }

        *position -= mSrcDataOffset;
    }

    if (!mDescription.getposition)
    {
        return FMOD_ERR_UNSUPPORTED;
    }

    if (!(postype & mDescription.timeunits))
    {
        return FMOD_ERR_FORMAT;
    }

    return mDescription.getposition(this, position, postype);
}
}
