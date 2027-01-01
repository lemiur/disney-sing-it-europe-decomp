// SetList.cpp -- manages the list of songs for a gig mode session and prepares its screen chain

#include "game.h"
#include "zoeMath.h"

/*
================
SetList::SetList

Starts with an empty set list for a single player
================
*/
SetList::SetList()
    : m_songCount(0), m_playerCount(1)
{
}

/*
================
SetList::~SetList
================
*/
SetList::~SetList()
{
}

/*
================
SetList::SetNumPlayers

Sets the number of players used when adding songs to the set list
================
*/
void SetList::SetNumPlayers(const unsigned int players)
{
    m_playerCount = players;
}

/*
================
SetList::AddSong

Appends a song to the set list, looking up its video and vocal part files for the current player count.
Asserts that the set list is not already full.
================
*/
void SetList::AddSong(const std::string &songID)
{
    ASSERT(39, m_songCount < MAX_SONGS);
    Data::Song *song = NULL;
    GameInput input;
    input.m_gameMode = m_playerCount != 1 ? GameInput::kDuet : GameInput::kSingle;
    input.m_numPlayers = m_playerCount;
    input.m_cheatMode = false;
    input.m_songId = songID;
    song = Frontend::g_contentPack->GetSong(input.m_songId);
    input.m_videoFilename = song->GetAV()->GetVideoFilename();
    int playerPartOffset = m_playerCount - 1;
    for (int i = 0; i < static_cast<int>(m_playerCount); i++)
    {
        Data::SongData *songData = song->GetSongPartData(playerPartOffset + i);
        input.m_songPlayer[i] = songData->GetFilename();
    }
    m_songs[m_songCount] = input;
    m_songCount++;
}

/*
================
SetList::RemoveSong

Removes the first entry matching songID from the set list, asserting if the song is not present
================
*/
void SetList::RemoveSong(const std::string &songID)
{
    for (unsigned int i = 0; i < m_songCount; i++)
    {
        if (m_songs[i].m_songId == songID)
        {
            RemoveSong(i);
            return;
        }
    }
    ASSERT(80, !"Trying to remove a song that hasn't been added!");
}

/*
================
SetList::RemoveSong

Removes the song at songIdx and shifts later entries down to keep the set list contiguous
================
*/
void SetList::RemoveSong(const unsigned int songIdx)
{
    ASSERT(86, songIdx < m_songCount);
    for (unsigned int i = songIdx; i < m_songCount - 1; i++)
    {
        m_songs[i] = m_songs[i + 1];
    }
    m_songCount--;
}

/*
================
SetList::ClearSongs
================
*/
void SetList::ClearSongs()
{
    m_songCount = 0;
}

/*
================
SetList::GetSongInfo

Returns the game input configuration for the song at songIdx
================
*/
GameInput &SetList::GetSongInfo(const unsigned int songIdx)
{
    return m_songs[songIdx];
}

/*
================
SetList::PrepareGig

Clears tracked gig high scores and configures the setup and score-tracker screens for each song.
Chains each song to the next setup screen or the final score breakdown, and returns the first screen name.
================
*/
const std::string SetList::PrepareGig()
{
    ASSERT(111, m_songCount > 0 && "Trying to prepare a gig with no songs!");
    static Frontend::GigModeScreens gigModeScreens;

    TrackHighScoresAction::ClearHighScores();

    char buf[32];
    GameIO io;
    Academy::SetupGameAction *setupAction;
    Frontend::PerformActionScreen *setupScreen;
    Frontend::PerformActionScreen *scoreTracker;
    for (unsigned int i = 0; i < m_songCount; i++)
    {
        setupScreen = gigModeScreens.GetActionScreen(i);

        io.m_in = m_songs[i];
        setupAction = new Academy::SetupGameAction(io);
        setupScreen->SetAction(setupAction);

        if (i < m_songCount - 1)
        {
            sprintf(buf, "GigModeSetupGame%d", i + 1);
        }
        else
        {
            sprintf(buf, "GigModeScoreBreakdown");
        }

        scoreTracker = gigModeScreens.GetScoreTracker(i);
        scoreTracker->SetNextScreen(buf);
    }

    return "GigModeSetupGame0";
}
