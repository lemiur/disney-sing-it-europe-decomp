// Artist.h -- an artist in a content pack: identifier, name, and gender

#include "game.h"

namespace Data
{
/*
================
Artist::Artist

Creates an artist with its identifier, name, and gender
================
*/
inline Artist::Artist(const std::string &id, const std::string &name, const int gender)
    : m_id(id), m_name(name), m_gender(gender)
{
}

/*
================
Artist::GetID
================
*/
inline const std::string &Artist::GetID() const
{
    return m_id;
}

/*
================
Artist::GetName
================
*/
inline const std::string &Artist::GetName() const
{
    return m_name;
}
}
