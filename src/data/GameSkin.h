// GameSkin.h -- a game skin entry in a content pack, holding its identifier

#include "game.h"

namespace Data
{
/*
================
GameSkin::GameSkin

Creates a skin entry with the given identifier
================
*/
inline GameSkin::GameSkin(const std::string &id)
    : m_id(id)
{
}

/*
================
GameSkin::GetID
================
*/
inline const std::string &GameSkin::GetID() const
{
    return m_id;
}
}
