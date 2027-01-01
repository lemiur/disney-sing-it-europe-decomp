// profile.cpp -- player profile settings, high score tables, and raw save-data conversion

#include "game.h"
#include "zoeMath.h"

char *Profile_Names[82] = {
    "Anna", "Janice", "Jessica", "Amy", "Cyndi", "Sunny", "Michelle", "Nicole", "Lisa", "Mia", "Nick", "Jeff", "Ed", "Moog", "Steve", "Jason",
    "Wayne", "Nathan", "Joe", "Vincent", "Jai", "Tyrone", "Gemma", "Kaitlyn", "Dani", "Carolyn", "Bonnie", "Matty", "Keith", "Sherif", "Gaia",
    "Mophie", "Alice", "Alex", "Emmy", "Burt", "Paul J M", "Elsie", "Edward", "Jonathan", "Mark", "Liam", "Elanor", "Winifred", "Doris", "Jimmy",
    "Franckie", "Suzanne", "Wilx", "Kevin", "Scott", "Jen", "Harley", "Jay", "Bob", "Paul", "Jamm", "Jas", "Raj", "Nick", "Peter", "Chris B",
    "Andrew", "Freddie", "Brett", "Jemaine", "Tad", "Tim", "Charles", "Samantha", "Rachel", "Mary", "Holly", "Madison", "Isabella", "Saaren",
    "Blaire", "Jenn", "Kevin", "Phil", "Ace Atreides", NULL
};
int m_IsInitialised = 0;

namespace Profile_Space
{
Profile *Profile::m_Instance = NULL;
}

static int ln_thing;

namespace Profile_Space
{
/*
================
getProfile
================
*/
Profile *getProfile()
{
    return Profile::getInstance();
}

/*
================
Profile::getInstance

Returns the single player profile, creating it on first use
================
*/
Profile *Profile::getInstance()
{
    if (Profile::m_Instance == NULL)
    {
        Profile::m_Instance = new Profile;
    }
    return Profile::m_Instance;
}

/*
================
Profile::Profile

Verifies the raw save layout size, sets default state flags, and populates a fresh profile
================
*/
Profile::Profile()
{
    ln_thing = sizeof(RawProfile);
    if (ln_thing != 120288)
    {
        ASSERT(67, 0);
    }
    m_bSaving = true;
    m_bModified = false;
    m_NumScoreTables = 0;
    m_ActiveScoreTable = 0;
    m_VirginProfile = true;
    NewProfile();
}

/*
================
Profile::~Profile
================
*/
Profile::~Profile()
{
}

/*
================
Profile::NewProfile

Fills the raw profile with default settings, placeholder high scores (125000 down to 5000, random names) and cleared achievement flags,
then unpacks it into the working tables. PlayerIcon and PlayTime are not set.
================
*/
void Profile::NewProfile()
{
    int ln_numSongs = GetScoreTableCount();
    int ln_numScore = 25;

    m_RawProfile.Version = 1;
    m_RawProfile.ScoreTableCount = ln_numSongs;
    m_RawProfile.ScoreTableEntries = 25;

    m_RawProfile.ActiveSkin = 1;
    m_RawProfile.Language = 0;
    m_RawProfile.WideScreen = 0;
    m_RawProfile.XOffset = 0;
    m_RawProfile.YOffset = 0;
    m_RawProfile.CameraEnabled = 1;
    m_RawProfile.Microphone01Volume = 7;
    m_RawProfile.Microphone02Volume = 7;

    strcpy(m_RawProfile.PlayerName, Language::GetString(228));
    strcpy(m_RawProfile.Player2Name, Language::GetString(229));

    int ln_NameCount = 0; // counts the names up to the NULL at the end of the list
    do
    {
    }
    while (Profile_Names[ln_NameCount++] != NULL);
    ln_NameCount--;

    for (int i = 0; i < ln_numSongs; i++)
    {
        for (int j = 0; j < ln_numScore; j++)
        {
            for (int k = 0; k < 4; k++)
            {
                RawProfile::Score *lp_score = &m_RawProfile.ScoreBoard_Songs[i][j][k];
                if (i == 0)
                {
                    lp_score->SongID = rand() % (ln_numSongs - 1);
                }
                else
                {
                    lp_score->SongID = i;
                }
                lp_score->SongPart = 0;
                lp_score->Value = (ln_numScore - j) * 5000;
                strcpy(lp_score->PlayerName, Profile_Names[rand() % ln_NameCount]);
                if (k < 3)
                {
                    lp_score->Difficulty = k;
                }
                else
                {
                    lp_score->Difficulty = rand() % 3;
                }
            }
        }
        m_RawProfile.SongList[i].PlayCount = 0;
        m_RawProfile.SongList[i].SungAsDuet = 0;
        m_RawProfile.SongList[i].SungAsSolo = 0;
    }

    m_RawProfile.GigModeDuet = 0;
    m_RawProfile.GigModeSolo = 0;
    m_RawProfile.CompleteSingItPro = 0;
    m_RawProfile.CompleteCampRock = 0;
    m_RawProfile.CompleteHSMSongs = 0;
    m_RawProfile.CompleteHMMiley = 0;
    m_RawProfile.NumberOneOnAnySong = 0;
    m_RawProfile.YourOnYourOwn75 = 0;
    m_RawProfile.DuetPerfectTeam = 0;
    m_RawProfile.DuetBeautifulHarmony = 0;
    m_RawProfile.BigStakeBattle = 0;
    m_RawProfile.HitMultiplier = 0;
    m_RawProfile.HeadToHead = 0;
    m_RawProfile.PartyStarter = 0;
    m_RawProfile.YourOnYourOwn = 0;
    m_RawProfile.InThisTogether = 0;

    m_RawProfile.CompleteLession1 = 0;
    m_RawProfile.CompleteLession2 = 0;
    m_RawProfile.CompleteLession3 = 0;
    m_RawProfile.CompleteLession4 = 0;
    m_RawProfile.CompleteLession5 = 0;

    PopulateFromRawProfile();
}

/*
================
Profile::Save

Does nothing; saving is handled externally through the raw profile buffer
================
*/
void Profile::Save()
{
}

/*
================
Profile::Load

Does nothing; loading is handled externally through the raw profile buffer
================
*/
void Profile::Load()
{
}

/*
================
Profile::PreSave

Packs the working profile into the raw buffer before saving
================
*/
void Profile::PreSave()
{
    PopulateRawProfile();
}

/*
================
Profile::PostLoad

Unpacks the loaded raw profile into the working tables and clears the virgin profile flag
================
*/
void Profile::PostLoad()
{
    PopulateFromRawProfile();
    m_VirginProfile = false;
}

/*
================
Profile::PopulateFromRawProfile

Unpacks the compact raw save buffer into the working score tables and settings, and applies the microphone playback volumes
================
*/
void Profile::PopulateFromRawProfile()
{
    int ln_numSongs = m_RawProfile.ScoreTableCount;
    int ln_numScore = m_RawProfile.ScoreTableEntries;
    m_NumScoreTables = ln_numScore;
    m_ScoreTables.resize(ln_numSongs);
    for (int i = 0; i < ln_numSongs; i++)
    {
        m_ScoreTables[i].m_ScoreList.resize(ln_numScore);
        for (int j = 0; j < ln_numScore; j++)
        {
            m_ScoreTables[i].m_ScoreList[j].resize(4);
            for (int k = 0; k < 4; k++)
            {
                RawProfile::Score *lp_Score = &m_RawProfile.ScoreBoard_Songs[i][j][k];
                m_ScoreTables[i].m_ScoreList[j][k].SongID = lp_Score->SongID;
                m_ScoreTables[i].m_ScoreList[j][k].SongPart = lp_Score->SongPart;
                m_ScoreTables[i].m_ScoreList[j][k].Value = lp_Score->Value;
                strncpy(m_ScoreTables[i].m_ScoreList[j][k].PlayerName, lp_Score->PlayerName, 16);
                m_ScoreTables[i].m_ScoreList[j][k].Difficulty = lp_Score->Difficulty;
            }
        }
        m_ScoreTables[i].NumEntries = ln_numScore;
        m_ScoreTables[i].TimesSung = m_RawProfile.SongList[i].PlayCount;
        m_ScoreTables[i].SungAsDuet = m_RawProfile.SongList[i].SungAsDuet;
        m_ScoreTables[i].SungAsSolo = m_RawProfile.SongList[i].SungAsSolo;
    }
    m_bModified = false;
    m_NumScoreTables = m_RawProfile.ScoreTableCount;
    m_ActiveScoreTable = 0;
    m_ScoreTableEntries = m_RawProfile.ScoreTableEntries;
    strncpy(m_ProfileName, m_RawProfile.PlayerName, 16);
    strncpy(m_Player2Name, m_RawProfile.Player2Name, 16);
    m_Language = m_RawProfile.Language;
    m_IconID = m_RawProfile.PlayerIcon;
    m_SkinID = m_RawProfile.ActiveSkin;
    m_IsWide = m_RawProfile.WideScreen;
    m_XOffset = m_RawProfile.XOffset;
    m_YOffset = m_RawProfile.YOffset;
    m_CameraEnabled = m_RawProfile.CameraEnabled;
    m_Microphone01Volume = m_RawProfile.Microphone01Volume;
    m_Microphone02Volume = m_RawProfile.Microphone02Volume;
    Audio::SetMicPlayback2Vol(0, m_Microphone01Volume / 10.0f, false);
    Audio::SetMicPlayback2Vol(1, m_Microphone02Volume / 10.0f, false);
}

/*
================
Profile::PopulateRawProfile

Packs the working score tables and profile settings into the compact raw save buffer and clears the modified flag
================
*/
void Profile::PopulateRawProfile()
{
    int ln_numSongs = m_RawProfile.ScoreTableCount;
    int ln_numScore = m_RawProfile.ScoreTableEntries;
    for (int i = 0; i < ln_numSongs; i++)
    {
        for (int j = 0; j < ln_numScore; j++)
        {
            for (int k = 0; k < 4; k++)
            {
                RawProfile::Score *lp_Score = &m_RawProfile.ScoreBoard_Songs[i][j][k];
                lp_Score->SongID = m_ScoreTables[i].m_ScoreList[j][k].SongID;
                lp_Score->SongPart = m_ScoreTables[i].m_ScoreList[j][k].SongPart;
                lp_Score->Value = m_ScoreTables[i].m_ScoreList[j][k].Value;
                strncpy(lp_Score->PlayerName, m_ScoreTables[i].m_ScoreList[j][k].PlayerName, 16);
                lp_Score->Difficulty = m_ScoreTables[i].m_ScoreList[j][k].Difficulty;
            }
        }
        m_RawProfile.SongList[i].PlayCount = m_ScoreTables[i].TimesSung;
        m_RawProfile.SongList[i].SungAsDuet = m_ScoreTables[i].SungAsDuet;
        m_RawProfile.SongList[i].SungAsSolo = m_ScoreTables[i].SungAsSolo;
    }
    m_bModified = false;
    m_RawProfile.ScoreTableCount = m_NumScoreTables;
    m_RawProfile.ScoreTableEntries = m_ScoreTableEntries;
    strncpy(m_RawProfile.PlayerName, m_ProfileName, 16);
    strncpy(m_RawProfile.Player2Name, m_Player2Name, 16);
    m_RawProfile.Language = m_Language;
    m_RawProfile.PlayerIcon = m_IconID;
    m_RawProfile.ActiveSkin = m_SkinID;
    m_RawProfile.WideScreen = m_IsWide;
    m_RawProfile.XOffset = m_XOffset;
    m_RawProfile.YOffset = m_YOffset;
    m_RawProfile.CameraEnabled = m_CameraEnabled;
    m_RawProfile.Microphone01Volume = m_Microphone01Volume;
    m_RawProfile.Microphone02Volume = m_Microphone02Volume;
}

/*
================
Profile::IsSong

Returns 1 if the entry is a regular song (numeric ID below 1000) that gets a score table, or 0 otherwise
================
*/
int Profile::IsSong(Data::Song &a_Song)
{
    if (atoi(a_Song.GetID().c_str()) >= 1000)
    {
        return 0;
    }
    else
    {
        return 1;
    }
}

/*
================
Profile::ProfileIDToContentID

Maps a 1-based profile song ID to its content-pack song ID string, or returns "NOT FOUND" if no song matches
================
*/
std::string Profile::ProfileIDToContentID(int a_SongID)
{
    int ln_numSongs = Frontend::g_contentPack->m_songs.size();
    int ln_ProfileIndex = 0;
    for (int i = 0; i < ln_numSongs; i++)
    {
        ln_ProfileIndex += IsSong(*Frontend::g_contentPack->m_songs[i]);
        if (ln_ProfileIndex == a_SongID)
        {
            return Frontend::g_contentPack->m_songs[i]->GetID();
        }
    }
    return "NOT FOUND";
}

/*
================
Profile::ContentIDToProfileID

Finds the 1-based profile song ID for a content-pack song ID string, or returns the regular song count if not found
================
*/
int Profile::ContentIDToProfileID(std::string a_SongID)
{
    int ln_numSongs = Frontend::g_contentPack->m_songs.size();
    int ln_ProfileIndex = 0;
    for (int i = 0; i < ln_numSongs; i++)
    {
        ln_ProfileIndex += IsSong(*Frontend::g_contentPack->m_songs[i]);
        if (Frontend::g_contentPack->m_songs[i]->GetID() == a_SongID)
        {
            break;
        }
    }
    return ln_ProfileIndex;
}

/*
================
Profile::ProfileIDToContentIndex

Returns the content-pack index just behind regular song an_Index - 1, which is normally the index of song an_Index (counted from 1)
guess: this is an academy song's index when one stands between the two regular songs
================
*/
int Profile::ProfileIDToContentIndex(int an_Index)
{
    int ln_numSongs = Frontend::g_contentPack->m_songs.size();
    int ln_ProfileIndex = 0;
    int i;
    for (i = 0; ln_ProfileIndex < an_Index - 1; i++)
    {
        ln_ProfileIndex += IsSong(*Frontend::g_contentPack->m_songs[i]);
    }
    return i;
}

/*
================
Profile::GetScoreTableCount

Counts the regular songs in the content pack and adds one for the overall score table
================
*/
int Profile::GetScoreTableCount()
{
    int ln_numSongs = Frontend::g_contentPack->m_songs.size();
    int ln_songCount = 0;
    for (int i = 0; i < ln_numSongs; i++)
    {
        ln_songCount += IsSong(*Frontend::g_contentPack->m_songs[i]);
    }
    return ln_songCount + 1;
}

/*
================
Profile::GetScoreTableEntryCount
================
*/
int Profile::GetScoreTableEntryCount()
{
    return m_ScoreTableEntries;
}

/*
================
Profile::ClearModified
================
*/
void Profile::ClearModified()
{
    m_bModified = false;
}

/*
================
Profile::IsModified
================
*/
bool Profile::IsModified()
{
    return m_bModified;
}

/*
================
Profile::IsSaving
================
*/
bool Profile::IsSaving()
{
    return m_bSaving;
}

/*
================
Profile::SetSaving
================
*/
void Profile::SetSaving(bool bSaving)
{
    m_bSaving = bSaving;
}

/*
================
Profile::GetRawProfile
================
*/
RawProfile *Profile::GetRawProfile()
{
    return &m_RawProfile;
}

/*
================
Profile::SetActiveScoreTable
================
*/
void Profile::SetActiveScoreTable(int an_Index)
{
    m_ActiveScoreTable = an_Index;
}

/*
================
Profile::GetActiveScoreTable
================
*/
int Profile::GetActiveScoreTable()
{
    return m_ActiveScoreTable;
}

/*
================
Profile::ActiveScoreTable
================
*/
Profile::ScoreTable *Profile::ActiveScoreTable()
{
    return &m_ScoreTables[m_ActiveScoreTable];
}

/*
================
Profile::Score::Score

Initializes a score entry with the default player name "Leo" and zeroes all numeric fields
================
*/
Profile::Score::Score()
{
    PlayerName[0] = 'L';
    PlayerName[1] = 'e';
    PlayerName[2] = 'o';
    PlayerName[3] = 0;
    SongID = 0;
    SongPart = 0;
    Value = 0;
    Icon = 0;
    Difficulty = 0;
}

/*
================
Profile::ScorePosition

Finds the 1-based rank where a_Score would place in its song and difficulty table, or returns 0 if it does not qualify
================
*/
int Profile::ScorePosition(Profile::Score &a_Score)
{
    int ln_SongIndex = a_Score.SongID;
    int ln_Difficulty = a_Score.Difficulty;
    for (int i = 0; i < m_ScoreTableEntries; i++)
    {
        Profile::Score *lp_Score = &m_ScoreTables[ln_SongIndex].m_ScoreList[i][ln_Difficulty];
        if (a_Score.Value >= lp_Score->Value)
        {
            return i + 1;
        }
    }
    return 0;
}

/*
================
Profile::ScorePosition

Finds the 1-based rank where a_Score would place in the given score table and difficulty column, or returns 0 if it does not qualify
================
*/
int Profile::ScorePosition(Profile::Score &a_Score, int an_ScoreTable, int a_Difficulty)
{
    int ln_SongIndex = an_ScoreTable;
    int ln_Difficulty = a_Difficulty;
    for (int i = 0; i < m_ScoreTableEntries; i++)
    {
        Profile::Score *lp_Score = &m_ScoreTables[ln_SongIndex].m_ScoreList[i][ln_Difficulty];
        if (a_Score.Value >= lp_Score->Value)
        {
            return i + 1;
        }
    }
    return 0;
}

/*
================
Profile::InsertScore

Inserts a copy of a_Score into the song's table and the overall table (0), under both its difficulty
and the all-difficulties column (3). Always returns -1.
================
*/
int Profile::InsertScore(Profile::Score &a_Score)
{
    Profile::Score l_Score = a_Score;
    SingleTableInsertScore(l_Score, l_Score.SongID, l_Score.Difficulty);
    SingleTableInsertScore(l_Score, 0, l_Score.Difficulty);
    SingleTableInsertScore(l_Score, l_Score.SongID, 3);
    SingleTableInsertScore(l_Score, 0, 3);
    return -1;
}

// OPEN: the original's index on the left of the line in the loop is a 64-bit expression that changes nothing (dsll32, dsra32 on i),
// of unknown spelling
/*
================
Profile::SingleTableInsertScore

Inserts a_Score into one song table and difficulty column, shifting lower scores down, and records a #1 finish in the raw profile.
Returns the 0-based inserted index, or 0 if the score does not qualify.
================
*/
int Profile::SingleTableInsertScore(Profile::Score &a_Score, int an_SongIndex, int a_difficulty)
{
    int ln_ScoreIndex = ScorePosition(a_Score, an_SongIndex, a_difficulty);
    int ln_Difficulty = a_difficulty;
    if (ln_ScoreIndex == 1)
    {
        m_RawProfile.NumberOneOnAnySong = 1;
    }
    if (ln_ScoreIndex == 0)
    {
        return ln_ScoreIndex;
    }
    ln_ScoreIndex--;
    for (int i = m_ScoreTableEntries - 1; i > ln_ScoreIndex; i--)
    {
        m_ScoreTables[an_SongIndex].m_ScoreList[i][ln_Difficulty] = m_ScoreTables[an_SongIndex].m_ScoreList[i - 1][ln_Difficulty];
    }
    m_ScoreTables[an_SongIndex].m_ScoreList[ln_ScoreIndex][ln_Difficulty] = a_Score;
    return ln_ScoreIndex;
}

/*
================
Profile::SetIcon
================
*/
void Profile::SetIcon(int a_IconID)
{
    m_IconID = a_IconID;
}

/*
================
Profile::SetName

Copies the player's name into the 16-byte profile buffer and ensures it is null-terminated
================
*/
void Profile::SetName(char *a_Name)
{
    strncpy(m_ProfileName, a_Name, 16);
    m_ProfileName[15] = 0;
}

/*
================
Profile::SetSkin
================
*/
void Profile::SetSkin(int a_SkinID)
{
    m_SkinID = a_SkinID;
}

/*
================
Profile::SetLanguage

Intended to set the profile language, but assigns the wrong way around and leaves m_Language unchanged
================
*/
void Profile::SetLanguage(int a_Lang)
{
    // BUG: overwrites the by-value parameter instead of setting m_Language = a_Lang, so the language is never changed
    a_Lang = m_Language;
}

/*
================
Profile::GetIcon
================
*/
void Profile::GetIcon(int &a_IconID)
{
    a_IconID = m_IconID;
}

/*
================
Profile::GetName

Copies the profile's player name into the caller's 16-byte buffer and ensures it is null-terminated
================
*/
void Profile::GetName(char *a_Name)
{
    strncpy(a_Name, m_ProfileName, 16);
    a_Name[15] = 0;
}

/*
================
Profile::GetSkin
================
*/
void Profile::GetSkin(int &a_SkinID)
{
    a_SkinID = m_SkinID;
}

/*
================
Profile::GetLanguage
================
*/
void Profile::GetLanguage(int &a_Lang)
{
    a_Lang = m_Language;
}

/*
================
Profile::GetWideScreen
================
*/
void Profile::GetWideScreen(int &a_IsWide)
{
    a_IsWide = m_IsWide;
}

/*
================
Profile::GetScreenPositions

Returns the saved horizontal and vertical display offsets
================
*/
void Profile::GetScreenPositions(int &a_XOffset, int &a_YOffset)
{
    a_XOffset = m_XOffset;
    a_YOffset = m_YOffset;
}

/*
================
Profile::SetWideScreen
================
*/
void Profile::SetWideScreen(int a_IsWide)
{
    m_IsWide = a_IsWide;
}

/*
================
Profile::SetScreenPositions

Stores the horizontal and vertical display offsets
================
*/
void Profile::SetScreenPositions(int a_XOffset, int a_YOffset)
{
    m_XOffset = a_XOffset;
    m_YOffset = a_YOffset;
}

/*
================
Profile::SetCameraEnabled
================
*/
void Profile::SetCameraEnabled(int a_IsEnabled)
{
    m_CameraEnabled = a_IsEnabled;
}

/*
================
Profile::GetCameraEnabled
================
*/
void Profile::GetCameraEnabled(int &a_IsEnabled)
{
    a_IsEnabled = m_CameraEnabled;
}

/*
================
Profile::SetMicrophone01Volume
================
*/
void Profile::SetMicrophone01Volume(int a_volume)
{
    m_Microphone01Volume = a_volume;
}

/*
================
Profile::SetMicrophone02Volume
================
*/
void Profile::SetMicrophone02Volume(int a_volume)
{
    m_Microphone02Volume = a_volume;
}

/*
================
Profile::GetMicrophone01Volume
================
*/
void Profile::GetMicrophone01Volume(int &volume)
{
    volume = m_Microphone01Volume;
}

/*
================
Profile::GetMicrophone02Volume
================
*/
void Profile::GetMicrophone02Volume(int &volume)
{
    volume = m_Microphone02Volume;
}

/*
================
Profile::SetPlayer2Name

Copies player 2's name into the 16-byte profile buffer and ensures it is null-terminated
================
*/
void Profile::SetPlayer2Name(char *a_Name)
{
    strncpy(m_Player2Name, a_Name, 16);
    m_Player2Name[15] = 0;
}

/*
================
Profile::GetPlayer2Name

Copies the profile's player 2 name into the caller's 16-byte buffer and ensures it is null-terminated
================
*/
void Profile::GetPlayer2Name(char *a_Name)
{
    strncpy(a_Name, m_Player2Name, 16);
    a_Name[15] = 0;
}

/*
================
Profile::SortScores

Loops over the score tables without modifying them; sorting is not implemented
================
*/
void Profile::SortScores()
{
    for (int i = 0; i < m_NumScoreTables; i++)
    {
    }
}

/*
================
Profile::ApplySettings

Applies the saved widescreen mode, display offset, and frontend skin to the display and front end
================
*/
void Profile::ApplySettings()
{
    bool wide = m_IsWide != 0;
    ::SetWideScreen(wide);
    zoeGlDisplayOffset(m_XOffset, m_YOffset);
    char skin_id[32];
    sprintf(skin_id, "%d", m_SkinID);
    Frontend::g_FE->SetSkin(skin_id);
    Frontend::g_FE->LoadSkin();
}

/*
================
Profile::SetSungAsDuet
================
*/
void Profile::SetSungAsDuet(int an_SongID)
{
    m_ScoreTables[an_SongID].SungAsDuet = 1;
}

/*
================
Profile::GetSungAsDuet
================
*/
bool Profile::GetSungAsDuet(int an_SongID)
{
    return m_ScoreTables[an_SongID].SungAsDuet != 0;
}

/*
================
Profile::SetSungAsSolo
================
*/
void Profile::SetSungAsSolo(int an_SongID)
{
    m_ScoreTables[an_SongID].SungAsSolo = 1;
}

/*
================
Profile::GetSungAsSolo
================
*/
bool Profile::GetSungAsSolo(int an_SongID)
{
    return m_ScoreTables[an_SongID].SungAsSolo != 0;
}

/*
================
Profile::IncrementSungCount

Increments both the overall song play count and the play count for the given song
================
*/
void Profile::IncrementSungCount(int an_SongID)
{
    m_ScoreTables[0].TimesSung++;
    m_ScoreTables[an_SongID].TimesSung++;
}

/*
================
Profile::GetSungCount
================
*/
int Profile::GetSungCount(int an_SongID)
{
    return m_ScoreTables[an_SongID].TimesSung;
}

/*
================
Profile::IsPlayerScoreOver

Returns true if at least NumberOfSongs songs have a score of ScoreLimit or higher in their all-difficulties score table
================
*/
bool Profile::IsPlayerScoreOver(int ScoreLimit, int NumberOfSongs)
{
    int l_SongCount = Frontend::g_contentPack->m_songs.size();
    int l_EntryCount = m_ScoreTableEntries;
    int l_HitCount = 0;
    for (unsigned int i = 1; i < m_ScoreTables.size(); i++)
    {
        for (int j = 0; j < l_EntryCount; j++)
        {
            if (m_ScoreTables[i].m_ScoreList[j][3].Value >= ScoreLimit)
            {
                l_HitCount++;
                break;
            }
        }
    }
    return l_HitCount >= NumberOfSongs;
}

/*
================
Profile::SetCompletedInSingItPro

Marks the Sing It Pro completion flag in the raw profile
================
*/
void Profile::SetCompletedInSingItPro()
{
    m_RawProfile.CompleteSingItPro = 1;
}

/*
================
Profile::IsCompletedInSingItPro

Returns true if all five Sing It Pro lesson sets have been completed
================
*/
bool Profile::IsCompletedInSingItPro()
{
    int l_Count = 0;
    if (m_RawProfile.CompleteLession1)
    {
        l_Count++;
    }
    if (m_RawProfile.CompleteLession2)
    {
        l_Count++;
    }
    if (m_RawProfile.CompleteLession3)
    {
        l_Count++;
    }
    if (m_RawProfile.CompleteLession4)
    {
        l_Count++;
    }
    if (m_RawProfile.CompleteLession5)
    {
        l_Count++;
    }
    return l_Count == 5;
}

/*
================
Profile::IsCompleteHSMSongs

Returns true if every song by High School Musical or High School Musical 2 has been sung at least once
================
*/
bool Profile::IsCompleteHSMSongs()
{
    int l_SongCount = Frontend::g_contentPack->m_songs.size();
    std::string test1("High School Musical");
    std::string test2("High School Musical 2");
    int ln_HitCount = 0;
    int ln_SungCount = 0;
    for (int i = 0; i < l_SongCount; i++)
    {
        std::string artistName(Frontend::g_contentPack->m_songs[i]->GetArtist()->GetName());
        std::string songName = Frontend::g_contentPack->m_songs[i]->GetName();
        std::string songid = Frontend::g_contentPack->m_songs[i]->GetID();
        if (test1 == artistName || test2 == artistName)
        {
            ln_HitCount++;
            int ln_ProfileIndex = ContentIDToProfileID(songid);
            if (m_ScoreTables[ln_ProfileIndex].TimesSung > 0)
            {
                ln_SungCount++;
            }
        }
    }
    return ln_HitCount == ln_SungCount;
}

/*
================
Profile::IsCompleteCampRockSongs

Returns true if every song by Camp Rock has been sung at least once
================
*/
bool Profile::IsCompleteCampRockSongs()
{
    int l_SongCount = Frontend::g_contentPack->m_songs.size();
    std::string test1("Camp Rock");
    int ln_HitCount = 0;
    int ln_SungCount = 0;
    for (int i = 0; i < l_SongCount; i++)
    {
        std::string artistName(Frontend::g_contentPack->m_songs[i]->GetArtist()->GetName());
        std::string songName = Frontend::g_contentPack->m_songs[i]->GetName();
        std::string songid = Frontend::g_contentPack->m_songs[i]->GetID();
        if (test1 == artistName)
        {
            ln_HitCount++;
            int ln_ProfileIndex = ContentIDToProfileID(songid);
            if (m_ScoreTables[ln_ProfileIndex].TimesSung > 0)
            {
                ln_SungCount++;
            }
        }
    }
    return ln_HitCount == ln_SungCount;
}

/*
================
Profile::IsCompleteHMMileyMSongs

Returns true if every song by Hannah Montana or Miley Cyrus has been sung at least once
================
*/
bool Profile::IsCompleteHMMileyMSongs()
{
    int l_SongCount = Frontend::g_contentPack->m_songs.size();
    std::string test1("Hannah Montana");
    std::string test2("Miley Cyrus");
    int ln_HitCount = 0;
    int ln_SungCount = 0;
    for (int i = 0; i < l_SongCount; i++)
    {
        std::string artistName(Frontend::g_contentPack->m_songs[i]->GetArtist()->GetName());
        std::string songName = Frontend::g_contentPack->m_songs[i]->GetName();
        std::string songid = Frontend::g_contentPack->m_songs[i]->GetID();
        if (test1 == artistName || test2 == artistName)
        {
            ln_HitCount++;
            int ln_ProfileIndex = ContentIDToProfileID(songid);
            if (m_ScoreTables[ln_ProfileIndex].TimesSung > 0)
            {
                ln_SungCount++;
            }
        }
    }
    return ln_HitCount == ln_SungCount;
}

/*
================
Profile::IsCompleteYourOnYourOwn75

Returns true if the YourOnYourOwn75 completion flag is set in the raw profile
================
*/
bool Profile::IsCompleteYourOnYourOwn75()
{
    return m_RawProfile.YourOnYourOwn75;
}

/*
================
Profile::IsComplete50Songs

Returns true if at least 50 songs have been sung in total
================
*/
bool Profile::IsComplete50Songs()
{
    if (m_ScoreTables[0].TimesSung >= 50)
    {
        return true;
    }
    else
    {
        return false;
    }
}

/*
================
Profile::IsComplete100Songs

Returns true if at least 100 songs have been sung in total
================
*/
bool Profile::IsComplete100Songs()
{
    if (m_ScoreTables[0].TimesSung >= 100)
    {
        return true;
    }
    else
    {
        return false;
    }
}

/*
================
Profile::IsCompleteAllSongsSolo

Returns true if every song in the profile has been sung in solo mode
================
*/
bool Profile::IsCompleteAllSongsSolo()
{
    int ln_And = 1;
    for (int i = 1; i < m_NumScoreTables; i++)
    {
        ln_And &= m_ScoreTables[i].SungAsSolo;
    }
    return ln_And != 0;
}

/*
================
Profile::IsCompleteAllSongsDuet

Returns true if every song in the profile has been sung in duet mode
================
*/
bool Profile::IsCompleteAllSongsDuet()
{
    int ln_And = 1;
    for (int i = 1; i < m_NumScoreTables; i++)
    {
        ln_And &= m_ScoreTables[i].SungAsDuet;
    }
    return ln_And != 0;
}

/*
================
Profile::IsPlayerNumberOneOnAnySong

Returns true if the player has achieved a #1 high score on any song
================
*/
bool Profile::IsPlayerNumberOneOnAnySong()
{
    return m_RawProfile.NumberOneOnAnySong;
}

/*
================
Profile::IsCompleteSetInGigModeDuet

Returns true if the player has completed a set in Gig Mode as a duet
================
*/
bool Profile::IsCompleteSetInGigModeDuet()
{
    return m_RawProfile.GigModeDuet;
}

/*
================
Profile::IsCompleteSetInGigModeSolo

Returns true if the player has completed a set in Gig Mode solo
================
*/
bool Profile::IsCompleteSetInGigModeSolo()
{
    return m_RawProfile.GigModeSolo;
}

/*
================
Profile::SetCompleteSetInGigModeDuet

Marks a duet Gig Mode set as completed in the raw profile
================
*/
void Profile::SetCompleteSetInGigModeDuet()
{
    m_RawProfile.GigModeDuet = 1;
}

/*
================
Profile::SetCompleteSetInGigModeSolo

Marks a solo Gig Mode set as completed in the raw profile
================
*/
void Profile::SetCompleteSetInGigModeSolo()
{
    m_RawProfile.GigModeSolo = 1;
}

/*
================
Profile::SetCompleteYourOnYourOwn75

Marks the YourOnYourOwn75 completion flag in the raw profile
================
*/
void Profile::SetCompleteYourOnYourOwn75()
{
    m_RawProfile.YourOnYourOwn75 = 1;
}

/*
================
Profile::SetLessonSetDone

Marks the given 0-based Sing It Pro lesson set (0 to 4) as completed in the raw profile
================
*/
void Profile::SetLessonSetDone(int a_LessonSet)
{
    switch (a_LessonSet)
    {
    case 0:
        m_RawProfile.CompleteLession1 = 1;
        break;
    case 1:
        m_RawProfile.CompleteLession2 = 1;
        break;
    case 2:
        m_RawProfile.CompleteLession3 = 1;
        break;
    case 3:
        m_RawProfile.CompleteLession4 = 1;
        break;
    case 4:
        m_RawProfile.CompleteLession5 = 1;
    }
}

/*
================
Profile::SetCompletePerfectTeam

Marks the Duet Perfect Team achievement flag in the raw profile
================
*/
void Profile::SetCompletePerfectTeam()
{
    m_RawProfile.DuetPerfectTeam = 1;
}

/*
================
Profile::IsCompletePerfectTeam

Returns true if the Duet Perfect Team achievement flag is set in the raw profile
================
*/
bool Profile::IsCompletePerfectTeam()
{
    return m_RawProfile.DuetPerfectTeam;
}

/*
================
Profile::SetCompleteBeautifulHarmony

Marks the Duet Beautiful Harmony achievement flag in the raw profile
================
*/
void Profile::SetCompleteBeautifulHarmony()
{
    m_RawProfile.DuetBeautifulHarmony = 1;
}

/*
================
Profile::IsCompleteBeautifulHarmony

Returns true if the Duet Beautiful Harmony achievement flag is set in the raw profile
================
*/
bool Profile::IsCompleteBeautifulHarmony()
{
    return m_RawProfile.DuetBeautifulHarmony;
}

/*
================
Profile::SetCompleteBigStakeBattle

Marks the Big Stake Battle achievement flag in the raw profile
================
*/
void Profile::SetCompleteBigStakeBattle()
{
    m_RawProfile.BigStakeBattle = 1;
}

/*
================
Profile::IsCompleteBigStakeBattle

Returns true if the Big Stake Battle achievement flag is set in the raw profile
================
*/
bool Profile::IsCompleteBigStakeBattle()
{
    return m_RawProfile.BigStakeBattle;
}

/*
================
Profile::IsCompleteHitMultiplier

Returns true if the Hit Multiplier achievement flag is set in the raw profile
================
*/
bool Profile::IsCompleteHitMultiplier()
{
    return m_RawProfile.HitMultiplier;
}

/*
================
Profile::SetCompleteHitMultiplier

Marks the Hit Multiplier achievement flag in the raw profile
================
*/
void Profile::SetCompleteHitMultiplier()
{
    m_RawProfile.HitMultiplier = 1;
}

/*
================
Profile::SetCompleteYourOnYourOwn

Marks the Your On Your Own achievement flag in the raw profile
================
*/
void Profile::SetCompleteYourOnYourOwn()
{
    m_RawProfile.YourOnYourOwn = 1;
}

/*
================
Profile::IsCompleteYourOnYourOwn

Returns true if the Your On Your Own achievement flag is set in the raw profile
================
*/
bool Profile::IsCompleteYourOnYourOwn()
{
    return m_RawProfile.YourOnYourOwn;
}

/*
================
Profile::SetCompletePartyStarter

Marks the Party Starter achievement flag in the raw profile
================
*/
void Profile::SetCompletePartyStarter()
{
    m_RawProfile.PartyStarter = 1;
}

/*
================
Profile::IsCompletePartyStarter

Returns true if the Party Starter achievement flag is set in the raw profile
================
*/
bool Profile::IsCompletePartyStarter()
{
    return m_RawProfile.PartyStarter;
}

/*
================
Profile::SetCompleteInThisTogether

Marks the In This Together achievement flag in the raw profile
================
*/
void Profile::SetCompleteInThisTogether()
{
    m_RawProfile.InThisTogether = 1;
}

/*
================
Profile::IsCompleteInThisTogether

Returns true if the In This Together achievement flag is set in the raw profile
================
*/
bool Profile::IsCompleteInThisTogether()
{
    return m_RawProfile.InThisTogether;
}

/*
================
Profile::SetCompleteHeadToHead

Marks the Head To Head achievement flag in the raw profile
================
*/
void Profile::SetCompleteHeadToHead()
{
    m_RawProfile.HeadToHead = 1;
}

/*
================
Profile::IsCompleteHeadToHead

Returns true if the Head To Head achievement flag is set in the raw profile
================
*/
bool Profile::IsCompleteHeadToHead()
{
    return m_RawProfile.HeadToHead;
}

/*
================
Profile::IsCompletedLeagueOfYourOwn

Meant to check whether every song has at least three scores over 125000 in its all-difficulties score table.
guess: with academy songs in the content pack this reads past the score tables, which exist only for regular songs and the overall one
================
*/
bool Profile::IsCompletedLeagueOfYourOwn()
{
    int l_SongCount = Frontend::g_contentPack->m_songs.size();
    int l_EntryCount = m_ScoreTableEntries;
    int l_HitCount = 0;
    int l_SongsWith3TopScores = 0;
    for (int i = 1; i <= l_SongCount; i++)
    {
        // BUG: l_HitCount is never reset per song, so after three qualifying scores any song with a single score over 125000 counts
        for (int j = 0; j < l_EntryCount; j++)
        {
            if (m_ScoreTables[i].m_ScoreList[j][3].Value > 125000)
            {
                l_HitCount++;
                if (l_HitCount >= 3)
                {
                    l_SongsWith3TopScores++;
                    break;
                }
            }
        }
    }
    return l_SongsWith3TopScores == l_SongCount;
}
}
