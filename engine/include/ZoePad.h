// ZoePad.h -- inline functions of the engine's pad class

#ifndef ENGINE_ZOEPAD_H
#define ENGINE_ZOEPAD_H

#include "game.h"

namespace zoePad
{

/*
================
Pad::IsConnected
================
*/
inline bool Pad::IsConnected() const
{
    return m_bIsConnected;
}

/*
================
Pad::MapStickAsDigital
================
*/
inline void Pad::MapStickAsDigital(StickId stick, DigitalPadId pad)
{
    m_MapStickAsDigital[stick] = pad;
}

/*
================
Pad::IsStickDigital
================
*/
inline Pad::DigitalPadId Pad::IsStickDigital(StickId stick)
{
    return m_MapStickAsDigital[stick];
}

/*
================
Pad::IsPointingAtTV
================
*/
inline const bool Pad::IsPointingAtTV() const
{
    return false;
}

}

#endif
