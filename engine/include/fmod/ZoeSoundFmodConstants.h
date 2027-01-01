// ZoeSoundFmodConstants.h -- what FMOD is started and called with (the file name is ours; names and values are in the executable)

#ifndef ZOESOUNDFMODCONSTANTS_H
#define ZOESOUNDFMODCONSTANTS_H

#include "fmod_event_calls.h"

namespace ZoeSound
{
static const char *kFmodEventFileSuffix = ".fev";
static const int kFileSystemAlign = 2048;
static const int kSoundSystemChannels = 40;
static const int kSoundSystemBufferSize = 128;
static const int kSoundSystemBufferNum = 4;
static const int kPCMPlaybackMode = FMOD_2D | FMOD_SOFTWARE | FMOD_CREATESTREAM | FMOD_OPENRAW;
static const int kVAGPlaybackMode = FMOD_2D | FMOD_HARDWARE | FMOD_CREATECOMPRESSEDSAMPLE;
enum { kInitNoSoftwareMixer = 0x00000004 };         // our name: FMOD's flag that leaves out the software mixer
static const int kSystemInitFlags = kInitNoSoftwareMixer | FMOD_INIT_PS2_DISABLECORE0REVERB
    | FMOD_INIT_PS2_DISABLECORE1REVERB | FMOD_INIT_PS2_SWAPDMACHANNELS;
}

#endif
