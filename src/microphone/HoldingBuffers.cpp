// HoldingBuffers.cpp -- fixed-capacity sample buffers for incoming microphone audio

#include "game.h"

namespace Audio
{
static unsigned int NUM = 2;
static unsigned int CAPACITY = 16384;
static HoldingBuffer **g_buffs = NULL;

/*
================
HoldingBuffer::HoldingBuffer

Allocates an empty sample buffer with room for 16384 floats
================
*/
HoldingBuffer::HoldingBuffer()
    : m_capacity(CAPACITY), m_f(new float[m_capacity]), m_index(0), m_pushCount(0)
{
}

/*
================
HoldingBuffer::Push

Appends num float samples to the buffer and counts the push. The caller must ensure the buffer has enough space remaining.
================
*/
void HoldingBuffer::Push(const float *f, unsigned int num)
{
    ASSERT(26, m_index + num <= m_capacity);
    memcpy(&m_f[m_index], f, num * sizeof(float));
    m_index += num;
    m_pushCount++;
}

/*
================
InitHoldingBuffers

Allocates the array of microphone holding buffers. Must be called once before any buffer is requested.
================
*/
void InitHoldingBuffers()
{
    ASSERT(36, !g_buffs);
    g_buffs = new HoldingBuffer *[NUM];
    for (unsigned int i = 0; i < NUM; i++)
    {
        g_buffs[i] = new HoldingBuffer;
    }
}

/*
================
GetHoldingBuffer

Returns the holding buffer for microphone channel i. InitHoldingBuffers must have been called first, and i must be less than NUM.
================
*/
HoldingBuffer &GetHoldingBuffer(unsigned int i)
{
    ASSERT(44, i < NUM);
    ASSERT(45, g_buffs);
    HoldingBuffer *pb = g_buffs[i];
    ASSERT(47, pb);
    return *pb;
}
}
