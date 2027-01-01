// Singleton.h -- static singleton template: single lazy instance per type, with no-op deletion

#include "game.h"

/*
================
StaticSingleton<ZoeSound::ZoeSoundSystem>::operator delete

Does nothing because the singleton lives in static storage
================
*/
inline void StaticSingleton<ZoeSound::ZoeSoundSystem>::operator delete(void *)
{
}

/*
================
StaticSingleton<Audio::SoundInterface>::Instance

Returns the single Audio::SoundInterface instance, creating it on first use
================
*/
inline Audio::SoundInterface &StaticSingleton<Audio::SoundInterface>::Instance()
{
    static Audio::SoundInterface t;
    return t;
}

/*
================
StaticSingleton<ZoeSound::ZoeSoundSystem>::Instance

Returns the single ZoeSound::ZoeSoundSystem instance, creating it on first use
================
*/
inline ZoeSound::ZoeSoundSystem &StaticSingleton<ZoeSound::ZoeSoundSystem>::Instance()
{
    static ZoeSound::ZoeSoundSystem t;
    return t;
}

/*
================
StaticSingleton<MidiInfo>::Instance

Returns the single MidiInfo instance, creating it on first use
================
*/
inline MidiInfo &StaticSingleton<MidiInfo>::Instance()
{
    static MidiInfo t;
    return t;
}

/*
================
StaticSingleton<Fourier>::Instance

Returns the single Fourier instance, creating it on first use
================
*/
inline Fourier &StaticSingleton<Fourier>::Instance()
{
    static Fourier t;
    return t;
}

/*
================
StaticSingleton<Fourier>::operator delete

Does nothing because the singleton lives in static storage
================
*/
inline void StaticSingleton<Fourier>::operator delete(void *)
{
}

/*
================
StaticSingleton<MidiInfo>::operator delete

Does nothing because the singleton lives in static storage
================
*/
inline void StaticSingleton<MidiInfo>::operator delete(void *)
{
}

/*
================
StaticSingleton<ZoeSound::ZoeSoundSystem>::StaticSingleton
================
*/
inline StaticSingleton<ZoeSound::ZoeSoundSystem>::StaticSingleton()
{
}

/*
================
StaticSingleton<Audio::SoundInterface>::StaticSingleton
================
*/
inline StaticSingleton<Audio::SoundInterface>::StaticSingleton()
{
}

/*
================
StaticSingleton<Fourier>::StaticSingleton
================
*/
inline StaticSingleton<Fourier>::StaticSingleton()
{
}

/*
================
StaticSingleton<MidiInfo>::StaticSingleton
================
*/
inline StaticSingleton<MidiInfo>::StaticSingleton()
{
}

/*
================
StaticSingleton<ZoeSound::ZoeSoundSystem>::~StaticSingleton
================
*/
inline StaticSingleton<ZoeSound::ZoeSoundSystem>::~StaticSingleton()
{
}

/*
================
StaticSingleton<Audio::SoundInterface>::~StaticSingleton
================
*/
inline StaticSingleton<Audio::SoundInterface>::~StaticSingleton()
{
}

/*
================
StaticSingleton<Fourier>::~StaticSingleton
================
*/
inline StaticSingleton<Fourier>::~StaticSingleton()
{
}

/*
================
StaticSingleton<MidiInfo>::~StaticSingleton
================
*/
inline StaticSingleton<MidiInfo>::~StaticSingleton()
{
}
