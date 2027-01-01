// ScoreKeeper.cpp -- tracks a player's score, multiplier chain, and page accuracy percentages during a song

#include "game.h"

/*
================
ScoreKeeper::ScoreKeeper

Initialises all score, multiplier-chain, and page-accuracy counters with the multiplier starting at 1x
================
*/
ScoreKeeper::ScoreKeeper()
    : m_scorePerSecond(0.0f),
      m_score(0.0f),
      m_bonus_score(0.0f),
      m_multiplier(1),
      m_number_of_pages_in_chain(0),
      m_pages_in_chain_for_2x(0),
      m_pages_in_chain_for_3x(0),
      m_pages_in_chain_for_4x(0),
      m_page_num(0),
      m_five_page_percentage(0.0f),
      m_num_scored_pages(0.0f)
{
    // BUG: stops at 3 instead of 4, leaving m_multiplier_Score[3] uninitialised
    for (int i = 0; i < 3; i++)
    {
        m_multiplier_Score[i] = 0.0f;
    }
    m_TotalPages = 0;
    m_AccumulatedPercentage = 0.0f;
}

/*
================
ScoreKeeper::~ScoreKeeper
================
*/
ScoreKeeper::~ScoreKeeper()
{
}

/*
================
ScoreKeeper::SetScorePerSecond
================
*/
void ScoreKeeper::SetScorePerSecond(const float score)
{
    m_scorePerSecond = score;
}

/*
================
ScoreKeeper::ScoreNote

Scores a sung note of the given duration at the current multiplier and adds it to that multiplier's total.
Points earned at 2x or higher accumulate in the bonus score; at 1x the main score is recomputed from all four multiplier totals.
================
*/
void ScoreKeeper::ScoreNote(const float duration)
{
    float subTotal = m_scorePerSecond * duration * m_multiplier;
    m_multiplier_Score[m_multiplier - 1] += subTotal;
    if (m_multiplier >= 2)
    {
        m_bonus_score += subTotal;
    }
    else
    {
        m_score = 0.0f;
        for (int i = 0; i < 4; i++)
        {
            m_score += m_multiplier_Score[i];
        }
    }
}

/*
================
ScoreKeeper::GetScore
================
*/
const unsigned int ScoreKeeper::GetScore()
{
    return m_score;
}

/*
================
ScoreKeeper::GetBonusScore
================
*/
const unsigned int ScoreKeeper::GetBonusScore()
{
    return m_bonus_score;
}

/*
================
ScoreKeeper::GetMultiplierScores

Copies the score totals accumulated at each of the four multiplier levels (1x through 4x) into the caller's four-element array
================
*/
const void ScoreKeeper::GetMultiplierScores(float *multiplier_Scores)
{
    multiplier_Scores[0] = m_multiplier_Score[0];
    multiplier_Scores[1] = m_multiplier_Score[1];
    multiplier_Scores[2] = m_multiplier_Score[2];
    multiplier_Scores[3] = m_multiplier_Score[3];
}

/*
================
ScoreKeeper::IncreaseMultiplier

Steps the active score multiplier up by one, capped at 4x
================
*/
void ScoreKeeper::IncreaseMultiplier()
{
    if (m_multiplier < 4)
    {
        m_multiplier++;
    }
}

/*
================
ScoreKeeper::ClearMultiplier

Banks the accumulated bonus score into the main score and resets the bonus and multiplier back to 1x
================
*/
void ScoreKeeper::ClearMultiplier()
{
    m_score += m_bonus_score;
    m_bonus_score = 0.0f;
    m_multiplier = 1;
}

/*
================
ScoreKeeper::SetNumberPagesForLevels

Sets how many consecutive scored pages are needed to advance to the 2x, 3x, and 4x multiplier tiers
================
*/
void ScoreKeeper::SetNumberPagesForLevels(int num_2x, int num_3x, int num_4x)
{
    m_pages_in_chain_for_2x = num_2x;
    m_pages_in_chain_for_3x = num_3x;
    m_pages_in_chain_for_4x = num_4x;
}

/*
================
ScoreKeeper::IncreaseNumberOfPagesInChain

Increments the chained-page count and promotes the multiplier to the next tier (up to 4x), resetting the chain count when a threshold is reached
================
*/
void ScoreKeeper::IncreaseNumberOfPagesInChain()
{
    m_number_of_pages_in_chain++;
    if (m_multiplier == 1)
    {
        if (m_number_of_pages_in_chain >= m_pages_in_chain_for_2x)
        {
            m_multiplier = 2;
            ClearNumberOfPagesInChain();
        }
    }
    else if (m_multiplier == 2)
    {
        if (m_number_of_pages_in_chain >= m_pages_in_chain_for_3x)
        {
            m_multiplier = 3;
            ClearNumberOfPagesInChain();
        }
    }
    else if (m_multiplier == 3)
    {
        if (m_number_of_pages_in_chain >= m_pages_in_chain_for_4x)
        {
            m_multiplier = 4;
            ClearNumberOfPagesInChain();
        }
    }
}

/*
================
ScoreKeeper::ClearNumberOfPagesInChain
================
*/
void ScoreKeeper::ClearNumberOfPagesInChain()
{
    m_number_of_pages_in_chain = 0;
}

/*
================
ScoreKeeper::GetMultiplier
================
*/
int ScoreKeeper::GetMultiplier() const
{
    return m_multiplier;
}

/*
================
ScoreKeeper::PercentageForPage

Records a page's accuracy percentage into both the song-wide totals and the current five-page window, starting a fresh window every fifth page
================
*/
void ScoreKeeper::PercentageForPage(const unsigned int page_num, const float page_percentage)
{
    if (page_num % 5 == 0)
    {
        m_five_page_percentage = 0.0f;
        m_num_scored_pages = 0.0f;
    }
    m_num_scored_pages += 1.0f;
    m_five_page_percentage += page_percentage;
    m_TotalPages++;
    m_AccumulatedPercentage += page_percentage;
}

/*
================
ScoreKeeper::GetFivePagePercentage

Returns the mean accuracy percentage across the current five-page window, or -1 if no pages have been scored in it yet
================
*/
const float ScoreKeeper::GetFivePagePercentage()
{
    float m_five_page_average = -1.0f;
    if (m_num_scored_pages != 0.0f)
    {
        m_five_page_average = m_five_page_percentage / m_num_scored_pages;
    }
    return m_five_page_average;
}

/*
================
ScoreKeeper::GetOverallNotePercentage

Returns the mean accuracy percentage across all scored pages in the song, or 0 if no pages have been scored
================
*/
float ScoreKeeper::GetOverallNotePercentage()
{
    if (m_TotalPages == 0)
    {
        return 0.0f;
    }
    else
    {
        return m_AccumulatedPercentage / m_TotalPages;
    }
}
