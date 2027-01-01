// zoeDisk.h -- inline functions of the engine's file loader

#ifndef ENGINE_ZOEDISK_H
#define ENGINE_ZOEDISK_H

#include "game.h"

namespace zoeDisk
{

/*
================
Loader::Remaining
================
*/
inline unsigned int Loader::Remaining() const
{
    return m_source.Remaining();
}

}

#endif
