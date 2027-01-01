// PlayerDataManagerPS2.cpp -- PlayStation 2 stub implementation of the Academy player data manager

#include "game.h"

namespace Academy
{
/*
================
PlayerDataManagerPS2::PlayerDataManagerPS2
================
*/
PlayerDataManagerPS2::PlayerDataManagerPS2()
{
}

/*
================
PlayerDataManagerPS2::~PlayerDataManagerPS2
================
*/
PlayerDataManagerPS2::~PlayerDataManagerPS2()
{
}

/*
================
PlayerDataManagerPS2::SaveCurrPlayerData

Does not save player data on PlayStation 2; always returns false to indicate that nothing was saved
================
*/
bool PlayerDataManagerPS2::SaveCurrPlayerData()
{
    return false;
}

/*
================
PlayerDataManagerPS2::LoadCurrPlayerData

Does not load player data on PlayStation 2; always returns false to indicate that nothing was loaded
================
*/
bool PlayerDataManagerPS2::LoadCurrPlayerData()
{
    return false;
}
}
