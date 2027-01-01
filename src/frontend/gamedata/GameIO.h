// GameIO.h -- data passed between the front end and a song: settings, player options, and scores

#include "game.h"

/*
================
Score::GetFinalTotal
================
*/
inline int Score::GetFinalTotal() const
{
    return m_finalTotal;
}

/*
================
Score::SetFinalTotal
================
*/
inline void Score::SetFinalTotal(int val)
{
    m_finalTotal = val;
}

/*
================
GameInput::operator=

Copies the song, media filenames, mode, flags, exercise text IDs, and both players' song files and
difficulties. Leaves gig mode and team fields untouched.
================
*/
inline void GameInput::operator=(const GameInput &input)
{
    m_numPlayers = input.m_numPlayers;
    m_hideOSD = input.m_hideOSD;
    m_cheatMode = input.m_cheatMode;
    m_attractMode = input.m_attractMode;
    m_gameMode = input.m_gameMode;
    m_videoFilename = input.m_videoFilename;
    m_audioFilename = input.m_audioFilename;
    m_exerciseTitle = input.m_exerciseTitle;
    m_exerciseSubtitle = input.m_exerciseSubtitle;
    m_songId = input.m_songId;
    for (unsigned int num = 0; num < NUM_PLAYERS; num++)
    {
        m_songPlayer[num] = input.m_songPlayer[num];
        m_difficultyLevel[num] = input.m_difficultyLevel[num];
    }
}

/*
================
Score::~Score
================
*/
inline Score::~Score()
{
}

/*
================
GameOutput::GameOutput

Starts with both players' score totals cleared to zero
================
*/
inline GameOutput::GameOutput()
{
    m_scoreOne.SetTotal(0.0f);
    m_scoreTwo.SetTotal(0.0f);
}

/*
================
GameOutput::operator=

Copies both players' scores. Leaves the song ID unchanged.
================
*/
inline void GameOutput::operator=(const GameOutput &output)
{
    m_scoreOne = output.m_scoreOne;
    m_scoreTwo = output.m_scoreTwo;
}

/*
================
GameInput::~GameInput
================
*/
inline GameInput::~GameInput()
{
}

/*
================
GameOutput::~GameOutput
================
*/
inline GameOutput::~GameOutput()
{
}

/*
================
GameIO::GameIO
================
*/
inline GameIO::GameIO()
{
}
