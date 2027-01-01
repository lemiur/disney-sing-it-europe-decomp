// AttackDetector.h -- detects the onset of sound from an audio source

#include "game.h"

namespace Audio
{
/*
================
AttackDetector::IsAttack

Returns true while an audio attack is active
================
*/
inline bool AttackDetector::IsAttack() const
{
    return m_attackTimer > 0.0f;
}
}
