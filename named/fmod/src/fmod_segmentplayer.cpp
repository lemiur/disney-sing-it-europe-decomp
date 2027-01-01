// fmod_segmentplayer.cpp -- Plays the segments of a piece of music one after the other.
#include "fmod_segmentplayer.h"

namespace FMOD
{
/*
================
SegmentQueue::pop_back
================
*/
void SegmentQueue::pop_back(Segment **segment)
{
    if (mCount == 0)
    {
        if (segment)
        {
            *segment = 0;
        }
        return;
    }

    unsigned int last = ((mFirst + mCount) % mCapacity + mCapacity - 1) % mCapacity;
    if (segment)
    {
        *segment = mSegment[last];
    }

    mSegment[last] = 0;
    mCount--;
}
}
