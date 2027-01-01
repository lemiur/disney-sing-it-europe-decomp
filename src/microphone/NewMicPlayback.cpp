// NewMicPlayback.cpp -- microphone wrapper that plays mic audio back and adjusts its volume

#include "game.h"
#include "zoeMath.h"

namespace Audio
{
/*
================
NewMicPlayback::NewMicPlayback

Wraps a microphone for playback, defaulting to 48000 Hz, zero volume and playback off
================
*/
NewMicPlayback::NewMicPlayback(NewMic *pMic, unsigned int micId)
    : m_pMic(pMic), m_sampleRate(48000), m_micId(micId), m_volume(0.0f), m_playbackHandle(-1), m_isPlayingBack(false), m_playback(false)
{
    ASSERT(22, m_pMic);
}

/*
================
NewMicPlayback::~NewMicPlayback

Stops microphone playback immediately if it is still active
================
*/
NewMicPlayback::~NewMicPlayback()
{
    if (m_isPlayingBack)
    {
        ASSERT(29, m_pMic->GetPlayback());
        StaticSingleton<SoundInterface>::Instance().StopMicPlayback(m_playbackHandle, m_micId, ZoeSound::SoundStopImmediate);
    }
}

/*
================
NewMicPlayback::Update

Updates the microphone playback volume from controller input
================
*/
void NewMicPlayback::Update(float time)
{
    UpdateMicVolume(time);
}

/*
================
NewMicPlayback::UpdateMicVolume

Adjusts microphone playback volume in 0.1 steps from controller 0's shoulder buttons (L1/L2 for mic 0, R1/R2 for mic 1).
Applies any change and stores the 0-10 level in the active profile.
================
*/
void NewMicPlayback::UpdateMicVolume(float time)
{
    if (!m_isPlayingBack)
    {
        return;
    }
    ASSERT(44, Frontend::g_FE);
    zoePad::Pad *pad = Frontend::g_FE->GetController(0);
    if (pad == NULL)
    {
        return;
    }
    static const float volume_step = 0.1f;
    ASSERT(53, m_micId == 0 || m_micId == 1);
    zoePad::Pad::ButtonId more_volume_button = m_micId == 0 ? zoePad::Pad::kLShoulder1 : zoePad::Pad::kRShoulder1;
    zoePad::Pad::ButtonId less_volume_button = m_micId == 0 ? zoePad::Pad::kLShoulder2 : zoePad::Pad::kRShoulder2;
    float new_volume = m_volume;
    if (pad->IsPressed(more_volume_button, 0) && m_volume < 1.0f)
    {
        new_volume += volume_step;
        if (new_volume > 1.0f)
        {
            new_volume = 1.0f;
        }
    }
    if (pad->IsPressed(less_volume_button, 0) && m_volume > 0.0f)
    {
        new_volume -= volume_step;
        if (new_volume < 0.0f)
        {
            new_volume = 0.0f;
        }
    }
    if (new_volume != m_volume)
    {
        SetVolume(new_volume);
        if (Profile_Space::getProfile() != NULL)
        {
            int integer_volume = (int) (m_volume * 10.0f);
            if (m_micId == 0)
            {
                Profile_Space::getProfile()->SetMicrophone01Volume(integer_volume);
            }
            else
            {
                Profile_Space::getProfile()->SetMicrophone02Volume(integer_volume);
            }
        }
        zoePrintf("Mic %d volume: %0.3f\n", m_micId, m_volume);
    }
}

/*
================
NewMicPlayback::SetPlayback

Starts or stops mono playback of the microphone through the sound system.
Resets playback state to off if starting playback fails.
================
*/
void NewMicPlayback::SetPlayback(bool playback)
{
    m_playback = playback;
    if (m_playback)
    {
        if (!m_isPlayingBack)
        {
            if (m_playbackHandle == -1)
            {
                unsigned int soundUpdateRate = StaticSingleton<SoundInterface>::Instance().GetSoundUpdateRate();
                ASSERT(99, soundUpdateRate);
                m_sampleRate = m_pMic->GetSampleRate();
                m_playbackHandle = StaticSingleton<SoundInterface>::Instance().StartMicPlayback(m_sampleRate, 1, m_micId);
                if (m_playbackHandle == -1)
                {
                    StaticSingleton<SoundInterface>::Instance().StopMicPlayback(m_playbackHandle, m_micId, ZoeSound::SoundStopImmediate);
                    m_playback = false;
                    m_isPlayingBack = false;
                }
                else
                {
                    zoePrintf("Starting mic playback for %d\n", m_micId);
                    m_isPlayingBack = true;
                }
            }
        }
    }
    else if (m_isPlayingBack)
    {
        StaticSingleton<SoundInterface>::Instance().StopMicPlayback(m_playbackHandle, m_micId, ZoeSound::SoundStopImmediate);
        m_playbackHandle = -1;
        m_isPlayingBack = false;
    }
}

/*
================
NewMicPlayback::NumValues

Returns the number of audio samples currently available from the wrapped microphone
================
*/
unsigned int NewMicPlayback::NumValues() const
{
    ASSERT(130, m_pMic);
    return m_pMic->NumValues();
}

/*
================
NewMicPlayback::GetValues

Returns the buffer of audio samples from the wrapped microphone
================
*/
const float *NewMicPlayback::GetValues() const
{
    ASSERT(136, m_pMic);
    return m_pMic->GetValues();
}

/*
================
NewMicPlayback::IsConnected

Reports whether the wrapped microphone is connected
================
*/
bool NewMicPlayback::IsConnected() const
{
    ASSERT(142, m_pMic);
    return m_pMic->IsConnected();
}

/*
================
NewMicPlayback::TryConnect

Asks the wrapped microphone to attempt a connection
================
*/
void NewMicPlayback::TryConnect()
{
    ASSERT(148, m_pMic);
    m_pMic->TryConnect();
}

/*
================
NewMicPlayback::SetVolume

Sets the microphone's playback volume (0 to 1) in the sound system and records it
================
*/
void NewMicPlayback::SetVolume(float volume)
{
    StaticSingleton<SoundInterface>::Instance().SetMicVolume(m_playbackHandle, m_micId, volume);
    m_volume = volume;
}
}
