// ZoeSoundStateInterface.h -- the states of a sound player

#ifndef ZOESOUNDSTATEINTERFACE_H
#define ZOESOUNDSTATEINTERFACE_H

#include "types.h"

namespace ZoeSound
{

class SoundPlayer;

// our names
enum PlaybackStateId { kPlaybackCued, kPlaybackPlaying, kPlaybackPaused, kPlaybackStopped, kPlaybackUnCued };

// One state of a player's playback. The layout is taken from the code.
class PlaybackState
{
public:
/*
================
PlaybackState::~PlaybackState
================
*/
    virtual ~PlaybackState() {}
    virtual void Cue(SoundPlayer *pPlayer) = 0;
    virtual void Play(SoundPlayer *pPlayer) = 0;
    virtual void Pause(SoundPlayer *pPlayer) = 0;
    virtual void Restart(SoundPlayer *pPlayer) = 0;
    virtual void Stop(SoundPlayer *pPlayer) = 0;
    virtual void UnCue(SoundPlayer *pPlayer) = 0;
    virtual int GetState() const = 0;

protected:
    void ChangeState(SoundPlayer *pPlayer, PlaybackState *pState);

    PlaybackState *m_pState;
};

}

#endif
