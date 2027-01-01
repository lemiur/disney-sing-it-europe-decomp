// Song.h -- a song's identity, media, artist, pitch lenience and part data

#include "game.h"

namespace Data
{
/*
================
Song::Song

Stores the song's ID, name, media, artist and pitch lenience. The three part slots are left uninitialised until SetSongPartData fills them.
================
*/
inline Song::Song(const std::string &id, const std::string &name, AudioVisual *av, Artist *artist, float lenience)
    : m_id(id), m_name(name), m_av(av), m_artist(artist), m_lenience(lenience)
{
}

/*
================
Song::GetID
================
*/
inline std::string Song::GetID() const
{
    return m_id;
}

/*
================
Song::GetName
================
*/
inline std::string Song::GetName() const
{
    return m_name;
}

/*
================
Song::GetAV
================
*/
inline AudioVisual *Song::GetAV() const
{
    return m_av;
}

/*
================
Song::GetArtist
================
*/
inline Artist *Song::GetArtist() const
{
    return m_artist;
}

/*
================
Song::SetSongPartData

Stores the song data for the given part slot (0 to 2)
================
*/
inline void Song::SetSongPartData(int part, SongData *data)
{
    m_data[part] = data;
}

/*
================
Song::GetSongPartData

Returns the song data for the given part slot (0 to 2)
================
*/
inline SongData *Song::GetSongPartData(int part)
{
    return m_data[part];
}

/*
================
SongIsAcademy

Returns true if the song is an Academy track, identified by a numeric ID of 1000 or above
================
*/
static inline bool SongIsAcademy(const Song &s)
{
    int i = atoi(s.GetID().c_str());
    bool academy = i >= 1000;
    return academy;
}
}

