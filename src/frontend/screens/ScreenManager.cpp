// ScreenManager.cpp -- holds the front-end screens and switches the active screen

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
/*
================
ScreenManager::ScreenManager

Starts with no screens registered and no active or pending screen
================
*/
ScreenManager::ScreenManager()
    : m_numScreens(0), m_activeScreen(NULL), m_gotoScreen(NULL)
{
}

/*
================
ScreenManager::~ScreenManager
================
*/
ScreenManager::~ScreenManager()
{
}

/*
================
ScreenManager::Init

Clears the screen table before screens are added
================
*/
void ScreenManager::Init()
{
    ClearScreens();
}

/*
================
ScreenManager::Destroy

Deletes the registered screens without clearing the active or pending pointers
================
*/
void ScreenManager::Destroy()
{
    RemoveAllScreens();
}

/*
================
ScreenManager::Update

Applies any pending screen switch, hiding the old screen and transitioning the new one on. Updates the active screen with the frame's elapsed time.
================
*/
void ScreenManager::Update(const float elapsed)
{
    if (m_activeScreen != m_gotoScreen)
    {
        if (m_activeScreen != NULL)
        {
            m_activeScreen->SetScreenState(Screen_Hidden);
        }
        m_activeScreen = m_gotoScreen;
        m_activeScreen->SetScreenState(Screen_TransitionOn);
    }
    if (m_activeScreen != NULL)
    {
        m_activeScreen->Update(elapsed);
    }
}

/*
================
ScreenManager::Draw

Draws the active screen if one is set
================
*/
void ScreenManager::Draw()
{
    if (m_activeScreen != NULL)
    {
        m_activeScreen->Draw();
    }
}

/*
================
ScreenManager::OnLostDevice

Notifies every registered screen that the graphics device was lost
================
*/
void ScreenManager::OnLostDevice()
{
    for (int num = 0; num < m_numScreens; num++)
    {
        m_screens[num]->OnLostDevice();
    }
}

/*
================
ScreenManager::OnRestoreDevice

Notifies every registered screen that the graphics device was restored
================
*/
void ScreenManager::OnRestoreDevice()
{
    for (int num = 0; num < m_numScreens; num++)
    {
        m_screens[num]->OnRestoreDevice();
    }
}

/*
================
ScreenManager::AddScreen

Registers a screen with the manager, which takes ownership of it
================
*/
void ScreenManager::AddScreen(Screen *screen)
{
    m_screens[m_numScreens] = screen;
    m_numScreens++;
    ASSERT(128, m_numScreens < MAX_NUM_SCREENS);
}

/*
================
ScreenManager::RemoveAllScreens

Deletes the registered screens and clears their slots and count. The active and pending pointers are unchanged.
================
*/
void ScreenManager::RemoveAllScreens()
{
    for (int num = 0; num < m_numScreens; num++)
    {
        delete m_screens[num];
        m_screens[num] = NULL;
    }
    ClearScreens();
}

/*
================
ScreenManager::GetScreen

Finds a registered screen by name; logs an error, asserts, and returns NULL if none matches
================
*/
Screen *ScreenManager::GetScreen(std::string name) const
{
    for (int num = 0; num < m_numScreens; num++)
    {
        std::string strName(m_screens[num]->GetName());
        if (strName == name)
        {
            return m_screens[num];
        }
    }
    zoePrintf("Screen \"%s\" not found!\n", name.c_str());
    ASSERT(167, false);
    return NULL;
}

/*
================
ScreenManager::TraceScreens

Prints the name of every registered screen to the debug output
================
*/
void ScreenManager::TraceScreens()
{
    zoePrintf("FRONTEND SCREENS:\n");
    for (int num = 0; num < m_numScreens; num++)
    {
        const char *strName = m_screens[num]->GetName().c_str();
        zoePrintf("\t%s", strName);
    }
}

/*
================
ScreenManager::GoToScreen

Looks up a screen by name and schedules a transition to it
================
*/
void ScreenManager::GoToScreen(std::string name)
{
    Screen *screen = GetScreen(name);
    ASSERT(195, screen);
    GoToScreen(screen);
}

/*
================
ScreenManager::GoToScreen

Schedules a transition to screen and records the current screen as its previous screen
================
*/
void ScreenManager::GoToScreen(Screen *screen)
{
    screen->SetPreviousScreen(m_activeScreen);
    m_gotoScreen = screen;
    m_gotoScreen->SetTransitionedToScreen();
}

/*
================
ScreenManager::GoToPreviousScreen

Schedules a transition back to the active screen's recorded previous screen
================
*/
void ScreenManager::GoToPreviousScreen()
{
    m_gotoScreen = m_activeScreen->GetPreviousScreen();
    m_gotoScreen->SetTransitionedBackToScreen();
}

/*
================
ScreenManager::LoadAssets

Loads the assets for every registered screen
================
*/
void ScreenManager::LoadAssets()
{
    for (int num = 0; num < m_numScreens; num++)
    {
        m_screens[num]->LoadAssets();
    }
}

/*
================
ScreenManager::RemoveAssets

Unloads the assets for every registered screen, logging each screen as it is unloaded
================
*/
void ScreenManager::RemoveAssets()
{
    for (int i = 0; i < m_numScreens; i++)
    {
        Screen *s = m_screens[i];
        zoePrintf("Unloading assets on screen %d of %d: (%p)\n", i, m_numScreens, s);
        zoePrintf("%s\n", s->GetName().c_str());
        s->UnloadAssets();
    }
}

/*
================
ScreenManager::FadeBackBufferToColour

Draws a blended full-screen quad in colour masked with alpha to fade the back buffer. Restores the previous drawing colour and blend mode afterwards.
================
*/
void ScreenManager::FadeBackBufferToColour(unsigned int alpha, unsigned int colour)
{
    unsigned int prevCol = zoeGlGetColor();
    unsigned int col = colour;
    col &= alpha;
    int prevBlendMode = zoeGetBlendmode();
    zoeSetBlendmode(1);
    zoeGlColor(col);
    zoeGlDrawQuadTL(0.0f, 0.0f, 0.0f, g_kGameWidth, g_kGameHeight);
    zoeSetBlendmode(prevBlendMode);
    zoeGlColor(prevCol);
}

/*
================
ScreenManager::ClearScreens

Clears every slot in the screen table and resets the screen count without deleting any screens
================
*/
void ScreenManager::ClearScreens()
{
    for (int num = 0; num < MAX_NUM_SCREENS; num++)
    {
        m_screens[num] = NULL;
    }
    m_numScreens = 0;
}
}
