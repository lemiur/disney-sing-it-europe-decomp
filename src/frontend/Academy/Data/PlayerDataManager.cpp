// PlayerDataManager.cpp -- Academy player data manager base class and singleton accessor

#include "game.h"

namespace Academy
{
/*
================
GetPlayerDataManager

Returns the single Academy player data manager for the platform, creating it on first use
================
*/
PlayerDataManager *GetPlayerDataManager()
{
    static PlayerDataManagerPS2 dManager;
    return &dManager;
}

/*
================
PlayerDataManager::PlayerDataManager

Allocates the Academy player data record owned by the manager
================
*/
PlayerDataManager::PlayerDataManager()
{
    m_Data = new PlayerData;
}

/*
================
PlayerDataManager::~PlayerDataManager

Frees the owned Academy player data record
================
*/
PlayerDataManager::~PlayerDataManager()
{
    delete m_Data;
}
}
