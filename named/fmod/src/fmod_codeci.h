// fmod_codeci.h -- What the codecs share, and how one describes itself to FMOD.
#ifndef FMOD_CODECI_H
#define FMOD_CODECI_H

#include "fmod.hpp"
#include "fmod_plugin.h"
#include "fmod_file.h"

typedef FMOD_RESULT (*FMOD_CODEC_CALLBACK_OPEN)(struct FMOD_CODEC_STATE *state, FMOD_MODE mode, FMOD_CREATESOUNDEXINFO *exinfo); // our names
typedef FMOD_RESULT (*FMOD_CODEC_CALLBACK_CLOSE)(struct FMOD_CODEC_STATE *state);
typedef FMOD_RESULT (*FMOD_CODEC_CALLBACK_READ)(struct FMOD_CODEC_STATE *state, void *buffer, unsigned int sizebytes, unsigned int *bytesread);
typedef FMOD_RESULT (*FMOD_CODEC_CALLBACK_SETPOSITION)(struct FMOD_CODEC_STATE *state, int subsound, unsigned int position, FMOD_TIMEUNIT postype);
typedef FMOD_RESULT (*FMOD_CODEC_CALLBACK_GETLENGTH)(struct FMOD_CODEC_STATE *state, unsigned int *length, FMOD_TIMEUNIT lengthtype);
typedef FMOD_RESULT (*FMOD_CODEC_CALLBACK_GETPOSITION)(struct FMOD_CODEC_STATE *state, unsigned int *position, FMOD_TIMEUNIT postype);
typedef FMOD_RESULT (*FMOD_CODEC_CALLBACK_GETWAVEFORMAT)(struct FMOD_CODEC_STATE *state, int index, struct FMOD_CODEC_WAVEFORMAT *waveformat);

struct FMOD_CODEC_WAVEFORMAT
{
    char name[256];
    FMOD_SOUND_FORMAT format;
    int channels;
    int frequency;
    unsigned int lengthbytes;
    unsigned int lengthpcm;
    int blockalign;
    int loopstart;
    int loopend;
    FMOD_MODE mode;
    unsigned int channelmask;
};

struct FMOD_CODEC_STATE
{
    int numsubsounds;
    FMOD_CODEC_WAVEFORMAT *waveformat;
    void *plugindata;
    void *filehandle;
    unsigned int filesize;
    void *fileread;
    void *fileseek;
    void *metadata;
};

struct FMOD_CODEC_DESCRIPTION
{
    const char *name;
    unsigned int version;
    int defaultasstream;
    FMOD_TIMEUNIT timeunits;
    FMOD_CODEC_CALLBACK_OPEN open;
    FMOD_CODEC_CALLBACK_CLOSE close;
    FMOD_CODEC_CALLBACK_READ read;
    FMOD_CODEC_CALLBACK_GETLENGTH getlength;
    FMOD_CODEC_CALLBACK_SETPOSITION setposition;
    FMOD_CODEC_CALLBACK_GETPOSITION getposition;
    void *soundcreate;
    FMOD_CODEC_CALLBACK_GETWAVEFORMAT getwaveformat;
};

namespace FMOD
{
struct FMOD_CODEC_DESCRIPTION_EX : public FMOD_CODEC_DESCRIPTION
{
    LinkedListNode mNode;  // our name; +0x30
    FMOD_SOUND_TYPE mType; // our name; +0x3c
    int mSize;             // our name; +0x40, of the codec's object
    char mUnknown44[0x4C - 0x44];
    FMOD_CODEC_CALLBACK_CLOSE canpoint; // our name; +0x4c
    char mUnknown50[0x5C - 0x50];
};

class Metadata;

// 0xe8 bytes: CodecUser, CodecVAG and CodecPlaylist are 0x210, and add a FMOD_CODEC_WAVEFORMAT of 0x128
class Codec : public Plugin, public FMOD_CODEC_STATE // FMOD_CODEC_STATE at +0x18
{
public:
    virtual FMOD_RESULT release();

    FMOD_RESULT getLength(unsigned int *length, FMOD_TIMEUNIT lengthtype);
    FMOD_RESULT getPosition(unsigned int *position, FMOD_TIMEUNIT postype);

    void *mUnknown38;                      // freed when mType is 8
    FMOD_SOUND_TYPE mType;                 // our name; +0x3c
    FMOD_CODEC_DESCRIPTION_EX mDescription; // our name; +0x40
    int mSrcDataOffset;                    // our name; +0x9c
    char mUnknownA0[0xA8 - 0xA0];
    int mSubSoundIndex;                    // our name; +0xa8
    char mUnknownAC[0xB8 - 0xAC];
    int mReadBufferLength;                 // our name; +0xb8
    char mUnknownBC[0xC8 - 0xBC];
    int mUnknownC8; // read; +0xc8
    int mUnknownCC; // read, setPosition; +0xcc
    int mUnknownD0; // read; +0xd0
    char mUnknownD4[0xDC - 0xD4];
    Metadata *mMetadata;                   // our name; +0xdc
    File *mFile;                           // our name; +0xe0
    char mUnknownE4[0xE8 - 0xE4];
};
}

#endif
