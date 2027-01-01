// ScreenManager.h -- inline methods of ScreenManager, which holds the frontend screens and switches between them

#include "game.h"

namespace Frontend
{
/*
================
ScreenManager::GetActiveScreen
================
*/
inline Screen *ScreenManager::GetActiveScreen() const
{
    return m_activeScreen;
}
}
