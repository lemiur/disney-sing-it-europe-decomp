// game.h -- everything: a source file of the game includes this alone

#ifndef GAME_H
#define GAME_H

#include "types.h"
#include "constants.h"
#include "AudioPlaybackBuffer.h"
#include "library.h"
// the engine's sound classes
#include "fmod/ps2/ZoeSoundSystem.h"
#include "fmod/ZoeSoundEvent.h"
#include "fmod/ZoeSoundFileSystem.h"
#include "fmod/ZoeSoundPlayer.h"
#include "fmod/ZoeSoundPlayerCue.h"
#include "fmod/ZoeSoundPlayerResource.h"
#include "functions.h"
#include "globals.h"

// SongIsAcademy has internal linkage. Standalone header builds define
// inline away and must emit only the header being measured.
#ifndef inline
#include "data/Song.h"
// inline functions of the engine's headers. zoeMath.h and MatrixOperations.h have static functions and stand in the files that had them.
#include "ZoeFont.h"
#include "ZoePad.h"
#include "zoeDisk.h"
#include "glScene/Node.h"
#endif

#endif
