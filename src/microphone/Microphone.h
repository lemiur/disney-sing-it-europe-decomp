// Microphone.h -- inline accessors of a microphone: recording volume, connection state and ID

#include "game.h"

namespace zoeMicrophone
{
/*
================
Microphone::GetRecordingVolume
================
*/
inline int Microphone::GetRecordingVolume() const
{
    return m_recordingVolume;
}

/*
================
Microphone::IsConnected
================
*/
inline bool Microphone::IsConnected() const
{
    return m_connected;
}

/*
================
Microphone::ID
================
*/
inline int Microphone::ID() const
{
    return m_id;
}
}
