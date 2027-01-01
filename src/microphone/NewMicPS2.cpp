// NewMicPS2.cpp -- PS2 microphone factory selecting between Logitech and SingStar USB microphones

#include "game.h"

namespace Audio
{
static MicFactoryPS2 *g_fac = NULL;

/*
================
MicFactoryPS2::MicFactoryPS2

Creates the Logitech and SingStar microphone factories and selects Logitech as the default
================
*/
MicFactoryPS2::MicFactoryPS2()
    : m_child(NULL)
{
    m_logitech = new MicFactoryPS2Logitech;
    m_singstar = new MicFactoryPS2SingStar;
    m_child = m_logitech;
}

/*
================
MicFactoryPS2::CheckConnection

Polls both factories until a SingStar dongle or Logitech microphone is
detected, preferring SingStar, and selects that factory. Returns true once a
microphone is found, latching the choice so later calls return true immediately.
================
*/
bool MicFactoryPS2::CheckConnection()
{
    static bool micConnected = false;
    if (micConnected)
    {
        return true;
    }
    else
    {
        m_singstar->Update(0.0f);
        m_logitech->Update(0.0f);
        if (m_singstar->IsDongleConnected())
        {
            m_child = m_singstar;
            micConnected = true;
        }
        else
        {
            for (unsigned int num = 0; num < m_logitech->GetNum(); num++)
            {
                if (m_logitech->GetMic(num).IsConnected())
                {
                    m_child = m_logitech;
                    micConnected = true;
                    break;
                }
            }
        }
        return micConnected;
    }
}

/*
================
MicFactoryPS2::Update

Forwards the update to the active microphone factory
================
*/
void MicFactoryPS2::Update(float dt)
{
    if (m_child != NULL)
    {
        m_child->Update(dt);
    }
}

/*
================
MicFactoryPS2::GetNum

Returns the number of microphones provided by the active factory, or 0 if none is active
================
*/
unsigned int MicFactoryPS2::GetNum() const
{
    unsigned int num = 0;
    if (m_child != NULL)
    {
        num = m_child->GetNum();
    }
    return num;
}

/*
================
MicFactoryPS2::GetMic

Returns microphone i from the active factory; asserts that a child factory is set
================
*/
NewMic &MicFactoryPS2::GetMic(unsigned int i) const
{
    ASSERT(71, m_child);
    NewMic &mic = m_child->GetMic(i);
    return mic;
}

/*
================
InitNewMicFactory
================
*/
void InitNewMicFactory()
{
    g_fac = new MicFactoryPS2;
}

/*
================
GetNewMicFactory

Returns the global PS2 microphone factory; InitNewMicFactory must have been called first
================
*/
NewMicFactory &GetNewMicFactory()
{
    ASSERT(87, g_fac);
    return *g_fac;
}
}
