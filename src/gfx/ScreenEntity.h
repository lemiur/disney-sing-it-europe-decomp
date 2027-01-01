// ScreenEntity.h -- inline functions of ScreenEntity, a positioned, sized and oriented drawable on the screen

#include "game.h"

/*
================
ScreenEntity::IsCentred
================
*/
inline const bool ScreenEntity::IsCentred() const
{
    return m_centred;
}
