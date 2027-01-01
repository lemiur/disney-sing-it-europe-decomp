// TrackHighScoresAction.cpp -- tracks both players' scores across songs and computes their running averages

#include "game.h"
#include "zoeMath.h"

std::vector<Score> TrackHighScoresAction::m_scores1;
std::vector<Score> TrackHighScoresAction::m_scores2;

/*
================
TrackHighScoresAction::TrackHighScoresAction
================
*/
TrackHighScoresAction::TrackHighScoresAction()
{
}

/*
================
TrackHighScoresAction::~TrackHighScoresAction
================
*/
TrackHighScoresAction::~TrackHighScoresAction()
{
}

/*
================
TrackHighScoresAction::Perform

Appends both players' latest scores from GameIO to the tracked lists and sets each output score's total to that player's running average
================
*/
void TrackHighScoresAction::Perform()
{
    GameIO *g_io = Frontend::g_FE->GetGameIO();
    m_scores1.push_back(g_io->m_out.m_scoreOne);
    g_io->m_out.m_scoreOne.SetTotal(GetCurrentAverage(0));
    m_scores2.push_back(g_io->m_out.m_scoreTwo);
    g_io->m_out.m_scoreTwo.SetTotal(GetCurrentAverage(1));
}

/*
================
TrackHighScoresAction::ClearHighScores

Clears the tracked score lists for both players
================
*/
void TrackHighScoresAction::ClearHighScores()
{
    m_scores1.clear();
    m_scores2.clear();
}

/*
================
TrackHighScoresAction::GetTrackedScoresCount

Returns how many scores are currently tracked for player 1 (playerIdx 0) or player 2 (nonzero)
================
*/
const unsigned int TrackHighScoresAction::GetTrackedScoresCount(const unsigned int playerIdx)
{
    std::vector<Score> &scoresVec = (playerIdx == 0) ? m_scores1 : m_scores2;
    return scoresVec.size();
}

/*
================
TrackHighScoresAction::GetTrackedScore

Returns a copy of the tracked score at scoreIdx for player 1 (playerIdx 0) or player 2 (nonzero)
================
*/
const Score TrackHighScoresAction::GetTrackedScore(const unsigned int playerIdx, const unsigned int scoreIdx)
{
    std::vector<Score> &scoresVec = (playerIdx == 0) ? m_scores1 : m_scores2;
    return scoresVec[scoreIdx];
}

/*
================
TrackHighScoresAction::GetCurrentAverage

Returns the average of the tracked score totals for player 1 (playerIdx 0) or player 2 (nonzero). Expects at least one tracked score for that player.
================
*/
const float TrackHighScoresAction::GetCurrentAverage(const unsigned int playerIdx)
{
    std::vector<Score> &scoresVec = (playerIdx == 0) ? m_scores1 : m_scores2;
    float total = 0.0f;
    for (unsigned int i = 0; i < scoresVec.size(); i++)
    {
        total += scoresVec[i].GetTotal();
    }
    return total / scoresVec.size();
}
