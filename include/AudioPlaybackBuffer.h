// AudioPlaybackBuffer.h -- the class template of the two playback buffers, from the records of its instances for float and unsigned char

#ifndef AUDIOPLAYBACKBUFFER_H
#define AUDIOPLAYBACKBUFFER_H

#include "types.h"

namespace Audio
{
template <class T> class AudioPlaybackBuffer
{
public:
    AudioPlaybackBuffer(unsigned int size);
    ~AudioPlaybackBuffer();
    void SetInputData(const T *pData, unsigned int numValues);
    void GetOutputData(T *pData, unsigned int numValues);
    unsigned int GetSize() const;
    unsigned int GetCurrentWritePosition() const;
    unsigned int GetCurrentReadPosition() const;

private:
    AudioPlaybackBuffer(const AudioPlaybackBuffer &);
    AudioPlaybackBuffer &operator=(const AudioPlaybackBuffer &);

    unsigned long m_writeBufferCount;
    unsigned long m_readBufferCount;
    zthread_mutex m_dataMutex;
    zthread_mutex_attr m_dataMutexAttr;
    T *m_pData;
    unsigned int m_maxBufferSize;
    unsigned int m_numOutputSamples;
    unsigned int m_currentInputBuffer;
    unsigned int m_writeBufferOffset;
    unsigned int m_currentOutputBuffer;
    unsigned int m_readBufferOffset;
    unsigned int m_numInputFrames;
    unsigned int m_sampleSize;
};
}

#endif
