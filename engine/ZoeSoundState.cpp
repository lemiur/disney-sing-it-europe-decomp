// ZoeSoundState.cpp -- the base of the playback states

#include "types.h"
#include "base.h"
#include "ZoeSoundConstants.h"
#include "ZoeSoundPlayerInterface.h"
#include "ZoeSoundStateInterface.h"

namespace ZoeSound
{

/*
================
PlaybackState::ChangeState

Gives the player its next state
================
*/
void PlaybackState::ChangeState(SoundPlayer *pPlayer, PlaybackState *pState)
{
    ASSERT(11, pPlayer);
    ASSERT(12, pState);
    pPlayer->ChangeState(pState);
    m_pState = pState;
}

/*
================
PlaybackState::GetState

The state of the state that was set last
================
*/
int PlaybackState::GetState() const
{
    ASSERT(21, m_pState);
    return m_pState->GetState();
}
}
