// HoldingBuffers.h -- floating-point sample buffer for audio

#include "game.h"

namespace Audio
{
/*
================
HoldingBuffer::Clear

Empties the buffer and resets the push count
================
*/
inline void HoldingBuffer::Clear()
{
    m_index = 0;
    m_pushCount = 0;
}

/*
================
HoldingBuffer::NumValues
================
*/
inline unsigned int HoldingBuffer::NumValues()
{
    return m_index;
}

/*
================
HoldingBuffer::GetValues
================
*/
inline const float *HoldingBuffer::GetValues() const
{
    return m_f;
}
}
