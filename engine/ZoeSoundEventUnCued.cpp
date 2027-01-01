// ZoeSoundEventUnCued.cpp -- the uncued state of a player

#include "types.h"
#include "base.h"
#include "ZoeSoundConstants.h"
#include "ZoeSoundEventCued.h"
#include "ZoeSoundEventPlaying.h"
#include "ZoeSoundEventPaused.h"
#include "ZoeSoundEventStopped.h"
#include "ZoeSoundEventUnCued.h"

namespace ZoeSound
{

/*
================
ZoeSoundEventUnCued::Cue

Sets the uncued state again
================
*/
void ZoeSoundEventUnCued::Cue(SoundPlayer *pPlayer)
{
    // BUG: a cue of an uncued player leaves it uncued; the cued state was meant.
    ChangeState(pPlayer, &StaticSingleton<ZoeSoundEventUnCued>::Instance());
}

/*
================
ZoeSoundEventUnCued::Play
================
*/
void ZoeSoundEventUnCued::Play(SoundPlayer *pPlayer)
{
    ChangeState(pPlayer, &StaticSingleton<ZoeSoundEventPlaying>::Instance());
}

/*
================
ZoeSoundEventUnCued::Pause
================
*/
void ZoeSoundEventUnCued::Pause(SoundPlayer *pPlayer)
{
    ChangeState(pPlayer, &StaticSingleton<ZoeSoundEventPaused>::Instance());
}

/*
================
ZoeSoundEventUnCued::Restart
================
*/
void ZoeSoundEventUnCued::Restart(SoundPlayer *pPlayer)
{
    ChangeState(pPlayer, &StaticSingleton<ZoeSoundEventPlaying>::Instance());
}

/*
================
ZoeSoundEventUnCued::Stop
================
*/
void ZoeSoundEventUnCued::Stop(SoundPlayer *pPlayer)
{
    ChangeState(pPlayer, &StaticSingleton<ZoeSoundEventStopped>::Instance());
}

/*
================
ZoeSoundEventUnCued::UnCue
================
*/
void ZoeSoundEventUnCued::UnCue(SoundPlayer *pPlayer)
{
    ChangeState(pPlayer, &StaticSingleton<ZoeSoundEventUnCued>::Instance());
}
}
