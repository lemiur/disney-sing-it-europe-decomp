// ZoeSoundEventCued.cpp -- the cued state of a player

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
ZoeSoundEventCued::Cue
================
*/
void ZoeSoundEventCued::Cue(SoundPlayer *pPlayer)
{
    ChangeState(pPlayer, &StaticSingleton<ZoeSoundEventCued>::Instance());
}

/*
================
ZoeSoundEventCued::Play
================
*/
void ZoeSoundEventCued::Play(SoundPlayer *pPlayer)
{
    ChangeState(pPlayer, &StaticSingleton<ZoeSoundEventPlaying>::Instance());
}

/*
================
ZoeSoundEventCued::Pause
================
*/
void ZoeSoundEventCued::Pause(SoundPlayer *pPlayer)
{
    ChangeState(pPlayer, &StaticSingleton<ZoeSoundEventPaused>::Instance());
}

/*
================
ZoeSoundEventCued::Restart
================
*/
void ZoeSoundEventCued::Restart(SoundPlayer *pPlayer)
{
    ChangeState(pPlayer, &StaticSingleton<ZoeSoundEventPlaying>::Instance());
}

/*
================
ZoeSoundEventCued::Stop
================
*/
void ZoeSoundEventCued::Stop(SoundPlayer *pPlayer)
{
    ChangeState(pPlayer, &StaticSingleton<ZoeSoundEventStopped>::Instance());
}

/*
================
ZoeSoundEventCued::UnCue
================
*/
void ZoeSoundEventCued::UnCue(SoundPlayer *pPlayer)
{
    ChangeState(pPlayer, &StaticSingleton<ZoeSoundEventUnCued>::Instance());
}
}
