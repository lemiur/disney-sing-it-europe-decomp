// SongData.h -- metadata for a song: its identifier, display name and file name

#include "game.h"

namespace Data
{
/*
================
SongData::SongData

Stores a song's identifier, display name and file name
================
*/
inline SongData::SongData(const std::string &id, const std::string &name, const std::string &filename)
    : m_id(id), m_name(name), m_filename(filename)
{
}

/*
================
SongData::GetID
================
*/
inline std::string SongData::GetID() const
{
    return m_id;
}

/*
================
SongData::GetName
================
*/
inline std::string SongData::GetName() const
{
    return m_name;
}

/*
================
SongData::GetFilename
================
*/
inline std::string SongData::GetFilename() const
{
    return m_filename;
}
}
