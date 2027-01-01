// ZoeSoundEventPaused.cpp -- the paused state of a player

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
ZoeSoundEventPaused::Cue
================
*/
void ZoeSoundEventPaused::Cue(SoundPlayer *pPlayer)
{
    ChangeState(pPlayer, &StaticSingleton<ZoeSoundEventCued>::Instance());
}

/*
================
ZoeSoundEventPaused::Play
================
*/
void ZoeSoundEventPaused::Play(SoundPlayer *pPlayer)
{
    ChangeState(pPlayer, &StaticSingleton<ZoeSoundEventPlaying>::Instance());
}

/*
================
ZoeSoundEventPaused::Pause
================
*/
void ZoeSoundEventPaused::Pause(SoundPlayer *pPlayer)
{
    ChangeState(pPlayer, &StaticSingleton<ZoeSoundEventPaused>::Instance());
}

/*
================
ZoeSoundEventPaused::Restart
================
*/
void ZoeSoundEventPaused::Restart(SoundPlayer *pPlayer)
{
    ChangeState(pPlayer, &StaticSingleton<ZoeSoundEventPlaying>::Instance());
}

/*
================
ZoeSoundEventPaused::Stop
================
*/
void ZoeSoundEventPaused::Stop(SoundPlayer *pPlayer)
{
    ChangeState(pPlayer, &StaticSingleton<ZoeSoundEventStopped>::Instance());
}

/*
================
ZoeSoundEventPaused::UnCue
================
*/
void ZoeSoundEventPaused::UnCue(SoundPlayer *pPlayer)
{
    ChangeState(pPlayer, &StaticSingleton<ZoeSoundEventUnCued>::Instance());
}
}
