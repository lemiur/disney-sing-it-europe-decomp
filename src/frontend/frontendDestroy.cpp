// frontendDestroy.cpp -- shuts down and frees the front end

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
/*
================
Destroy

Shuts down and frees the front end, leaving the global pointer null
================
*/
void Destroy()
{
    g_FE->Destroy();
    delete g_FE;
    g_FE = NULL;
    zoePrintf("Frontend shut down.\n");
}
}
