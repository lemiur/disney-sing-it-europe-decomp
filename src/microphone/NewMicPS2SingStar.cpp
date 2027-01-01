// NewMicPS2SingStar.cpp -- PS2 SingStar USB microphone input, connection lifecycle and factory

#include "game.h"

namespace Audio
{
unsigned int gSingStarMemIndex = 0;
static const unsigned int SAMPLE_RATE = 22050;
static const unsigned int BYTES_PER_SAMPLE = 2;
static const int VOLUME = 70;
}

namespace Audio
{
static int SamePriorityAsCurrentThread();
static void RunOtherThread();

/*
================
SingStarMem::SingStarMem

Allocates the three aligned buffers reserved for SingStar USB microphone memory and marks them unused
================
*/
SingStarMem::SingStarMem()
{
    m_buffer[0] = memalign(128, SAMPLE_RATE);
    ASSERT(46, m_buffer[0]);
    m_buffer[1] = memalign(64, 2048);
    // BUG: asserts m_buffer[0] again instead of m_buffer[1], so an allocation failure for m_buffer[1] goes uncaught
    ASSERT(49, m_buffer[0]);
    m_buffer[2] = memalign(64, 2048);
    // BUG: asserts m_buffer[0] again instead of m_buffer[2], so an allocation failure for m_buffer[2] goes uncaught
    ASSERT(51, m_buffer[0]);
    for (int i = 0; i < 3; i++)
    {
        m_bufferInUse[i] = false;
    }
}

/*
================
NewMicPS2SingStar::NewMicPS2SingStar

Creates a PS2 SingStar microphone wrapper for the given slot with one-second sample buffers and a playback helper
================
*/
NewMicPS2SingStar::NewMicPS2SingStar(unsigned int id)
    : m_id(id), m_capacity(SAMPLE_RATE), m_shorts(new short[m_capacity]), m_floats(new float[m_capacity]), m_state(CLOSED), m_num(0)
{
    zoePrintf("NewMicPS2SingStar (%d)\n", id);
    m_pPlayback = new NewMicPlayback(this, id);
}

/*
================
NewMicPS2SingStar::~NewMicPS2SingStar

Releases the microphone sample buffers and the playback helper
================
*/
NewMicPS2SingStar::~NewMicPS2SingStar()
{
    // BUG: m_shorts and m_floats were allocated with new[], but are freed with scalar delete instead of delete[]
    delete m_shorts;
    m_shorts = NULL;
    delete m_floats;
    m_floats = NULL;
    delete m_pPlayback;
}

/*
================
NewMicPS2SingStar::Update

Pulls fresh audio samples from the microphone when it is connected and open
================
*/
void NewMicPS2SingStar::Update(float time)
{
    if (IsConnected())
    {
        UpdateConnected();
    }
}

/*
================
NewMicPS2SingStar::UpdateConnected

Reads all newly recorded 16-bit samples from the USB microphone up to buffer capacity and converts them to normalised floats
================
*/
void NewMicPS2SingStar::UpdateConnected()
{
    UsbMicrophone *mic = UsbMicrophone::GetMic(m_id);
    unsigned int start = mic->GetIndexBegin();
    start = std::max<unsigned int>(start, m_lastEnd);
    unsigned int end = mic->GetIndexEnd();
    unsigned int avail = end - start;
    unsigned int num = std::min<unsigned int>(avail, m_capacity);
    start = end - num;
    m_lastEnd = end;
    unsigned char *ptr = (unsigned char *) m_shorts;
    mic->GetData(start, num, ptr, 1);
    m_num = num;
    const float MAX_SHORT = 32767.0f;
    for (unsigned int i = 0; i < num; i++)
    {
        m_floats[i] = (float) m_shorts[i] / MAX_SHORT;
    }
}

/*
================
NewMicPS2SingStar::NumValues
================
*/
unsigned int NewMicPS2SingStar::NumValues() const
{
    return m_num;
}

/*
================
NewMicPS2SingStar::GetValues
================
*/
const float *NewMicPS2SingStar::GetValues() const
{
    return m_floats;
}

/*
================
NewMicPS2SingStar::GetSampleRate
================
*/
unsigned int NewMicPS2SingStar::GetSampleRate() const
{
    return SAMPLE_RATE;
}

/*
================
NewMicPS2SingStar::SetPlayback

Does nothing; playback is not toggled through this interface
================
*/
void NewMicPS2SingStar::SetPlayback(bool playback)
{
}

/*
================
NewMicPS2SingStar::GetPlayback

Always reports playback as enabled
================
*/
bool NewMicPS2SingStar::GetPlayback() const
{
    return true;
}

/*
================
NewMicPS2SingStar::SetVolume

Does nothing; microphone gain is fixed when the device opens
================
*/
void NewMicPS2SingStar::SetVolume(float volume)
{
}

/*
================
NewMicPS2SingStar::GetVolume

Always reports full volume
================
*/
float NewMicPS2SingStar::GetVolume() const
{
    return 1.0f;
}

/*
================
NewMicPS2SingStar::IsConnected

Returns true when the USB microphone for this slot is both plugged in and open
================
*/
bool NewMicPS2SingStar::IsConnected() const
{
    UsbMicrophone *mic = UsbMicrophone::GetMic(m_id);
    bool connected = mic->IsConnected();
    bool open = mic->IsOpen();
    bool ok = connected && open;
    return ok;
}

/*
================
NewMicPS2SingStar::TryConnect

Does nothing; connection is handled each frame by OpenOnConnection
================
*/
void NewMicPS2SingStar::TryConnect()
{
}

/*
================
SamePriorityAsCurrentThread

Returns the EE thread priority of the calling thread
================
*/
static int SamePriorityAsCurrentThread()
{
    ThreadParam tp;
    memset(&tp, 0, sizeof(ThreadParam));
    int us = GetThreadId();
    ReferThreadStatus(us, &tp);
    int prio = tp.currentPriority;
    return prio;
}

/*
================
NewMicPS2SingStar::ForceFeed

Overwrites the microphone sample buffer with caller-supplied float samples, used to inject audio without hardware input
================
*/
void NewMicPS2SingStar::ForceFeed(const float *f, unsigned int num)
{
    ASSERT(246, num <= m_capacity);
    m_num = num;
    memcpy(m_floats, f, num * sizeof(float));
}

/*
================
NewMicPS2SingStar::CloseOnDisconnection

Stops and closes an open microphone after it has been reported unplugged for five consecutive frames
================
*/
void NewMicPS2SingStar::CloseOnDisconnection()
{
    UsbMicrophone *mic = UsbMicrophone::GetMic(m_id);
    bool open = mic->IsOpen();
    bool connected = mic->IsConnected();
    if (open && !connected)
    {
        if (m_state != DISCONNECTED)
        {
            m_stateTimer = 0;
        }
        m_state = DISCONNECTED;
        m_stateTimer++;
        zoePrintf("Mic %d disconnected for %d frames\n", m_id, m_stateTimer);
        const unsigned int TRIGGER = 5;
        if (m_stateTimer >= TRIGGER)
        {
            zoePrintf("Closing mic %d.  open=%s conn=%s\n", m_id, open ? "true" : "false", connected ? "true" : "false");
            mic->StopSendingData();
            mic->Close();
            RunOtherThread();
            m_state = CLOSED;
        }
    }
}

/*
================
NewMicPS2SingStar::OpenOnConnection

Opens a newly plugged-in microphone after five consecutive connected frames, starts streaming and sets its default volume
================
*/
void NewMicPS2SingStar::OpenOnConnection()
{
    UsbMicrophone *mic = UsbMicrophone::GetMic(m_id);
    bool open = mic->IsOpen();
    bool connected = mic->IsConnected();
    if (connected && !open)
    {
        if (m_state != CONNECTED)
        {
            m_stateTimer = 0;
        }
        m_state = CONNECTED;
        m_stateTimer++;
        zoePrintf("Connected for %d frames\n", m_stateTimer);
        const unsigned int TRIGGER = 5;
        if (m_stateTimer >= TRIGGER)
        {
            int cap = 2940;
            zoePrintf("Opening mic id %d with capacity %d\n", m_id, cap);
            IOPReport();
            int prio = SamePriorityAsCurrentThread();
            ASSERT(301, ! mic->IsOpen ());
            mic->Open(cap, prio, true);
            mic->StartSendingData();
            mic->SetVolume(VOLUME);
            m_lastEnd = 0;
            zoePrintf("Mic %d opened\n", m_id);
            RunOtherThread();
            m_state = OPEN;
        }
    }
}

/*
================
sstar_alloc

Heap allocator callback registered with the SingStar USB microphone driver
================
*/
void *sstar_alloc(unsigned int size)
{
    void *mem = malloc(size);
    ASSERT(320, mem);
    return mem;
}

/*
================
sstar_align

Aligned heap allocator callback registered with the SingStar USB microphone driver
================
*/
void *sstar_align(unsigned int align, unsigned int size)
{
    void *mem = memalign(align, size);
    ASSERT(328, mem);
    return mem;
}

/*
================
sstar_free

Heap deallocator callback registered with the SingStar USB microphone driver
================
*/
void sstar_free(void *p)
{
    free(p);
}

/*
================
MicFactoryPS2SingStar::MicFactoryPS2SingStar

Initialises the SingStar USB microphone driver with heap callbacks and the default sample rate, then creates both microphone slots
================
*/
MicFactoryPS2SingStar::MicFactoryPS2SingStar()
{
    zoePrintf("MicFactoryPS2SingStar constructor\n");
    zoePrintf("InitSys\n");
    UsbMicrophone::InitSys(sstar_alloc, sstar_align, sstar_free);
    zoePrintf("SetDefaultSamplingRate\n");
    UsbMicrophone::SetDefaultSamplingRate(SAMPLE_RATE);
    zoePrintf("UpdateConnections\n");
    UsbMicrophone::UpdateConnections();
    for (unsigned int i = 0; i < NUM; i++)
    {
        NewMicPS2SingStar *mic = new NewMicPS2SingStar(i);
        mic->TryConnect();
        m_mics[i] = mic;
    }
}

/*
================
MicFactoryPS2SingStar::Update

Yields to peer threads, handles microphone disconnections and new connections, and updates audio input for both slots
================
*/
void MicFactoryPS2SingStar::Update(float dt)
{
    RunOtherThread();
    for (unsigned int i = 0; i < NUM; i++)
    {
        m_mics[i]->CloseOnDisconnection();
    }
    UsbMicrophone::UpdateConnections();
    for (unsigned int i = 0; i < NUM; i++)
    {
        m_mics[i]->OpenOnConnection();
    }
    for (unsigned int i = 0; i < NUM; i++)
    {
        m_mics[i]->Update(dt);
    }
}

/*
================
MicFactoryPS2SingStar::GetNum

Returns the number of SingStar microphone slots, which is always two
================
*/
unsigned int MicFactoryPS2SingStar::GetNum() const
{
    unsigned int u = NUM;
    return u;
}

/*
================
MicFactoryPS2SingStar::GetMic

Returns the microphone instance for the given slot index
================
*/
NewMic &MicFactoryPS2SingStar::GetMic(unsigned int u) const
{
    ASSERT(389, u < GetNum());
    NewMic *mic = m_mics[u];
    ASSERT(391, mic);
    return *mic;
}

/*
================
MicFactoryPS2SingStar::IsDongleConnected

Returns true when the SingStar USB microphone adapter is plugged in, tested via slot 0
================
*/
bool MicFactoryPS2SingStar::IsDongleConnected() const
{
    UsbMicrophone *mic = UsbMicrophone::GetMic(0);
    bool connected = mic != NULL && mic->IsConnected();
    return connected;
}

/*
================
RunOtherThread

Yields execution to other EE threads at the calling thread's priority
================
*/
static void RunOtherThread()
{
    int prio = SamePriorityAsCurrentThread();
    RotateThreadReadyQueue(prio);
}
}
