// ZoeSoundEventStopped.cpp -- the stopped state of a player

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
ZoeSoundEventStopped::Cue
================
*/
void ZoeSoundEventStopped::Cue(SoundPlayer *pPlayer)
{
    ChangeState(pPlayer, &StaticSingleton<ZoeSoundEventCued>::Instance());
}

/*
================
ZoeSoundEventStopped::Play
================
*/
void ZoeSoundEventStopped::Play(SoundPlayer *pPlayer)
{
    ChangeState(pPlayer, &StaticSingleton<ZoeSoundEventPlaying>::Instance());
}

/*
================
ZoeSoundEventStopped::Pause
================
*/
void ZoeSoundEventStopped::Pause(SoundPlayer *pPlayer)
{
    ChangeState(pPlayer, &StaticSingleton<ZoeSoundEventPaused>::Instance());
}

/*
================
ZoeSoundEventStopped::Restart
================
*/
void ZoeSoundEventStopped::Restart(SoundPlayer *pPlayer)
{
    ChangeState(pPlayer, &StaticSingleton<ZoeSoundEventPlaying>::Instance());
}

/*
================
ZoeSoundEventStopped::Stop
================
*/
void ZoeSoundEventStopped::Stop(SoundPlayer *pPlayer)
{
    ChangeState(pPlayer, &StaticSingleton<ZoeSoundEventStopped>::Instance());
}

/*
================
ZoeSoundEventStopped::UnCue
================
*/
void ZoeSoundEventStopped::UnCue(SoundPlayer *pPlayer)
{
    ChangeState(pPlayer, &StaticSingleton<ZoeSoundEventUnCued>::Instance());
}
}
