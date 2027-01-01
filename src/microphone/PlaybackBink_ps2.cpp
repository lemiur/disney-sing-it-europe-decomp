// PlaybackBink_ps2.cpp -- PS2 microphone playback mixed into Bink's RAD IOP sound output

#include "game.h"

namespace Audio
{
static unsigned int g_core = 1;
static float g_vol[2] = { 1.0f, 1.0f };
static float g_muteVol[2] = { -1.0f, -1.0f };
static const unsigned int CAP = 4096;
static const unsigned int NUM_PLAYBACKS = 2;
}

static RAD_IOP_SOUND_DATA *g_data;
static Audio::PlaybackBink *g_pb[2];

namespace Audio
{
static int BinkCallback(RAD_IOP_SOUND_DATA *data);
static void StoreInHoldingBuffers();

/*
================
PlaybackBink::PlaybackBink

Builds the resampling and auto-gain pipeline that feeds a microphone into Bink audio playback
================
*/
PlaybackBink::PlaybackBink(unsigned int micId)
    : m_micId(micId), m_capacity(CAP), m_index(0), m_failures(0), m_writes(0), m_consumed(0)
{
    NewMicFactory &factory = GetNewMicFactory();
    NewMic &mic = factory.GetMic(micId);
    AudioSource *source = new MicAdaptor(&mic);
    float factor = (float) mic.GetSampleRate() / 48000.0f;
    source = new PitchUpSource(*source, 16384, factor);
    m_source = new AutoGainSource(*source, 16384);
}

/*
================
PlaybackBink::~PlaybackBink
================
*/
PlaybackBink::~PlaybackBink()
{
    delete m_source;
}

/*
================
PlaybackBink::Update

Pulls one frame of microphone audio, scales it by the playback volume into 16-bit PCM, and appends it to the queue.
Resets the per-frame counters and pulls the write index back by one frame if the buffer grows past five frames.
================
*/
void PlaybackBink::Update()
{
    float dt = 0.016666666f;
    m_source->Update(dt);
    unsigned int avail = m_source->NumValues();
    unsigned int space = m_capacity - m_index;
    unsigned int copy = std::min<unsigned int>(avail, space);
    const float *source = m_source->GetValues();
    const float MAX_SHORT = 32767.0f;
    for (unsigned int i = 0; i < copy; i++)
    {
        float f = source[i];
        f = std::min<float>(f, 1.0f);
        f = std::max<float>(f, -1.0f);
        f *= MAX_SHORT;
        float vol = g_vol[m_micId];
        ASSERT(103, vol >= 0.0f);
        ASSERT(104, vol <= 1.0f);
        f *= vol;
        short s = (int) f;
        m_buf[m_index] = s;
        m_index++;
    }
    m_failures = 0;
    m_writes = 0;
    m_consumed = 0;
    const unsigned int ONE_SIXTHIETH_SAMPLES = 800;
    const unsigned int limit = 5 * ONE_SIXTHIETH_SAMPLES;
    if (m_index > limit)
    {
        unsigned int prev = m_index;
        m_index -= ONE_SIXTHIETH_SAMPLES;
    }
}

/*
================
PlaybackBink::Write

Mixes queued mono microphone samples into a stereo Bink PCM buffer in 256-sample left/right blocks, clamping to 16-bit signed range.
Shifts remaining samples to the front of the queue, or records a failure if not enough audio is buffered.
================
*/
void PlaybackBink::Write(void *p, unsigned int len)
{
    ASSERT(143, this);
    short *dest = (short *) p;
    unsigned int remain = len >> 1;
    unsigned int done = 0;
    ASSERT(147, remain % 512 == 0);
    bool able = m_index * 2 >= remain;
    if (!able)
    {
        m_failures++;
    }
    else
    {
        while (remain != 0)
        {
            for (int i = 0; i < 2; i++)
            {
                for (unsigned int j = 0; j < 256; j++)
                {
                    short s = m_buf[done + j];
                    int mix = dest[j];
                    mix += s;
                    if (mix > 32767)
                    {
                        mix = 32767;
                    }
                    if (mix < -32768)
                    {
                        mix = 32768; // BUG: missing minus sign (meant -32768); truncating to short still writes -32768
                    }
                    dest[j] = mix;
                    remain--;
                }
                dest += 256;
            }
            done += 256;
        }
        ASSERT(186, done <= m_index);
        unsigned int shuffle = m_index - done;
        m_index -= done;
        if (shuffle != 0)
        {
            memmove(m_buf, &m_buf[done], shuffle * 2);
        }
    }
    m_writes++;
    m_consumed += done;
}

/*
================
PlaybackBink::GetLoudness

Returns the current post-gain loudness of this microphone's playback pipeline
================
*/
float PlaybackBink::GetLoudness() const
{
    float f = m_source->GetPostGainLoudness();
    return f;
}

/*
================
BinkCallback

RAD IOP sound callback that clears the output buffer when overwrite is requested and mixes every active microphone playback stream into it.
Returns 1 to indicate that samples were written.
================
*/
static int BinkCallback(RAD_IOP_SOUND_DATA *data)
{
    ASSERT(208, data);
    void *addr = data->address;
    unsigned int len = data->length;
    ASSERT(211, len);
    if (data->overwrite != 0)
    {
        memset(addr, 0, len);
    }
    for (unsigned int i = 0; i < NUM_PLAYBACKS; i++)
    {
        PlaybackBink *pb = g_pb[i];
        if (pb != NULL)
        {
            pb->Write(addr, len);
        }
    }
    return 1;
}

/*
================
InitMicPlayback2

Creates playback streams for the given number of microphones and starts the RAD IOP sound callback that mixes them into Bink output
================
*/
void InitMicPlayback2(unsigned int num)
{
    for (unsigned int i = 0; i < num; i++)
    {
        ASSERT(229, ! g_pb[i]);
        g_pb[i] = new PlaybackBink(i);
    }
    ASSERT(233, !g_data);
    RAD_IOP_SOUND_DATA *data = new RAD_IOP_SOUND_DATA;
    memset(data, 0, sizeof(RAD_IOP_SOUND_DATA));
    data->which_sound_core = g_core;
    data->callback = (int (*)()) BinkCallback;
    int res = RAD_IOPRegisterSoundCallback(data);
    ASSERT(241, res != 0);
    res = RAD_IOPStartSound(data);
    ASSERT(243, res != 0);
    g_data = data;
}

/*
================
ShutdownMicPlayback2

Unregisters the RAD IOP sound callback and frees the callback descriptor and all active microphone playback streams
================
*/
void ShutdownMicPlayback2()
{
    ASSERT(251, g_data);
    RAD_IOP_SOUND_DATA *data = g_data;
    int res = RAD_IOPUnregisterSoundCallback(data);
    ASSERT(256, res != 0);
    delete data;
    g_data = data = NULL;
    for (unsigned int i = 0; i < NUM_PLAYBACKS; i++)
    {
        PlaybackBink *pb = g_pb[i];
        if (pb != NULL)
        {
            delete pb;
        }
        g_pb[i] = pb = NULL;
    }
}

/*
================
UpdateMicPlayback2

Updates every active microphone playback stream and copies fresh microphone samples into the holding buffers
================
*/
void UpdateMicPlayback2(float elapsed)
{
    for (unsigned int i = 0; i < NUM_PLAYBACKS; i++)
    {
        PlaybackBink *pb = g_pb[i];
        if (pb != NULL)
        {
            pb->Update();
        }
    }
    StoreInHoldingBuffers();
}

/*
================
StoreInHoldingBuffers

Pushes each connected microphone's latest audio samples into its holding buffer, or clears the buffer if disconnected
================
*/
static void StoreInHoldingBuffers()
{
    NewMicFactory &factory = GetNewMicFactory();
    for (unsigned int i = 0; i < NUM_PLAYBACKS; i++)
    {
        HoldingBuffer &buffer = GetHoldingBuffer(i);
        NewMic &mic = factory.GetMic(i);
        if (mic.IsConnected())
        {
            unsigned int num = mic.NumValues();
            const float *values = mic.GetValues();
            buffer.Push(values, num);
        }
        else
        {
            buffer.Clear();
        }
    }
}

/*
================
SetMicPlayback2Vol

Sets a microphone's playback volume, clamping it to the range 0 to 1
================
*/
void SetMicPlayback2Vol(unsigned int mic, float vol, bool)
{
    ASSERT(307, mic < NUM_PLAYBACKS);
    vol = std::min<float>(vol, 1.0f);
    vol = std::max<float>(vol, 0.0f);
    g_vol[mic] = vol;
}

/*
================
GetMicPlayback2Vol

Returns the playback volume (0 to 1) for the given microphone
================
*/
float GetMicPlayback2Vol(unsigned int mic)
{
    ASSERT(316, mic < NUM_PLAYBACKS);
    float f = g_vol[mic];
    return f;
}

/*
================
GetMicPlayback2Loudness

Returns the current post-gain loudness of the given microphone, or 0 if playback is not active
================
*/
float GetMicPlayback2Loudness(unsigned int num)
{
    ASSERT(324, num < NUM_PLAYBACKS);
    float loudness = 0.0f;
    PlaybackBink *pb = g_pb[num];
    if (pb != NULL)
    {
        loudness = pb->GetLoudness();
    }
    return loudness;
}

/*
================
MuteMics

Saves each microphone's current playback volume and sets its playback volume to zero
================
*/
void MuteMics()
{
    for (unsigned int i = 0; i < NUM_PLAYBACKS; i++)
    {
        ASSERT(337, g_muteVol[i] < 0);
        g_muteVol[i] = GetMicPlayback2Vol(i);
        SetMicPlayback2Vol(i, 0.0f, false);
    }
}

/*
================
UnMuteMics

Restores each microphone's playback volume saved by MuteMics and clears the saved values
================
*/
void UnMuteMics()
{
    for (unsigned int i = 0; i < NUM_PLAYBACKS; i++)
    {
        float vol = g_muteVol[i];
        ASSERT(349, vol >= 0.0f);
        SetMicPlayback2Vol(i, vol, false);
        g_muteVol[i] = -1.0f;
    }
}
}
