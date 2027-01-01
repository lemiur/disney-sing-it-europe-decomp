// ZoeSoundAllocator.h -- the table of playback handles

#ifndef ZOESOUNDALLOCATOR_H
#define ZOESOUNDALLOCATOR_H

#include "types.h"
#include "Singleton.h"
#include "ZoeSoundConstants.h"

namespace ZoeSound
{

class SoundPlayer;

// Gives the players their playback handles. The layout is taken from the code.
class ZoeSoundAllocator : public StaticSingleton<ZoeSoundAllocator>
{
public:
    ZoeSoundAllocator();

    short Allocate(SoundPlayer *pPlayer);
    bool UnAllocate(short handle, SoundPlayer *pPlayer);
    void Update();
    void Stop(SoundStopType stopType);
    void Pause();
    void Resume();
    bool IsAllocated(SoundPlayer *pPlayer) const;

private:
    SoundPlayer *m_pPlayers[kPlaybackHandlesMax];   // our name
    int m_numAllocations;
};

}

#endif
