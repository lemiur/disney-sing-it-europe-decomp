// caret.h -- inline functions of the singing pitch caret

#include "game.h"

/*
================
Caret::GetParticleSystem

Returns the particle system for the caret's trail effect
================
*/
inline ParticleSystem *Caret::GetParticleSystem() const
{
    return m_trailEffect;
}

