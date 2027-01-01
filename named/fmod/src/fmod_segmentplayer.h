// fmod_segmentplayer.h -- Plays the segments of a piece of music one after the other.
#ifndef FMOD_SEGMENTPLAYER_H
#define FMOD_SEGMENTPLAYER_H

#include "fmod.hpp"

namespace FMOD
{
class Segment;

// a ring of segments that wait
class SegmentQueue
{
public:
    void pop_back(Segment **segment);

    Segment **mSegment;     // our name; +0x00
    unsigned int mCapacity; // our name; +0x04
    unsigned int mCount;    // our name; +0x08
    unsigned int mFirst;    // our name; +0x0c
};
}

#endif
