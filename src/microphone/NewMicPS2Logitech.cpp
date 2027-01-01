// NewMicPS2Logitech.cpp -- Logitech USB microphone input on PS2

#include "game.h"

namespace Audio
{
static const unsigned int SAMPLE_RATE = 48000;
static const unsigned int BUFFER_SIZE = 100;
static const unsigned int MIC_CAPACITY_SAMPLES = 4800;
static const unsigned int kNumChannels = 1;

/*
================
NewMicPS2Logitech::NewMicPS2Logitech

Allocates the sample buffers and creates the playback wrapper for a Logitech USB microphone
================
*/
NewMicPS2Logitech::NewMicPS2Logitech(unsigned int id)
    : m_capacity(MIC_CAPACITY_SAMPLES * 3), m_size(0), m_shorts(new short[m_capacity]), m_floats(new float[m_capacity]), m_device(-1), m_id(id), m_handle(-1)
{
    zoePrintf("NewMicPS2Logitech constructor (%d)\n", id);
    m_pPlayback = new NewMicPlayback(this, id);
}

/*
================
NewMicPS2Logitech::~NewMicPS2Logitech

Frees the sample buffers and the playback wrapper
================
*/
NewMicPS2Logitech::~NewMicPS2Logitech()
{
    // 0x70000000 is PS2 scratchpad RAM, which must not be freed
    if (m_shorts != NULL && (unsigned int) m_shorts != 0x70000000)
    {
        // BUG: m_shorts and m_floats were allocated with new[], so delete instead of delete[] is undefined behaviour (should be delete[])
        delete m_shorts;
        m_shorts = NULL;
    }
    delete m_floats;
    m_floats = NULL;
    delete m_pPlayback;
}

/*
================
NewMicPS2Logitech::Update

Reads new samples from the microphone, converts them to floats, and updates playback when connected
================
*/
void NewMicPS2Logitech::Update(float time)
{
    if (IsConnected())
    {
        ScopedProfilerSegment blue(0x0000FFFF);
        ReadFromMic();
        ShortToFloat();
        m_pPlayback->Update(time);
    }
}

/*
================
NewMicPS2Logitech::NumValues

Returns the number of samples available from the latest microphone read
================
*/
unsigned int NewMicPS2Logitech::NumValues() const
{
    const unsigned int num = m_size;
    return num;
}

/*
================
NewMicPS2Logitech::GetValues

Returns the buffer of normalised float samples from the latest microphone read
================
*/
const float *NewMicPS2Logitech::GetValues() const
{
    float *f = m_floats;
    return f;
}

/*
================
NewMicPS2Logitech::ForceFeed

Copies caller-supplied float samples directly into the microphone buffer
================
*/
void NewMicPS2Logitech::ForceFeed(const float *values, unsigned int num)
{
    if (num > m_capacity)
    {
        zoePrintf("Asked to store %d, capacity only %d\n", num, m_capacity);
    }
    ASSERT(143, num <= m_capacity);
    m_size = num;
    memcpy(m_floats, values, num * sizeof(float));
}

/*
================
NewMicPS2Logitech::SetPlayback

Checks that the playback wrapper exists; does not forward the playback flag
================
*/
void NewMicPS2Logitech::SetPlayback(bool playback)
{
    ASSERT(152, m_pPlayback);
}

/*
================
NewMicPS2Logitech::GetPlayback

Returns whether live microphone playback is enabled
================
*/
bool NewMicPS2Logitech::GetPlayback() const
{
    ASSERT(158, m_pPlayback);
    return m_pPlayback->GetPlayback();
}

/*
================
NewMicPS2Logitech::SetVolume

Sets the microphone playback volume
================
*/
void NewMicPS2Logitech::SetVolume(float volume)
{
    ASSERT(164, m_pPlayback);
    m_pPlayback->SetVolume(volume);
}

/*
================
NewMicPS2Logitech::GetVolume

Returns the current microphone playback volume
================
*/
float NewMicPS2Logitech::GetVolume() const
{
    ASSERT(170, m_pPlayback);
    return m_pPlayback->GetVolume();
}

/*
================
NewMicPS2Logitech::GetSampleRate
================
*/
unsigned int NewMicPS2Logitech::GetSampleRate() const
{
    return SAMPLE_RATE;
}

/*
================
NewMicPS2Logitech::IsConnected

Returns true while a Logitech USB microphone device handle is open
================
*/
bool NewMicPS2Logitech::IsConnected() const
{
    bool connected = m_device != -1;
    return connected;
}

/*
================
FillParams

Fills Logitech audio open parameters for mono 16-bit recording at 48 kHz with a 100 ms buffer
================
*/
static void FillParams(lgAudOpenParam &p)
{
    p.Mode = 2; // recording mode
    p.RecordingFormat.Channels = kNumChannels;
    p.RecordingFormat.BitResolution = 16;
    p.RecordingFormat.SamplingRate = SAMPLE_RATE;
    p.RecordingFormat.BufferMilliseconds = BUFFER_SIZE;
}

/*
================
NewMicPS2Logitech::ReadFromMic

Reads available 16-bit audio samples from the Logitech USB microphone and marks it disconnected if the device is lost
================
*/
void NewMicPS2Logitech::ReadFromMic()
{
    int mode = 1; // guess: non-blocking read
    unsigned char *dest = (unsigned char *) m_shorts;
    const int capacityBytes = MIC_CAPACITY_SAMPLES * sizeof(short);
    int numBytes = capacityBytes;
    unsigned int result = lgAudRead(m_device, mode, dest, &numBytes);
    if (result == 0x80000006) // device lost
    {
        zoePrintf("Mic %d device %x has been lost\n", m_id, m_device);
        m_device = -1;
        numBytes = 0;
    }
    else
    {
        ASSERT(218, result == LGAUD_SUCCESS);
    }
    bool full = numBytes == capacityBytes;
    if (full)
    {
        zoePrintf("Mic %d filled to capacity, probably lost data\n", m_id);
    }
    ASSERT(224, numBytes % sizeof (short) == 0);
    m_size = numBytes / sizeof(short);
    ASSERT(226, m_size <= m_capacity);
}

/*
================
NewMicPS2Logitech::ShortToFloat

Converts the 16-bit signed PCM samples in m_shorts to normalised floats in m_floats
================
*/
void NewMicPS2Logitech::ShortToFloat()
{
    const unsigned int LARGEST_SIGNED_SHORT = 32768;
    const float ONE_OVER_LARGEST_SHORT = 1.0f / LARGEST_SIGNED_SHORT;
    for (unsigned int i = 0; i < m_size; i++)
    {
        float f = (float) m_shorts[i];
        f *= ONE_OVER_LARGEST_SHORT;
        m_floats[i] = f;
    }
}

/*
================
alloc_cb

Allocates a memory buffer for the Logitech audio library
================
*/
static void *alloc_cb(unsigned int size)
{
    void *mem = new char[size];
    ASSERT(247, mem);
    return mem;
}

/*
================
free_cb

Frees a memory buffer previously allocated for the Logitech audio library
================
*/
static void free_cb(void *_mem)
{
    ASSERT(253, _mem);
    char *mem = (char *) _mem;
    // BUG: allocated with new[] in alloc_cb, so delete instead of delete[] is undefined behaviour (should be delete[])
    delete mem;
}

/*
================
MicFactoryPS2Logitech::MicFactoryPS2Logitech

Starts the Logitech audio library, creates the two microphones and opens those that are plugged in
================
*/
MicFactoryPS2Logitech::MicFactoryPS2Logitech()
{
    zoePrintf("running lgAudInit\n");
    int result = lgAudInit(alloc_cb, free_cb);
    zoePrintf("Returned %d\n", result);
    ASSERT(268, result == LGAUD_SUCCESS);
    for (unsigned int i = 0; i < MAX_MICS; i++)
    {
        NewMicPS2Logitech *mic = new NewMicPS2Logitech(i);
        m_mics[i] = mic;
    }
    EnumerateConnections();
}

/*
================
MicFactoryPS2Logitech::Update

Re-enumerates Logitech USB microphones if devices changed, then updates each microphone
================
*/
void MicFactoryPS2Logitech::Update(float time)
{
    int enumNeeded;
    int res = lgAudEnumHint(&enumNeeded);
    if ((res & 0x80000000) == 0) // bit 31 clear: success
    {
        if (enumNeeded == 1) // 1: devices changed
        {
            ReleaseMicrophones();
            EnumerateConnections();
        }
    }
    for (unsigned int i = 0; i < MAX_MICS; i++)
    {
        NewMic *mic = m_mics[i];
        ASSERT(294, mic);
        mic->Update(time);
    }
}

/*
================
MicFactoryPS2Logitech::GetMic

Returns the microphone instance for the given index
================
*/
NewMic &MicFactoryPS2Logitech::GetMic(unsigned int id) const
{
    ASSERT(303, id < MAX_MICS);
    NewMic *mic = m_mics[id];
    ASSERT(305, mic);
    return *mic;
}

/*
================
MicFactoryPS2Logitech::EnumerateConnections

Enumerates connected Logitech USB microphones, opens them for recording, sets initial volume, and starts capture
================
*/
void MicFactoryPS2Logitech::EnumerateConnections()
{
    unsigned int result;
    int id = 0;
    lgAudDeviceDesc desc;
    bool gotPrevious = true;
    bool connected = true;
    int enRes = -1;
    for (unsigned int id = 0; id < MAX_MICS; id++)
    {
        NewMicPS2Logitech *mic = dynamic_cast<NewMicPS2Logitech *>(m_mics[id]);
        ASSERT(324, mic);
        if (gotPrevious)
        {
            enRes = lgAudEnumerate(id, &desc);
        }
        if (enRes == LGAUD_SUCCESS)
        {
            lgAudOpenParam params;
            FillParams(params);
            result = lgAudOpen(mic->m_id, &params, &mic->m_device);
            zoePrintf("Open result is %x, device is %x\n", result, mic->m_device);
            ASSERT(335, result == LGAUD_SUCCESS);
            unsigned char vol = 30;
            result = lgAudSetRecordingVolume(mic->m_device, 0, vol);
            zoePrintf("Set Vol device %x is %x\n", mic->m_device, result);
            ASSERT(340, result == LGAUD_SUCCESS);
            result = lgAudStartRecording(mic->m_device);
            ASSERT(343, result == LGAUD_SUCCESS);
        }
        else
        {
            mic->m_device = -1;
            gotPrevious = false;
        }
    }
}

/*
================
MicFactoryPS2Logitech::ReleaseMicrophones

Stops recording and closes the USB device handle for each connected microphone
================
*/
void MicFactoryPS2Logitech::ReleaseMicrophones()
{
    for (unsigned int id = 0; id < MAX_MICS; id++)
    {
        NewMicPS2Logitech *mic = dynamic_cast<NewMicPS2Logitech *>(m_mics[id]);
        ASSERT(359, mic);
        if (mic->IsConnected())
        {
            lgAudStopRecording(mic->m_device);
            lgAudClose(mic->m_device);
        }
    }
}
}
