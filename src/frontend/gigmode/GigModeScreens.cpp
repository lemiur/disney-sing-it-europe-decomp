// GigModeScreens.cpp -- creates and stores the action, game and score-tracking screens for Gig Mode setlists

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
/*
================
GigModeScreens::GigModeScreens

Creates and registers the setup action, game and score-tracking screens for each song slot in a Gig Mode setlist.
Links each setup screen to its game screen, each game screen to its score tracker, and pause-quit to the main menu.
================
*/
GigModeScreens::GigModeScreens()
{
    char buf[32];
    for (unsigned int i = 0; i < SetList::MAX_SONGS; ++i)
    {
        sprintf(buf, "GigModeSetupGame%d", i);
        m_actions[i] = new PerformActionScreen(buf, NULL);
        g_FE->GetScreenManager()->AddScreen(m_actions[i]);

        sprintf(buf, "GigModePlayGame%d", i);
        m_gameScreens[i] = new SingItGameScreen(buf);
        g_FE->GetScreenManager()->AddScreen(m_gameScreens[i]);

        m_actions[i]->SetNextScreen(buf);

        sprintf(buf, "GigModeScoreTracker%d", i);
        TrackHighScoresAction *trackHighScores = new TrackHighScoresAction();
        m_highScoreTrackers[i] = new PerformActionScreen(buf, trackHighScores);
        g_FE->GetScreenManager()->AddScreen(m_highScoreTrackers[i]);

        m_gameScreens[i]->SetSuccessScreen(buf);
        m_gameScreens[i]->SetFailureScreen(buf);
        m_gameScreens[i]->SetPauseQuitScreen("MainMenu");
    }
}

/*
================
GigModeScreens::~GigModeScreens

Leaves the registered screens in place
================
*/
GigModeScreens::~GigModeScreens()
{
}

/*
================
GigModeScreens::GetActionScreen

Returns the setup action screen for the given song slot in the Gig Mode setlist
================
*/
PerformActionScreen *GigModeScreens::GetActionScreen(const unsigned int idx)
{
    ASSERT(47, idx < SetList::MAX_SONGS);
    return m_actions[idx];
}

/*
================
GigModeScreens::GetGameScreen

Returns the gameplay screen for the given song slot in the Gig Mode setlist
================
*/
SingItGameScreen *GigModeScreens::GetGameScreen(const unsigned int idx)
{
    ASSERT(54, idx < SetList::MAX_SONGS);
    return m_gameScreens[idx];
}

/*
================
GigModeScreens::GetScoreTracker

Returns the score-tracking action screen for the given song slot in the Gig Mode setlist
================
*/
PerformActionScreen *GigModeScreens::GetScoreTracker(const unsigned int idx)
{
    ASSERT(61, idx < SetList::MAX_SONGS);
    return m_highScoreTrackers[idx];
}
}
