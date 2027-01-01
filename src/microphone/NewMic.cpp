// NewMic.cpp -- microphone and factory bases, and an AudioSource adaptor for a microphone

#include "game.h"

namespace Audio
{
/*
================
NewMic::NewMic
================
*/
NewMic::NewMic()
{
}

/*
================
NewMic::~NewMic

Triggers an assertion because microphone objects must not be deleted
================
*/
NewMic::~NewMic()
{
    const bool new_mics_cannot_be_deleted = false;
    ASSERT(18, new_mics_cannot_be_deleted);
}

/*
================
MicAdaptor::MicAdaptor

Wraps an existing microphone pointer as an AudioSource; the pointer must not be NULL
================
*/
MicAdaptor::MicAdaptor(NewMic *mic)
    : m_mic(mic), m_micIndex(-1)
{
    ASSERT(29, m_mic);
}

/*
================
MicAdaptor::MicAdaptor

Wraps one of the two factory microphones by index (0 or 1) as an AudioSource
================
*/
MicAdaptor::MicAdaptor(unsigned int micIndex)
    : m_mic(NULL), m_micIndex(micIndex)
{
    ASSERT(36, m_micIndex >= 0 && m_micIndex < 2);
}

/*
================
MicAdaptor::~MicAdaptor
================
*/
MicAdaptor::~MicAdaptor()
{
}

/*
================
MicAdaptor::Update

Does nothing; the microphone itself is updated elsewhere
================
*/
void MicAdaptor::Update(float time)
{
}

/*
================
MicAdaptor::NumValues

Returns the number of audio samples currently available from the adapted microphone, or 0 if disconnected
================
*/
unsigned int MicAdaptor::NumValues() const
{
    unsigned int num = 0;
    if (m_micIndex == -1)
    {
        if (m_mic != NULL)
        {
            num = m_mic->NumValues();
        }
        else
        {
            zoePrintf("NumValues on disconnected MicAdaptor\n");
        }
    }
    else
    {
        ASSERT(59, m_mic == NULL);
        NewMicFactory &fac = GetNewMicFactory();
        NewMic &mic = fac.GetMic(m_micIndex);
        num = mic.NumValues();
    }
    return num;
}

/*
================
MicAdaptor::GetValues

Returns a pointer to the adapted microphone's current sample buffer, or NULL if disconnected
================
*/
const float *MicAdaptor::GetValues() const
{
    const float *f = NULL;
    if (m_micIndex == -1)
    {
        if (m_mic != NULL)
        {
            f = m_mic->GetValues();
        }
        else
        {
            zoePrintf("GetValues on disconnected MicAdaptor\n");
        }
    }
    else
    {
        ASSERT(78, m_mic == NULL);
        NewMicFactory &fac = GetNewMicFactory();
        NewMic &mic = fac.GetMic(m_micIndex);
        f = mic.GetValues();
    }
    return f;
}

/*
================
NewMicFactory::NewMicFactory
================
*/
NewMicFactory::NewMicFactory()
{
}

/*
================
NewMicFactory::~NewMicFactory

Triggers an assertion because the microphone factory must not be deleted
================
*/
NewMicFactory::~NewMicFactory()
{
    const bool mic_factory_cannot_be_deleted = false;
    ASSERT(93, mic_factory_cannot_be_deleted);
}
}
