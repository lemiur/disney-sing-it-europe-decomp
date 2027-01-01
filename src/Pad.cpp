// Pad.cpp -- updates and shuts down the game's controllers

#include "game.h"

/*
================
UpdatePads

Passes the previous frame duration to the controller manager
================
*/
void UpdatePads()
{
    zoePad::PadManager::Update(GetPrevFrameTime());
}

/*
================
DestroyPads
================
*/
void DestroyPads()
{
    zoePad::PadManager::Destroy();
}

