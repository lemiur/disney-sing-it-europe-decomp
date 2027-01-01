// NewMicPS2Logitech.h -- PlayStation 2 Logitech microphone factory

#include "game.h"

namespace Audio
{
/*
================
MicFactoryPS2Logitech::GetNum

Returns the fixed count of two microphone slots managed by the factory
================
*/
inline unsigned int MicFactoryPS2Logitech::GetNum() const
{
    return 2;
}
}
