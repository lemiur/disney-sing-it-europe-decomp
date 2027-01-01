// AutoSave.cpp -- autosaving to the memory card

#include "game.h"
#include "zoeMath.h"

namespace AutoSave
{
void MemCardCallback(void *pParam, zoeMC::eMCError error, int data);

/*
================
Save

Starts an autosave to the memory card
================
*/
void Save()
{
    MemCard::Save(MemCardCallback, NULL);
}

/*
================
MemCardCallback

Resets to the menu when the memory card reports an exit request
================
*/
void MemCardCallback(void *pParam, zoeMC::eMCError error, int data)
{
    if (error == zoeMC::kMCError_ExitApp)
    {
        SING_Reset(SING_RESET_MENU);
    }
}
}

