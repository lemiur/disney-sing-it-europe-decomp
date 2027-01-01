// PlayerDataManager.h -- access to the current player's Academy warm-up and lesson data

#include "game.h"

namespace Academy
{
/*
================
PlayerDataManager::GetCurrPlayerData
================
*/
inline PlayerData *PlayerDataManager::GetCurrPlayerData() const
{
    return m_Data;
}
}
