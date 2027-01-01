// Particles.h -- inline settings of a particle emitter: position, velocity, emission rate, and on/off state

#include "game.h"

/*
================
ParticleEmitter::SetPos
================
*/
inline void ParticleEmitter::SetPos(const zoeMath::vector3 &pos)
{
    m_pos = pos;
}

/*
================
ParticleEmitter::SetVel
================
*/
inline void ParticleEmitter::SetVel(const zoeMath::vector3 &vel)
{
    m_vel = vel;
}

/*
================
ParticleEmitter::SetRandVel
================
*/
inline void ParticleEmitter::SetRandVel(const zoeMath::vector3 &randVel)
{
    m_rand_vel = randVel;
}

/*
================
ParticleEmitter::SetRate

Sets the interval from a positive rate in particles per second
================
*/
inline void ParticleEmitter::SetRate(float particlesPerSecond)
{
    m_invRate = 1.0f / particlesPerSecond;
}

/*
================
ParticleEmitter::GetRate

Returns the emission rate in particles per second
================
*/
inline float ParticleEmitter::GetRate()
{
    return 1.0f / m_invRate;
}

/*
================
ParticleEmitter::SwitchOn
================
*/
inline void ParticleEmitter::SwitchOn()
{
    m_flags &= ~OFF;
}

/*
================
ParticleEmitter::SwitchOff
================
*/
inline void ParticleEmitter::SwitchOff()
{
    m_flags |= OFF;
}

/*
================
ParticleEmitter::Off
================
*/
inline bool ParticleEmitter::Off() const
{
    return m_flags & OFF;
}

/*
================
ParticleEmitter::On
================
*/
inline bool ParticleEmitter::On() const
{
    return !Off();
}

