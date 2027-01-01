// ScoreTable.cpp -- high-score table of 25 song, player, and score entries

#include "game.h"

enum { kMaxEntriesInTable = 25 };

/*
================
ScoreTable::ScoreTable

Starts with all score table entries cleared
================
*/
ScoreTable::ScoreTable()
{
    Clear();
}

/*
================
ScoreTable::~ScoreTable
================
*/
ScoreTable::~ScoreTable()
{
}

/*
================
ScoreTable::PopulateTable

Fills the table with placeholder entries, scores from 50000 down in steps of 1000, when dataIn is NULL and dataSize 0.
Otherwise it does nothing.
================
*/
void ScoreTable::PopulateTable(void *dataIn, int dataSize)
{
    if (dataIn == NULL && dataSize == 0)
    {
        for (int i = 0; i < kMaxEntriesInTable; i++)
        {
            m_TableScores[i].m_songName = "SingIt All Stars";
            m_TableScores[i].m_playerName = "Sherif";
            m_TableScores[i].m_score = 50000 - i * 1000;
        }
    }
}

/*
================
ScoreTable::ExportTable

Not implemented; always triggers an assertion
================
*/
void ScoreTable::ExportTable(void *dataOut, int dataSize)
{
    ASSERT(38, 0);
}

/*
================
ScoreTable::SongName

Returns the song name for a table entry, asserting that the index is in range
================
*/
std::string ScoreTable::SongName(int tableEntry)
{
    ASSERT(43, tableEntry < kMaxEntriesInTable);
    return m_TableScores[tableEntry].m_songName;
}

/*
================
ScoreTable::PlayerName
================
*/
std::string ScoreTable::PlayerName(int tableEntry)
{
    return m_TableScores[tableEntry].m_playerName;
}

/*
================
ScoreTable::Score
================
*/
int ScoreTable::Score(int tableEntry)
{
    return m_TableScores[tableEntry].m_score;
}

/*
================
ScoreTable::Clear

Clears all table entries to empty song and player names with a score of zero
================
*/
void ScoreTable::Clear()
{
    for (int i = 0; i < kMaxEntriesInTable; i++)
    {
        m_TableScores[i].m_songName = "";
        m_TableScores[i].m_playerName = "";
        m_TableScores[i].m_score = 0;
    }
}
