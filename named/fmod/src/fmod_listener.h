// fmod_listener.h -- Who hears the 3D sounds: a system has up to four.
#ifndef FMOD_LISTENER_H
#define FMOD_LISTENER_H

#include "fmod.hpp"

namespace FMOD
{
// 0x70 bytes: four stand in SystemI
class Listener
{
public:
    // our names, by get3DListenerAttributes
    FMOD_VECTOR mPosition; // +0x0
    FMOD_VECTOR mUnknown0C; // +0xc
    FMOD_VECTOR mVelocity; // +0x18
    FMOD_VECTOR mUnknown24; // +0x24
    FMOD_VECTOR mUp; // +0x30
    FMOD_VECTOR mUnknown3C; // +0x3c
    FMOD_VECTOR mForward; // +0x48
    FMOD_VECTOR mUnknown54; // +0x54
    FMOD_VECTOR mUnknown60; // +0x60
    bool mUnknown6C; // set3DListenerAttributes sets it, update clears it; +0x6c
    bool mUnknown6D; // +0x6d
};
}

#endif
