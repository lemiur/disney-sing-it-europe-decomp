// SoundInterface.cpp -- audio playback interface over ZoeSound, file I/O handler, and mic and video audio players

#include "game.h"
#include "zoeMath.h"

namespace Audio
{
static const unsigned int kStreamFileSize = 0x40000000;
static const unsigned int kAlign = 32;
}

namespace Audio
{
static void EndianBendian(char *addr, unsigned int numbytes);

/*
================
PlaybackEvent::PlaybackEvent

Creates and cues a named sound event from the given sound resource
================
*/
PlaybackEvent::PlaybackEvent(ZoeSound::SoundResource *pResource, const char *pEventName)
    : m_pResource(pResource), m_pEventName(pEventName)
{
    ASSERT(50, m_pResource);
    ASSERT(51, m_pEventName);
    m_pEvent = new ZoeSound::ZoeSoundEvent;
    ASSERT(54, m_pEvent);
    m_pEvent->CreateSoundEvent(m_pResource, m_pEventName, NULL);
    m_pCue = new ZoeSound::ZoeSoundCue;
    ASSERT(57, m_pCue);
    m_handle = m_pEvent->Cue(m_pCue);
}

/*
================
PlaybackEvent::~PlaybackEvent

Uncues the playback handle if valid and deletes the cue and sound event
================
*/
PlaybackEvent::~PlaybackEvent()
{
    if (m_handle >= 0)
    {
        m_pEvent->UnCue(m_pCue, m_handle);
    }
    delete m_pCue;
    delete m_pEvent;
}

/*
================
FileSystemHandler::FileSystemHandler

Creates the file system resource for the media path. m_initialised is not set here: operator new clears the memory.
================
*/
FileSystemHandler::FileSystemHandler(const char *pMediaPath)
{
    m_pFileSystemHandler = new ZoeSound::FileSystemResource(pMediaPath, 0);
}

/*
================
FileSystemHandler::~FileSystemHandler
================
*/
FileSystemHandler::~FileSystemHandler()
{
    delete m_pFileSystemHandler;
}

/*
================
FileSystemHandler::Init

Registers the file I/O callbacks on the ZoeSound file system resource and marks the handler initialised
================
*/
void FileSystemHandler::Init()
{
    ASSERT(114, !m_initialised);
    m_pFileSystemHandler->SetCallbacks(this, FileSystemHandler::DoFileOpen, FileSystemHandler::DoFileClose,
        FileSystemHandler::DoFileRead, FileSystemHandler::DoFileSeek);
    m_initialised = true;
}

/*
================
FileSystemHandler::DeInit

Marks the file system handler as uninitialised
================
*/
void FileSystemHandler::DeInit()
{
    ASSERT(121, m_initialised);
    m_initialised = false;
}

/*
================
FileSystemHandler::DoFileOpen

Static ZoeSound open callback that forwards the request to the FileSystemHandler instance in pMe
================
*/
bool FileSystemHandler::DoFileOpen(void *pMe, const char *pName, unsigned int *pFileSize, void **pHandle, void **pUserData)
{
    ASSERT(127, pMe);
    FileSystemHandler *pObj = (FileSystemHandler *) pMe;
    return pObj->FileOpen(pName, pFileSize, pHandle, pUserData);
}

/*
================
FileSystemHandler::DoFileClose

Static ZoeSound close callback that forwards the request to the FileSystemHandler instance in pMe
================
*/
bool FileSystemHandler::DoFileClose(void *pMe, void *pHandle, void *pUserData)
{
    ASSERT(135, pMe);
    FileSystemHandler *pObj = (FileSystemHandler *) pMe;
    return pObj->FileClose(pHandle, pUserData);
}

/*
================
FileSystemHandler::DoFileRead

Static ZoeSound read callback that forwards the request to the FileSystemHandler instance in pMe
================
*/
bool FileSystemHandler::DoFileRead(void *pMe, void *pHandle, void *pBuf, unsigned int sizeBytes, unsigned int *pBytesRead, void *pUserData)
{
    ASSERT(143, pMe);
    FileSystemHandler *pObj = (FileSystemHandler *) pMe;
    return pObj->FileRead(pHandle, pBuf, sizeBytes, pBytesRead, pUserData);
}

/*
================
FileSystemHandler::DoFileSeek

Static ZoeSound seek callback that forwards the request to the FileSystemHandler instance in pMe
================
*/
bool FileSystemHandler::DoFileSeek(void *pMe, void *pHandle, unsigned int pos, void *pUserData)
{
    ASSERT(151, pMe);
    FileSystemHandler *pObj = (FileSystemHandler *) pMe;
    return pObj->FileSeek(pHandle, pos, pUserData);
}

/*
================
FileSystemHandler::FileOpen

Opens a file via zoeDisk::Loader, returning its size in pFileSize and the loader pointer in pHandle. Always returns true.
================
*/
bool FileSystemHandler::FileOpen(const char *pName, unsigned int *pFileSize, void **pHandle, void **pUserData)
{
    ASSERT(159, m_initialised);
    ASSERT(160, pName);
    ASSERT(161, pFileSize);
    ASSERT(162, pHandle);
    zoeDisk::Loader *pLoader = new zoeDisk::Loader(pName);
    *pFileSize = pLoader->Remaining();
    *pHandle = pLoader;
    return true;
}

/*
================
FileSystemHandler::FileClose

Closes and deletes the zoeDisk::Loader stored in pHandle. Always returns true.
================
*/
bool FileSystemHandler::FileClose(void *pHandle, void *pUserData)
{
    ASSERT(174, m_initialised);
    ASSERT(175, pHandle);
    zoeDisk::Loader *pLoader = (zoeDisk::Loader *) pHandle;
    ASSERT(178, pLoader);
    delete pLoader;
    return true;
}

/*
================
FileSystemHandler::FileRead

Reads up to sizeBytes from the zoeDisk::Loader in pHandle into pBuf, clamped to the remaining bytes,
and stores the count in pBytesRead. Always returns true.
================
*/
bool FileSystemHandler::FileRead(void *pHandle, void *pBuf, unsigned int sizeBytes, unsigned int *pBytesRead, void *pUserData)
{
    ASSERT(185, m_initialised);
    ASSERT(186, pHandle);
    ASSERT(187, pBuf);
    ASSERT(188, pBytesRead);
    zoeDisk::Loader *pLoader = (zoeDisk::Loader *) pHandle;
    ASSERT(191, pLoader);
    unsigned int numBytesToRead = pLoader->Remaining();
    if (numBytesToRead > sizeBytes)
    {
        numBytesToRead = sizeBytes;
    }
    *pBytesRead = pLoader->Read(pBuf, numBytesToRead);
    return true;
}

/*
================
FileSystemHandler::FileSeek

Checks initialisation and reports success without moving the file position
================
*/
bool FileSystemHandler::FileSeek(void *pHandle, unsigned int pos, void *pUserData)
{
    ASSERT(204, m_initialised);
    return true;
}

/*
================
AudioPlaybackBuffer<T>::AudioPlaybackBuffer

Allocates and clears a ring of blocks holding sampleSize values each. The sound update rate determines the block count.
================
*/
template <class T> AudioPlaybackBuffer<T>::AudioPlaybackBuffer(unsigned int sampleSize)
{
    m_sampleSize = sampleSize;
    m_numInputFrames = StaticSingleton<SoundInterface>::Instance().GetSoundUpdateRate();
    m_maxBufferSize = m_sampleSize * m_numInputFrames;

    m_writeBufferCount = 0;
    m_readBufferCount = 0;

    m_currentInputBuffer = 0;
    m_writeBufferOffset = 0;

    m_currentOutputBuffer = 0;
    m_readBufferOffset = 0;

    zoePrintf("Creating Audio Input buffer of %d from a sample size of %d\n", m_maxBufferSize, m_sampleSize);
    m_pData = new T[m_maxBufferSize];
    unsigned int elementSize = sizeof(T);
    unsigned int numBytes = elementSize * m_maxBufferSize;
    memset(m_pData, 0, numBytes);

    sprintf(m_dataMutexAttr.name, "Audio Input Buffer Mutex");
    zthread_mutexattr_init(&m_dataMutexAttr);
    zthread_mutex_init(&m_dataMutex, &m_dataMutexAttr);
}

/*
================
AudioPlaybackBuffer<T>::~AudioPlaybackBuffer
================
*/
template <class T> AudioPlaybackBuffer<T>::~AudioPlaybackBuffer()
{
    delete[] m_pData;
}

/*
================
AudioPlaybackBuffer<T>::SetInputData

Appends the input to the ring. Drops the entire batch if the write would reach the reader's block on the next lap.
================
*/
template <class T> void AudioPlaybackBuffer<T>::SetInputData(const T *pData, unsigned int numValues)
{
    ASSERT(288, pData);
    ASSERT(289, numValues && ( numValues < m_maxBufferSize ));

    zthread_mutex_lock(&m_dataMutex);
    unsigned int numSamples = numValues;
    unsigned int numInputBuffers = (m_writeBufferOffset + numSamples) / m_sampleSize;
    unsigned long largestInputBuffer = m_writeBufferCount + numInputBuffers;
    unsigned long readBarrier = m_readBufferCount + m_numInputFrames;
    zthread_mutex_unlock(&m_dataMutex);

    if (largestInputBuffer < readBarrier)
    {
        unsigned int copyPosition = m_currentInputBuffer * m_sampleSize + m_writeBufferOffset;
        unsigned int newPosition = copyPosition + numSamples;
        unsigned int numBytes = 0;
        unsigned int thisCopyAmount = 0;

        if (newPosition > m_maxBufferSize)
        {
            thisCopyAmount = m_maxBufferSize - copyPosition;
            numBytes = thisCopyAmount * sizeof(T);
            memcpy(m_pData + copyPosition, pData, numBytes);

            numSamples -= thisCopyAmount;
            m_currentInputBuffer = 0;
            m_writeBufferOffset = 0;
        }

        numBytes = numSamples * sizeof(T);
        copyPosition = m_currentInputBuffer * m_sampleSize + m_writeBufferOffset;
        memcpy(m_pData + copyPosition, pData + thisCopyAmount, numBytes);

        newPosition = copyPosition + numSamples;
        m_writeBufferOffset = newPosition % m_sampleSize;
        m_currentInputBuffer = newPosition / m_sampleSize;

        zthread_mutex_lock(&m_dataMutex);
        m_writeBufferCount = largestInputBuffer;
        zthread_mutex_unlock(&m_dataMutex);
    }
}

/*
================
AudioPlaybackBuffer<T>::GetOutputData

Copies from the ring. Supplies silence before the first complete block or if the read would take the block count past the writer's.
================
*/
template <class T> void AudioPlaybackBuffer<T>::GetOutputData(T *pBuffer, unsigned int numValues)
{
    ASSERT(339, pBuffer);

    if (m_writeBufferCount)
    {
        zthread_mutex_lock(&m_dataMutex);
        unsigned int numOutputBuffers = (m_readBufferOffset + numValues) / m_sampleSize;
        unsigned long largestOutputBuffer = m_readBufferCount + numOutputBuffers;
        unsigned long writeBarrier = m_writeBufferCount;
        zthread_mutex_unlock(&m_dataMutex);

        // BUG: Counting only complete blocks lets a partial read return stale values beyond the write position.
        if (largestOutputBuffer <= writeBarrier)
        {
            unsigned int readPosition = m_currentOutputBuffer * m_sampleSize + m_readBufferOffset;
            unsigned int newPosition = readPosition + numValues;
            unsigned int thisCopyAmount = 0;

            if (newPosition > m_maxBufferSize)
            {
                thisCopyAmount = m_maxBufferSize - readPosition;
                unsigned int thisOffset = readPosition;
                memcpy(pBuffer, m_pData + thisOffset, thisCopyAmount * sizeof(T));
                m_currentOutputBuffer = 0;
                readPosition = 0;
            }

            unsigned int thisNumValues = numValues - thisCopyAmount;
            unsigned int thisOffset = readPosition;
            memcpy(pBuffer + thisCopyAmount, m_pData + thisOffset, thisNumValues * sizeof(T));

            newPosition = readPosition + thisNumValues;
            m_readBufferOffset = newPosition % m_sampleSize;
            m_currentOutputBuffer = newPosition / m_sampleSize;

            zthread_mutex_lock(&m_dataMutex);
            m_readBufferCount = largestOutputBuffer;
            zthread_mutex_unlock(&m_dataMutex);
        }
        else
        {
            unsigned int numBytes = numValues * sizeof(T);
            memset(pBuffer, 0, numBytes);
        }
    }
    else
    {
        unsigned int numBytes = numValues * sizeof(T);
        memset(pBuffer, 0, numBytes);
    }
}

/*
================
MicPlayer::MicPlayer

Allocates the playback buffer and float sample buffer for streaming a microphone's audio into pResource
================
*/
MicPlayer::MicPlayer(ZoeSound::SoundResource *pResource, unsigned int micId, unsigned int sampleSize)
    : m_pPlaybackResource((ZoeSound::PlayerResource *) pResource), m_micId(micId), m_sampleSize(sampleSize)
{
    ASSERT(456, m_pPlaybackResource);
    ASSERT(457, m_sampleSize);
    ASSERT(458, ( micId >= 0 ) && ( micId < Audio::kPlayersMax ));
    m_pPlaybackBuffer = new AudioPlaybackBuffer<float>(m_sampleSize);
    unsigned int numInputFrames = StaticSingleton<SoundInterface>::Instance().GetSoundUpdateRate();
    m_maxBufferSize = m_sampleSize * numInputFrames;
    m_pBuffer = new float[m_maxBufferSize];
}

/*
================
MicPlayer::~MicPlayer

Logs deletion of the microphone player and frees its sample and playback buffers
================
*/
MicPlayer::~MicPlayer()
{
    zoePrintf("Deleting PCM player for micid %d\n", m_micId);
    delete[] m_pBuffer;
    delete m_pPlaybackBuffer;
}

/*
================
MicPlayer::Init

Clears the sample buffer, registers the ZoeSound PCM and file callbacks on the playback resource, and marks the player initialised
================
*/
void MicPlayer::Init()
{
    ASSERT(479, !m_initialised);
    ASSERT(480, m_pPlaybackResource);
    unsigned int numBytes = m_maxBufferSize * sizeof(float);
    memset(m_pBuffer, 0, numBytes);
    m_pPlaybackResource->SetCallbacks(this, MicPlayer::DoPCMRead, MicPlayer::DoFileOpen, MicPlayer::DoFileRead);
    m_initialised = true;
}

/*
================
MicPlayer::DeInit

Clears the sample buffer and marks the microphone player as uninitialised
================
*/
void MicPlayer::DeInit()
{
    ASSERT(492, m_initialised);
    unsigned int numBytes = m_maxBufferSize * sizeof(float);
    memset(m_pBuffer, 0, numBytes);
    m_initialised = false;
}

/*
================
MicPlayer::Update

Queues samples from a connected microphone only for a nonempty block strictly smaller than m_maxBufferSize
================
*/
void MicPlayer::Update()
{
    ASSERT(501, m_initialised);
    NewMicFactory &curr_mic_factory = GetNewMicFactory();
    NewMic &curr_mic = curr_mic_factory.GetMic(m_micId);
    if (curr_mic.IsConnected())
    {
        unsigned int numMicValues = curr_mic.NumValues();
        if (numMicValues != 0 && numMicValues < m_maxBufferSize)
        {
            GetInputData(&curr_mic, numMicValues);
        }
    }
}

/*
================
MicPlayer::DoPCMRead

Static ZoeSound PCM read callback that forwards the request to the MicPlayer instance in pMe
================
*/
bool MicPlayer::DoPCMRead(void *pMe, void *pSound, void *pData, unsigned int numChars)
{
    ASSERT(517, pMe);
    MicPlayer *pObj = (MicPlayer *) pMe;
    return pObj->PCMRead(pSound, pData, numChars);
}

/*
================
MicPlayer::DoFileOpen

Static ZoeSound open callback that forwards the request to the MicPlayer instance in pMe
================
*/
bool MicPlayer::DoFileOpen(void *pMe, const char *pName, unsigned int *pFileSize, void **pHandle, void **pUserData)
{
    ASSERT(525, pMe);
    MicPlayer *pObj = (MicPlayer *) pMe;
    return pObj->FileOpen(pName, pFileSize, pHandle, pUserData);
}

/*
================
MicPlayer::DoFileRead

Static ZoeSound read callback that forwards the request to the MicPlayer instance in pMe
================
*/
bool MicPlayer::DoFileRead(void *pMe, void *pHandle, void *pBuf, unsigned int sizeBytes, unsigned int *pBytesRead, void *pUserData)
{
    ASSERT(532, pMe);
    MicPlayer *pObj = (MicPlayer *) pMe;
    return pObj->FileRead(pHandle, pBuf, sizeBytes, pBytesRead, pUserData);
}

/*
================
MicPlayer::PCMRead

Checks the microphone ID and writes as many whole 16-bit samples as fit in numChars bytes
================
*/
bool MicPlayer::PCMRead(void *pSound, void *pData, unsigned int numChars)
{
    ASSERT(539, m_initialised);
    ASSERT(540, pSound);
    ASSERT(541, pData);
    ASSERT(542, numChars);
    const ZoeSound::PlayerResource *pInfo = (ZoeSound::PlayerResource *) pSound;
    unsigned int micId = pInfo->GetResourceHandle();
    ASSERT(548, micId == m_micId);
    unsigned int numShorts = numChars / sizeof(short);
    short *pBuffer = (short *) pData;
    GetOutputData(pBuffer, numShorts);
    return true;
}

/*
================
MicPlayer::FileOpen

Opens a virtual audio stream for ZoeSound by returning m_pPlaybackResource as the handle and kStreamFileSize as the stream size. Always returns true.
================
*/
bool MicPlayer::FileOpen(const char *pName, unsigned int *pFileSize, void **pHandle, void **pUserData)
{
    ASSERT(558, m_initialised);
    ASSERT(559, pName);
    ASSERT(560, pFileSize);
    ASSERT(561, pHandle);
    *pHandle = m_pPlaybackResource;
    *pFileSize = kStreamFileSize;
    return true;
}

/*
================
MicPlayer::FileRead

Checks the microphone ID and writes whole 16-bit samples. Reports the full requested byte count even for an odd size.
================
*/
bool MicPlayer::FileRead(void *pHandle, void *pBuf, unsigned int sizeBytes, unsigned int *pBytesRead, void *pUserData)
{
    ASSERT(572, m_initialised);
    ASSERT(573, pHandle);
    ASSERT(574, pBuf);
    ASSERT(575, pBytesRead);
    const ZoeSound::PlayerResource *pInfo = (ZoeSound::PlayerResource *) pHandle;
    unsigned int micId = pInfo->GetResourceHandle();
    ASSERT(583, micId == m_micId);
    unsigned int numShorts = sizeBytes / sizeof(short);
    short *pBuffer = (short *) pBuf;
    GetOutputData(pBuffer, numShorts);
    *pBytesRead = sizeBytes;
    return true;
}

/*
================
MicPlayer::GetInputData

Copies numMicValues float samples from pMic into the playback buffer
================
*/
void MicPlayer::GetInputData(const NewMic *pMic, unsigned int numMicValues)
{
    ASSERT(594, m_initialised);
    ASSERT(595, pMic);
    ASSERT(596, numMicValues && ( numMicValues < m_maxBufferSize ));
    const float *pData = pMic->GetValues();
    m_pPlaybackBuffer->SetInputData(pData, numMicValues);
}

/*
================
MicPlayer::GetOutputData

Pulls numShorts float samples from the playback buffer and converts them into signed 16-bit PCM samples in pBuffer
================
*/
void MicPlayer::GetOutputData(short *pBuffer, unsigned int numShorts)
{
    ASSERT(616, m_initialised);
    ASSERT(617, pBuffer);
    ASSERT(618, numShorts <= m_maxBufferSize);
    m_pPlaybackBuffer->GetOutputData(m_pBuffer, numShorts);
    for (unsigned int bufferIndex = 0; bufferIndex < numShorts; bufferIndex++)
    {
        pBuffer[bufferIndex] = (short) (m_pBuffer[bufferIndex] * 32767.0f);
    }
}

/*
================
EndianBendian

Reverses the bytes of each 32-bit word in place. The byte count must be a multiple of four.
================
*/
static void EndianBendian(char *addr, unsigned int numbytes)
{
    while (numbytes >= 4)
    {
        char a = addr[0];
        char b = addr[1];
        char c = addr[2];
        char d = addr[3];
        addr[0] = d;
        addr[1] = c;
        addr[2] = b;
        addr[3] = a;
        addr += 4;
        numbytes -= 4;
    }
    ASSERT(674, numbytes == 0);
}

/*
================
VideoPlayer::VideoPlayer

Allocates the playback buffer and byte sample buffer for streaming a video's audio from pAudioSource into pResource
================
*/
VideoPlayer::VideoPlayer(ZoeSound::SoundResource *pResource, const AudioSource *pAudioSource, unsigned int sampleSize)
    : m_pPlaybackResource((ZoeSound::PlayerResource *) pResource), m_pAudioSource(pAudioSource), m_sampleSize(sampleSize)
{
    ASSERT(724, m_pPlaybackResource);
    ASSERT(725, m_pAudioSource);
    m_resourceId = m_pPlaybackResource->GetResourceHandle();
    m_pPlaybackBuffer = new AudioPlaybackBuffer<unsigned char>(m_sampleSize);
    unsigned int numInputFrames = StaticSingleton<SoundInterface>::Instance().GetSoundUpdateRate();
    m_maxBufferSize = m_sampleSize * numInputFrames;
    m_pBuffer = new unsigned char[m_maxBufferSize];
    zoePrintf("Creating Video buffer of %d at address %p\n", m_maxBufferSize, m_pBuffer);
}

/*
================
VideoPlayer::~VideoPlayer

Logs deletion of the video audio player and frees its sample and playback buffers
================
*/
VideoPlayer::~VideoPlayer()
{
    zoePrintf("Deleting Video Audio Player\n");
    delete[] m_pBuffer;
    delete m_pPlaybackBuffer;
}

/*
================
VideoPlayer::Init

Clears the video audio sample buffer and marks the video player initialised
================
*/
void VideoPlayer::Init()
{
    ASSERT(749, !m_initialised);
    ASSERT(750, m_pPlaybackResource);
    unsigned int numBytes = m_maxBufferSize;
    memset(m_pBuffer, 0, numBytes);
    m_initialised = true;
}

/*
================
VideoPlayer::DeInit

Clears the video audio sample buffer and marks the video player as uninitialised
================
*/
void VideoPlayer::DeInit()
{
    ASSERT(761, m_initialised);
    unsigned int numBytes = m_maxBufferSize;
    memset(m_pBuffer, 0, numBytes);
    m_initialised = false;
}

/*
================
VideoPlayer::Update

No-op per-frame update; only asserts that the video player is initialised
================
*/
void VideoPlayer::Update()
{
    ASSERT(771, m_initialised);
}

/*
================
VideoPlayer::DoOpen

Static ZoeSound open callback that forwards the request to the VideoPlayer instance in pMe
================
*/
bool VideoPlayer::DoOpen(void *pMe, const char *pName, unsigned int *pFileSize, void **pHandle, void **pUserData)
{
    ASSERT(790, pMe);
    VideoPlayer *pObj = (VideoPlayer *) pMe;
    return pObj->Open(pName, pFileSize, pHandle, pUserData);
}

/*
================
VideoPlayer::DoRead

Static ZoeSound read callback that forwards the request to the VideoPlayer instance in pMe
================
*/
bool VideoPlayer::DoRead(void *pMe, void *pHandle, void *pBuf, unsigned int sizeBytes, unsigned int *pBytesRead, void *pUserData)
{
    ASSERT(798, pMe);
    VideoPlayer *pObj = (VideoPlayer *) pMe;
    return pObj->Read(pHandle, pBuf, sizeBytes, pBytesRead, pUserData);
}

/*
================
VideoPlayer::Open

Opens a virtual video audio stream for ZoeSound by returning m_pPlaybackResource as the handle
and kStreamFileSize as the stream size. Always returns true.
================
*/
bool VideoPlayer::Open(const char *pName, unsigned int *pFileSize, void **pHandle, void **pUserData)
{
    ASSERT(806, m_initialised);
    ASSERT(807, pName);
    ASSERT(808, pFileSize);
    ASSERT(809, pHandle);
    *pHandle = m_pPlaybackResource;
    *pFileSize = kStreamFileSize;
    return true;
}

/*
================
VideoPlayer::Read

Fills pBuf with sizeBytes bytes of buffered video audio and writes sizeBytes to pBytesRead,
after verifying the handle matches m_resourceId. Always returns true.
================
*/
bool VideoPlayer::Read(void *pHandle, void *pBuf, unsigned int sizeBytes, unsigned int *pBytesRead, void *pUserData)
{
    ASSERT(820, m_initialised);
    ASSERT(821, pHandle);
    ASSERT(822, pBuf);
    ASSERT(823, pBytesRead);
    const ZoeSound::PlayerResource *pInfo = (ZoeSound::PlayerResource *) pHandle;
    int thisId = pInfo->GetResourceHandle();
    ASSERT(830, m_resourceId == thisId);
    unsigned char *pBuffer = (unsigned char *) pBuf;
    GetOutputData(pBuffer, sizeBytes);
    *pBytesRead = sizeBytes;
    return true;
}

/*
================
VideoPlayer::GetInputData

Copies numValues bytes of video audio from pBuffer into the playback buffer
================
*/
void VideoPlayer::GetInputData(const unsigned char *pBuffer, unsigned int numValues)
{
    ASSERT(840, m_initialised);
    ASSERT(841, pBuffer);
    ASSERT(842, numValues && ( numValues < m_maxBufferSize ));
    m_pPlaybackBuffer->SetInputData(pBuffer, numValues);
}

/*
================
VideoPlayer::GetOutputData

Pulls numChars bytes of video audio from the playback buffer into pBuffer, then clears the staging buffer
================
*/
void VideoPlayer::GetOutputData(unsigned char *pBuffer, unsigned int numChars)
{
    ASSERT(849, m_initialised);
    ASSERT(850, pBuffer);
    ASSERT(851, numChars <= m_maxBufferSize);
    m_pPlaybackBuffer->GetOutputData(m_pBuffer, numChars);
    for (unsigned int bufferIndex = 0; bufferIndex < numChars; bufferIndex++)
    {
        pBuffer[bufferIndex] = m_pBuffer[bufferIndex];
    }
    unsigned int numBytes = m_maxBufferSize;
    memset(m_pBuffer, 0, numBytes);
}

/*
================
SoundInterface::SoundInterface

Clears the file and video pointers, the first microphone slot and the rate counters. The interface starts uninitialised.
================
*/
SoundInterface::SoundInterface()
    : m_pFileSystemHandler(NULL), m_pVideoPlayer(NULL), m_numUpdates(0), m_accumulatedFrameTime(0.0f), m_frameRate(0), m_initialised(false)
{
    // BUG: passes kPlayersMax (4 bytes) instead of sizeof(m_pMicPlayers), leaving m_pMicPlayers[1..3] unzeroed
    memset(m_pMicPlayers, 0, kPlayersMax);
}

/*
================
SoundInterface::~SoundInterface

Shuts down the sound interface if it is still initialised
================
*/
SoundInterface::~SoundInterface()
{
    if (m_initialised)
    {
        DestroySound();
    }
}

/*
================
SoundInterface::InitSound

Registers file callbacks for the front end banks and starts the sound system with a one MiB memory budget
================
*/
void SoundInterface::InitSound()
{
    ASSERT(881, !m_initialised);
    m_pFileSystemHandler = new FileSystemHandler(kFrontEndBankPrefix);
    ASSERT(884, m_pFileSystemHandler);
    m_pFileSystemHandler->Init();
    ZoeSound::FileSystemResource *pFileResource = m_pFileSystemHandler->GetFileSystemResource();
    ASSERT(887, pFileResource);
    StaticSingleton<ZoeSound::ZoeSoundSystem>::Instance().Init(pFileResource, kAudioMemorySize);
    m_initialised = true;
}

/*
================
SoundInterface::DestroySound

Shuts down ZoeSoundSystem, releases the file system handler and video playback record,
and marks the sound interface uninitialised
================
*/
void SoundInterface::DestroySound()
{
    ASSERT(894, m_initialised);
    // BUG: passes kPlayersMax (4 bytes) instead of sizeof(m_pMicPlayers), leaving m_pMicPlayers[1..3] uncleared
    memset(m_pMicPlayers, 0, kPlayersMax);
    StaticSingleton<ZoeSound::ZoeSoundSystem>::Instance().DeInit();
    if (m_pFileSystemHandler != NULL)
    {
        m_pFileSystemHandler->DeInit();
        delete m_pFileSystemHandler;
        m_pFileSystemHandler = NULL;
    }
    if (m_pVideoPlayer != NULL)
    {
        // BUG: frees only the record. Its player, cue, resource and event leak; StopVideoPlayback deletes them.
        delete m_pVideoPlayer;
        m_pVideoPlayer = NULL;
    }
    m_initialised = false;
}

/*
================
SoundInterface::UpdateSound

Updates the sound system and each present player. Rounds the running update rate to the nearest whole number of updates per second.
================
*/
void SoundInterface::UpdateSound()
{
    ASSERT(913, m_initialised);
    StaticSingleton<ZoeSound::ZoeSoundSystem>::Instance().Update();
    for (unsigned int micId = 0; micId < kPlayersMax; micId++)
    {
        if (m_pMicPlayers[micId] != NULL)
        {
            m_pMicPlayers[micId]->m_pMicPlayer->Update();
        }
    }
    if (m_pVideoPlayer != NULL)
    {
        m_pVideoPlayer->m_pPlayer->Update();
    }
    m_numUpdates++;
    m_accumulatedFrameTime += GetPrevFrameTime();
    m_frameRate = (unsigned int) (1.0f / (m_accumulatedFrameTime / m_numUpdates) + 0.5f);
}

/*
================
SoundInterface::PauseSound

Requests a pause from ZoeSoundSystem
================
*/
void SoundInterface::PauseSound()
{
    ASSERT(933, m_initialised);
    StaticSingleton<ZoeSound::ZoeSoundSystem>::Instance().Pause();
}

/*
================
SoundInterface::ResumeSound

Resumes paused audio playback in ZoeSoundSystem
================
*/
void SoundInterface::ResumeSound()
{
    ASSERT(939, m_initialised);
    StaticSingleton<ZoeSound::ZoeSoundSystem>::Instance().Resume();
}

/*
================
SoundInterface::StopSound

Requests a stop from ZoeSoundSystem
================
*/
void SoundInterface::StopSound()
{
    ASSERT(945, m_initialised);
    StaticSingleton<ZoeSound::ZoeSoundSystem>::Instance().Stop();
}

/*
================
SoundInterface::Alloc

Allocates nBytesToAllocate bytes from ZoeSoundSystem's audio memory pool and returns the pointer
================
*/
void *SoundInterface::Alloc(unsigned int nBytesToAllocate)
{
    ASSERT(951, m_initialised);
    ASSERT(952, nBytesToAllocate);
    return StaticSingleton<ZoeSound::ZoeSoundSystem>::Instance().Alloc(nBytesToAllocate);
}

/*
================
SoundInterface::Free

Releases a block previously allocated from ZoeSoundSystem's audio memory pool
================
*/
void SoundInterface::Free(void *pMemory)
{
    ASSERT(958, m_initialised);
    ASSERT(959, pMemory);
    StaticSingleton<ZoeSound::ZoeSoundSystem>::Instance().Free(pMemory);
}

/*
================
SoundInterface::GetAddress

Returns the ZoeSound address corresponding to the allocated block pMemory
================
*/
unsigned int SoundInterface::GetAddress(void *pMemory)
{
    ASSERT(965, m_initialised);
    ASSERT(966, pMemory);
    return StaticSingleton<ZoeSound::ZoeSoundSystem>::Instance().GetAddress(pMemory);
}

/*
================
SoundInterface::ReserveVoice

Reserves the given voice in ZoeSoundSystem and returns whether the reservation succeeded
================
*/
bool SoundInterface::ReserveVoice(unsigned int voiceNumber)
{
    ASSERT(972, m_initialised);
    return StaticSingleton<ZoeSound::ZoeSoundSystem>::Instance().ReserveVoice(voiceNumber);
}

/*
================
SoundInterface::LoadBank

Loads the sound bank in pResource, asserts that loading succeeded, and returns the result
================
*/
bool SoundInterface::LoadBank(ZoeSound::SoundResource *pResource)
{
    ASSERT(978, m_initialised);
    ASSERT(979, pResource);
    bool isLoaded = false;
    isLoaded = pResource->Load();
    ASSERT(983, isLoaded);
    return isLoaded;
}

/*
================
SoundInterface::UnloadBank

Unloads the sound bank in pResource, asserts that unloading succeeded, and returns the result
================
*/
bool SoundInterface::UnloadBank(ZoeSound::SoundResource *pResource)
{
    ASSERT(989, m_initialised);
    ASSERT(990, pResource);
    bool isUnloaded = false;
    isUnloaded = pResource->Unload();
    ASSERT(993, isUnloaded);
    return isUnloaded;
}

/*
================
SoundInterface::CreateSoundEvent

Allocates and returns a new PlaybackEvent for the named sound event in pResource
================
*/
PlaybackEvent *SoundInterface::CreateSoundEvent(ZoeSound::SoundResource *pResource, const char *pEventName)
{
    ASSERT(999, m_initialised);
    ASSERT(1000, pResource);
    ASSERT(1001, pEventName);
    PlaybackEvent *pEvent = new PlaybackEvent(pResource, pEventName);
    return pEvent;
}

/*
================
SoundInterface::DestroySoundEvent

Deletes a PlaybackEvent created by CreateSoundEvent
================
*/
void SoundInterface::DestroySoundEvent(PlaybackEvent *pPlaybackEvent)
{
    ASSERT(1008, m_initialised);
    ASSERT(1009, pPlaybackEvent);
    delete pPlaybackEvent;
}

/*
================
SoundInterface::Play

Starts playback of pPlaybackEvent unless its handle is -1
================
*/
void SoundInterface::Play(PlaybackEvent *pPlaybackEvent)
{
    ASSERT(1015, pPlaybackEvent);
    short handle = pPlaybackEvent->GetPlaybackHandle();
    if (handle != -1)
    {
        ZoeSound::ZoeSoundCue *pCue = pPlaybackEvent->GetCue();
        pCue->Play(handle);
    }
}

/*
================
SoundInterface::Stop

Stops playback of pPlaybackEvent using stopType unless its handle is -1
================
*/
void SoundInterface::Stop(PlaybackEvent *pPlaybackEvent, ZoeSound::SoundStopType stopType)
{
    ASSERT(1026, pPlaybackEvent);
    short handle = pPlaybackEvent->GetPlaybackHandle();
    if (handle != -1)
    {
        ZoeSound::ZoeSoundCue *pCue = pPlaybackEvent->GetCue();
        pCue->Stop(handle, stopType);
    }
}

/*
================
SoundInterface::StartMicPlayback

Disabled stub for microphone playback through ZoeSound; always returns -1
================
*/
short SoundInterface::StartMicPlayback(unsigned int sampleRate, unsigned int numChannels, unsigned int micId)
{
    unsigned int decodeBufferSize;
    unsigned int streamBufferSize;
    return -1;
}

/*
================
SoundInterface::StopMicPlayback

Disabled stub; stopping microphone playback through ZoeSound is a no-op
================
*/
void SoundInterface::StopMicPlayback(short playbackHandle, unsigned int micId, ZoeSound::SoundStopType stopType)
{
}

/*
================
SoundInterface::PauseMicPlayback

Disabled stub; pausing microphone playback through ZoeSound is a no-op
================
*/
void SoundInterface::PauseMicPlayback(short playbackHandle, unsigned int micId)
{
}

/*
================
SoundInterface::ResumeMicPlayback

Disabled stub; resuming microphone playback through ZoeSound is a no-op
================
*/
void SoundInterface::ResumeMicPlayback(short playbackHandle, unsigned int micId)
{
}

/*
================
SoundInterface::SetMicVolume

Disabled stub; setting microphone playback volume through ZoeSound is a no-op
================
*/
void SoundInterface::SetMicVolume(short playbackHandle, unsigned int micId, float volume)
{
}

/*
================
SoundInterface::StartVideoPlayback

Starts the video audio stream and returns its playback handle. The update rate must already be nonzero.
================
*/
short SoundInterface::StartVideoPlayback(const AudioSource *pAudioSource, unsigned int sampleRate, unsigned int numChannels)
{
    ASSERT(1106, m_initialised);
    zoePrintf("video audio sample rate %d, channels %d\n", sampleRate, numChannels);
    unsigned int decodeBufferSize = sampleRate / m_frameRate * numChannels;
    // guess: round up to the next block, then step back one block. The original spelling is unknown.
    decodeBufferSize = decodeBufferSize + (kAlign - decodeBufferSize % kAlign) - kAlign;
    unsigned int streamBufferSize = decodeBufferSize;
    m_pVideoPlayer = new VideoPlayback;
    m_pVideoPlayer->m_pSoundResource = new ZoeSound::PlayerResource(ZoeSound::kPlaybackFormatVAG, decodeBufferSize, streamBufferSize,
        sampleRate, numChannels, kPlayersMax);
    m_pVideoPlayer->m_pPlayer = new VideoPlayer(m_pVideoPlayer->m_pSoundResource, pAudioSource, decodeBufferSize);
    m_pVideoPlayer->m_pPlayer->Init();
    m_pVideoPlayer->m_pPlayerCue = new ZoeSound::PlayerCue;
    m_pVideoPlayer->m_pSoundEvent = new ZoeSound::PlayerEvent;
    m_pVideoPlayer->m_pSoundEvent->CreateSoundEvent(m_pVideoPlayer->m_pSoundResource, "MemPlayback", NULL);
    m_pVideoPlayer->m_playbackHandle = m_pVideoPlayer->m_pSoundEvent->Cue(m_pVideoPlayer->m_pPlayerCue);
    m_pVideoPlayer->m_pPlayerCue->Play(m_pVideoPlayer->m_playbackHandle);
    return m_pVideoPlayer->m_playbackHandle;
}

/*
================
SoundInterface::StopVideoPlayback

Stops and uncues the active video audio stream, tears down its VideoPlayer and ZoeSound objects, and clears m_pVideoPlayer
================
*/
void SoundInterface::StopVideoPlayback(short playbackHandle, ZoeSound::SoundStopType stopType)
{
    ASSERT(1127, m_initialised);
    ASSERT(1128, m_pVideoPlayer);
    ASSERT(1129, m_pVideoPlayer->m_playbackHandle == playbackHandle);
    m_pVideoPlayer->m_pPlayerCue->Stop(m_pVideoPlayer->m_playbackHandle, stopType);
    m_pVideoPlayer->m_pSoundEvent->UnCue(m_pVideoPlayer->m_pPlayerCue, m_pVideoPlayer->m_playbackHandle);
    m_pVideoPlayer->m_pPlayer->DeInit();
    delete m_pVideoPlayer->m_pPlayerCue;
    delete m_pVideoPlayer->m_pSoundResource;
    delete m_pVideoPlayer->m_pPlayer;
    delete m_pVideoPlayer->m_pSoundEvent;
    delete m_pVideoPlayer;
    m_pVideoPlayer = NULL;
}

/*
================
SoundInterface::PauseVideoPlayback

No-op stub for pausing video audio playback; only asserts that the sound interface is initialised
================
*/
void SoundInterface::PauseVideoPlayback(short playbackHandle)
{
    ASSERT(1143, m_initialised);
}

/*
================
SoundInterface::ResumeVideoPlayback

No-op stub for resuming video audio playback; only asserts that the sound interface is initialised
================
*/
void SoundInterface::ResumeVideoPlayback(short playbackHandle)
{
    ASSERT(1148, m_initialised);
}
}
