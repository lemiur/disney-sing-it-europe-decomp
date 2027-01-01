// frontendInit.cpp -- startup of the front end: content packs, shared skin and controller

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
Data::ContentPack *g_contentPack = NULL;

/*
================
Init

Loads the content packs and starts the front end with its shared skin behind the loading screen.
Sets the first player's controller and enables the disconnected-controller screen.
================
*/
void Init()
{
    zoePrintf("Frontend Init begin\n");

    g_contentPack = new Data::ContentPack;
    Data::LoadAllContentPacks(*g_contentPack);

    LoadingScreen::GetInstance()->Enable();

    g_FE = new Frontend;
    g_FE->Init();

    g_FE->SetController(0, zoePad::PadManager::GetPad(-1));

    g_FE->LoadSharedSkin();

    LoadingScreen::GetInstance()->Disable();

    g_FE->EnablePadRemovedScreen(true);

    zoePrintf("Frontend Init done\n");
}
}

