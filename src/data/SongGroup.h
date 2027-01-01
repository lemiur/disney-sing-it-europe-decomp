// SongGroup.h -- a named group of songs with its identifier and song list

#include "game.h"

namespace Data
{
/*
================
SongGroup::SongGroup

Starts an empty song group with the given identifier and name
================
*/
inline SongGroup::SongGroup(const std::string &id, const std::string &name)
    : m_id(id), m_name(name)
{
}

/*
================
SongGroup::GetID
================
*/
inline const std::string &SongGroup::GetID() const
{
    return m_id;
}
}
