// ZoeSoundEventPlaying.cpp -- the playing state of a player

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
ZoeSoundEventPlaying::Cue
================
*/
void ZoeSoundEventPlaying::Cue(SoundPlayer *pPlayer)
{
    ChangeState(pPlayer, &StaticSingleton<ZoeSoundEventCued>::Instance());
}

/*
================
ZoeSoundEventPlaying::Play
================
*/
void ZoeSoundEventPlaying::Play(SoundPlayer *pPlayer)
{
    ChangeState(pPlayer, &StaticSingleton<ZoeSoundEventPlaying>::Instance());
}

/*
================
ZoeSoundEventPlaying::Pause
================
*/
void ZoeSoundEventPlaying::Pause(SoundPlayer *pPlayer)
{
    ChangeState(pPlayer, &StaticSingleton<ZoeSoundEventPaused>::Instance());
}

/*
================
ZoeSoundEventPlaying::Restart
================
*/
void ZoeSoundEventPlaying::Restart(SoundPlayer *pPlayer)
{
    ChangeState(pPlayer, &StaticSingleton<ZoeSoundEventPlaying>::Instance());
}

/*
================
ZoeSoundEventPlaying::Stop
================
*/
void ZoeSoundEventPlaying::Stop(SoundPlayer *pPlayer)
{
    ChangeState(pPlayer, &StaticSingleton<ZoeSoundEventStopped>::Instance());
}

/*
================
ZoeSoundEventPlaying::UnCue
================
*/
void ZoeSoundEventPlaying::UnCue(SoundPlayer *pPlayer)
{
    ChangeState(pPlayer, &StaticSingleton<ZoeSoundEventUnCued>::Instance());
}
}
