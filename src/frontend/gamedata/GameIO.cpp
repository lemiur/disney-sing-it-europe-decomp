// GameIO.cpp -- song scores and the input and output data passed between the front end and a singing game

#include "game.h"

/*
================
Score::Score

Starts a score with a zero total
================
*/
Score::Score()
    : m_value(0.0f)
{
}

/*
================
Score::GetTotal
================
*/
float Score::GetTotal()
{
    return m_value;
}

/*
================
Score::SetTotal
================
*/
void Score::SetTotal(float score)
{
    m_value = score;
}

/*
================
Score::GetMultiplierTotals
================
*/
float *Score::GetMultiplierTotals()
{
    return m_multiplier_values;
}

/*
================
Score::SetMultiplierTotals

Stores the four multiplier score totals from the given array
================
*/
void Score::SetMultiplierTotals(float *multiplier_scores)
{
    m_multiplier_values[0] = multiplier_scores[0];
    m_multiplier_values[1] = multiplier_scores[1];
    m_multiplier_values[2] = multiplier_scores[2];
    m_multiplier_values[3] = multiplier_scores[3];
}

/*
================
Score::GetPlayerName
================
*/
std::string Score::GetPlayerName()
{
    return m_playerName;
}

/*
================
Score::SetPlayerName
================
*/
void Score::SetPlayerName(std::string name)
{
    m_playerName = name;
}

/*
================
Score::GetSongId
================
*/
std::string Score::GetSongId()
{
    return m_songId;
}

/*
================
Score::SetSongId
================
*/
void Score::SetSongId(std::string name)
{
    m_songId = name;
}

/*
================
Score::operator=

Copies the total, player name, song ID, and multiplier totals from another score.
Does not copy the final integer total.
================
*/
void Score::operator=(const Score &other)
{
    m_value = other.m_value;
    m_playerName = other.m_playerName;
    m_songId = other.m_songId;
    m_multiplier_values[0] = other.m_multiplier_values[0];
    m_multiplier_values[1] = other.m_multiplier_values[1];
    m_multiplier_values[2] = other.m_multiplier_values[2];
    m_multiplier_values[3] = other.m_multiplier_values[3];
}

/*
================
Score::operator>

Returns whether this score has a higher total than another
================
*/
bool Score::operator>(const Score &other) const
{
    return m_value > other.m_value;
}

/*
================
Score::operator<

Returns whether this score has a lower total than another
================
*/
bool Score::operator<(const Score &other) const
{
    return m_value < other.m_value;
}

/*
================
GameInput::GameInput

Resets the session inputs to zero players, single-player mode, empty media paths, and easy difficulty for both players
================
*/
GameInput::GameInput()
{
    m_numPlayers = 0;
    m_hideOSD = false;
    m_cheatMode = false;
    m_attractMode = false;
    m_gameMode = kSingle;
    m_videoFilename = "";
    m_audioFilename = "";
    m_exerciseTitle = 0;
    m_exerciseSubtitle = 0;
    for (unsigned int num = 0; num < NUM_PLAYERS; num++)
    {
        m_songPlayer[num] = "";
        m_difficultyLevel[num] = kEasy;
    }
}
