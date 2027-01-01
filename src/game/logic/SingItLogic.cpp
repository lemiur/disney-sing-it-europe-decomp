// SingItLogic.cpp -- core karaoke gameplay logic: players, song timing, pages, pitch scoring and duet handovers

#include "game.h"
#include "zoeMath.h"

bool SingItLogic::m_OnYourOwn = false;
SingItLogic *SingItLogic::mp_Instance = NULL;

/*
================
getLogic
================
*/
SingItLogic *getLogic()
{
    return SingItLogic::GetInstance();
}

/*
================
SingItLogic::SingItLogic

Initialises the gameplay logic with default scoring, timing and duet settings
================
*/
SingItLogic::SingItLogic()
    : m_scoreTotal(1000000),
    m_timer(0.0f),
    m_pageLeadIn(3.0f),
    m_gameOver(false),
    m_playerCount(0),
    m_multiplier_level_2(0),
    m_multiplier_level_3(0),
    m_multiplier_level_4(0),
    m_caretDamping(1.0f),
    m_lastHandover(0.0f),
    m_nextHandover(0.0f),
    m_nextMicHolder(-1),
    m_initialised(false)
{
    m_DuetMode = DuetMode_Off;
}

/*
================
SingItLogic::~SingItLogic

Asserts that Stop() has been called before the logic instance is destroyed
================
*/
SingItLogic::~SingItLogic()
{
    ASSERT(66, !m_initialised && "You must Stop() the game before deleting!");
}

/*
================
SingItLogic::Start

Resets gameplay state, creates players with difficulty-based settings and song data, and prepares duet mic handovers
================
*/
void SingItLogic::Start(const unsigned int players, const std::string *songXMLFilenames, SingItLogic::InitParameters params, SingItLogic::DuetMode duetMode)
{
    m_timer = 0.0f;
    m_gameOver = false;
    m_DuetMode = duetMode;
    m_Params = params;
    m_playerCount = players;
    if (m_players.size() != 0)
    {
        ClearPlayers();
    }
    Player *currentPlayer = NULL;
    for (unsigned int i = 0; i < m_playerCount; i++)
    {
        currentPlayer = new Player(i);
        LoadSettings(*currentPlayer, "game/settings/general.lua");
        switch (Frontend::g_FE->GetGameIO()->m_in.m_difficultyLevel[i])
        {
        case GameInput::kEasy:
            LoadSettings(*currentPlayer, "game/settings/easy.lua");
            break;
        case GameInput::kMedium:
            LoadSettings(*currentPlayer, "game/settings/medium.lua");
            break;
        case GameInput::kHard:
            LoadSettings(*currentPlayer, "game/settings/hard.lua");
            break;
        }
        currentPlayer->SetScoreTotal(m_scoreTotal);
        currentPlayer->LoadSongData(songXMLFilenames[i], duetMode != DuetMode_Off);
        m_players.push_back(currentPlayer);
    }
    SongData::Song *song = m_players[0]->GetSongData();
    if (duetMode == DuetMode_SingleMicrophone)
    {
        m_nextMicHolder = song->m_pages[0].GetMicrophone() - 1;
        UpdateMicHandoverInfo();
    }
    m_initialised = true;
}

/*
================
SingItLogic::Update

Advances the song timer, updates each player's pitch state, and scores their singing for the current frame
================
*/
void SingItLogic::Update()
{
    UpdateGameTimer();
    unsigned int pageIdx;
    SongData::Song *song;
    for (unsigned int i = 0; i < m_playerCount; i++)
    {
        m_players[i]->Update(GetTargetMidiNote(*m_players[i]));
        ScorePlayer(*m_players[i]);
        pageIdx = m_players[i]->GetCurrentPage();
        song = m_players[i]->GetSongData();
        const SongData::Page &page = song->m_pages[pageIdx];
    }
}

/*
================
SingItLogic::Stop

Clears all players and marks the current song as finished and uninitialised
================
*/
void SingItLogic::Stop()
{
    ClearPlayers();
    m_gameOver = true;
    m_initialised = false;
}

/*
================
SingItLogic::ResetTimer
================
*/
void SingItLogic::ResetTimer()
{
    m_timer = 0.0f;
}

/*
================
SingItLogic::GetSongData

Returns the loaded song data for the given player
================
*/
SongData::Song *SingItLogic::GetSongData(const unsigned int playerIdx) const
{
    ASSERT(178, playerIdx < m_playerCount);
    return m_players[playerIdx]->GetSongData();
}

/*
================
SingItLogic::CurrentPageIdx

Returns the index of the song page the given player is currently on
================
*/
const unsigned int SingItLogic::CurrentPageIdx(const unsigned int playerIdx) const
{
    ASSERT(185, playerIdx < m_playerCount);
    return m_players[playerIdx]->GetCurrentPage();
}

/*
================
SingItLogic::PageIsActive

Returns whether the given page has entered its lead-in window and should be active
================
*/
const bool SingItLogic::PageIsActive(const unsigned int playerIdx, const unsigned int idx) const
{
    SongData::Page page(m_players[playerIdx]->GetSongData()->m_pages[idx]);
    return m_timer >= page.GetStartTime() - m_pageLeadIn;
}

/*
================
SingItLogic::PageHasSecondLine

Returns whether the next page starts within the lead-in window after the given page ends
================
*/
const bool SingItLogic::PageHasSecondLine(const unsigned int playerIdx, const unsigned int idx) const
{
    SongData::Song *songData = m_players[playerIdx]->GetSongData();
    if (idx < songData->m_pages.size() - 1)
    {
        SongData::Page page0 = songData->m_pages[idx];
        SongData::Page page1 = songData->m_pages[idx + 1];
        float timeBetweenPages = page1.GetStartTime() - page0.GetEndTime();
        return timeBetweenPages < m_pageLeadIn;
    }
    return false;
}

/*
================
SingItLogic::GetPlayerNoteIdx

Returns the player's current note index plus the fractional progress through that note
================
*/
const float SingItLogic::GetPlayerNoteIdx(const unsigned int playerIdx) const
{
    ASSERT(217, playerIdx < m_playerCount);
    SongData::Song *songData = m_players[playerIdx]->GetSongData();
    unsigned int currentNote = m_players[playerIdx]->GetCurrentNote();
    unsigned int currentPage = m_players[playerIdx]->GetCurrentPage();
    SongData::Page page(songData->m_pages[currentPage]);
    SongData::Note note(page.m_notes[currentNote]);
    float timeThroughNote = 0.0f;
    if (note.GetStartTime() > m_timer)
    {
        timeThroughNote = 0.0f;
    }
    else if (note.GetEndTime() < m_timer)
    {
        timeThroughNote = 1.0f;
    }
    else
    {
        timeThroughNote = m_timer - note.GetStartTime();
        timeThroughNote = timeThroughNote / (note.GetEndTime() - note.GetStartTime());
    }
    return currentNote + timeThroughNote;
}

/*
================
SingItLogic::GetPlayerPitch

Returns the player's currently sung pitch, or the target MIDI note when cheat mode is active
================
*/
const float SingItLogic::GetPlayerPitch(const unsigned int playerIdx) const
{
    if (Frontend::g_FE->GetGameIO()->m_in.m_cheatMode)
    {
        return GetTargetMidiNote(*m_players[playerIdx]);
    }
    else
    {
        return m_players[playerIdx]->GetCurrentlySungNote();
    }
}

/*
================
SingItLogic::GetPlayerTarget
================
*/
const char SingItLogic::GetPlayerTarget(const unsigned int playerIdx) const
{
    return GetTargetMidiNote(*m_players[playerIdx]);
}

/*
================
SingItLogic::GetPlayerScore
================
*/
const unsigned int SingItLogic::GetPlayerScore(const unsigned int playerIdx) const
{
    return m_players[playerIdx]->GetScoreKeeper()->GetScore();
}

/*
================
SingItLogic::GetPlayerBonusScore
================
*/
const unsigned int SingItLogic::GetPlayerBonusScore(const unsigned int playerIdx) const
{
    return m_players[playerIdx]->GetScoreKeeper()->GetBonusScore();
}

/*
================
SingItLogic::GetPlayerMultiplier
================
*/
const int SingItLogic::GetPlayerMultiplier(const unsigned int playerIdx) const
{
    return m_players[playerIdx]->GetScoreKeeper()->GetMultiplier();
}

/*
================
SingItLogic::GetPlayerMultiplierScore
================
*/
const void SingItLogic::GetPlayerMultiplierScore(const unsigned int playerIdx, float *multiplier_Scores) const
{
    m_players[playerIdx]->GetScoreKeeper()->GetMultiplierScores(multiplier_Scores);
}

/*
================
SingItLogic::GetPlayerLenience
================
*/
const float SingItLogic::GetPlayerLenience(const unsigned int playerIdx) const
{
    return m_players[playerIdx]->GetLenience();
}

/*
================
SingItLogic::GetTime
================
*/
const float SingItLogic::GetTime() const
{
    return m_timer;
}

/*
================
SingItLogic::GetPlayer

Returns the player at the given index, or NULL if the index is out of range
================
*/
const Player *SingItLogic::GetPlayer(const unsigned int playerIdex) const
{
    if (playerIdex >= m_players.size())
    {
        return NULL;
    }
    else
    {
        return m_players[playerIdex];
    }
}

/*
================
SingItLogic::GetPlayerPitchHistory
================
*/
PitchHistory *SingItLogic::GetPlayerPitchHistory(const unsigned int playerIdx) const
{
    return m_players[playerIdx]->GetPitchHistory();
}

/*
================
SingItLogic::GetPlayerPitchDetector
================
*/
const PitchDetection *SingItLogic::GetPlayerPitchDetector(const unsigned int playerIdx) const
{
    return m_players[playerIdx]->GetPitchDetector();
}

/*
================
SingItLogic::FillVectorWithNotes

Copies the notes from the player's pitch history that fall within their current song page into out
================
*/
void SingItLogic::FillVectorWithNotes(std::vector<SongData::Note> &out, const unsigned int playerIdx)
{
    SongData::Song *song = GetSongData(playerIdx);
    SongData::Page page(song->m_pages[CurrentPageIdx(playerIdx)]);
    float startTime = page.GetStartTime();
    float endTime = page.GetEndTime();
    PitchHistory *hist = m_players[playerIdx]->GetPitchHistory();
    hist->FillVectorWithNotes(out, startTime, endTime);
}

/*
================
SingItLogic::IsOver
================
*/
const bool SingItLogic::IsOver() const
{
    return m_gameOver;
}

/*
================
SingItLogic::LoadSettings

Loads settings from a Lua file: the player's lenience and number of pages per multiplier, and the logic's score total,
caret damping and percentages needed per multiplier
================
*/
void SingItLogic::LoadSettings(Player &player, const std::string &filename)
{
    LuaWrapper lua;
    LoadLua(&lua, filename.c_str());
    lua.PushGlobalTable("settings");
    if (lua.FieldExists("lenience"))
    {
        float lenience = lua.GetNumberField("lenience");
        player.SetLenience(lenience);
    }
    if (lua.FieldExists("score_total"))
    {
        m_scoreTotal = lua.GetNumberField("score_total");
    }
    if (lua.FieldExists("damping"))
    {
        m_caretDamping = lua.GetNumberField("damping");
    }
    if (lua.FieldExists("MultiplierSettings"))
    {
        lua.PushTableField("MultiplierSettings");
        m_multiplier_level_2 = lua.GetNumberField("multiplier_level_2");
        m_multiplier_level_3 = lua.GetNumberField("multiplier_level_3");
        m_multiplier_level_4 = lua.GetNumberField("multiplier_level_4");
        int num_pages_2x = lua.GetNumberField("num_pages_for_2x_multiplier");
        int num_pages_3x = lua.GetNumberField("num_pages_for_3x_multiplier");
        int num_pages_4x = lua.GetNumberField("num_pages_for_4x_multiplier");
        player.GetScoreKeeper()->SetNumberPagesForLevels(num_pages_2x, num_pages_3x, num_pages_4x);
        lua.Pop();
    }
    lua.Pop();
}

/*
================
SingItLogic::UpdateGameTimer

Syncs the song timer to the video playback position, then updates each player's multiplier and current note and page position
================
*/
void SingItLogic::UpdateGameTimer()
{
    if (m_Params.m_video != NULL && *m_Params.m_video != NULL)
    {
        const Video *video = *m_Params.m_video;
        const float time_now = video->GetVideoTime();
        if (time_now >= 0.0f)
        {
            m_timer = time_now;
        }
        else
        {
            m_timer = 0.0f;
        }
    }
    for (unsigned int i = 0; i < m_playerCount; i++)
    {
        if (Frontend::g_FE->GetGameIO()->m_in.m_gameMode != GameInput::kAcademy)
        {
            CheckPlayerMultiplier(*m_players[i]);
        }
        DetermineCurrentPosition(i);
    }
}

/*
================
SingItLogic::DetermineCurrentPosition

Advances a player's current note and page as the song timer passes note end times, and updates duet microphone handovers
================
*/
void SingItLogic::DetermineCurrentPosition(const unsigned int playerIdx)
{
    ASSERT(431, playerIdx < m_playerCount);
    ASSERT(432, m_playerCount == m_players.size());
    SongData::Song *songData = m_players[playerIdx]->GetSongData();
    unsigned int currentNote = m_players[playerIdx]->GetCurrentNote();
    unsigned int currentPage = m_players[playerIdx]->GetCurrentPage();
    ASSERT(438, currentPage < songData->m_pages.size());
    const SongData::Page &page = songData->m_pages[currentPage];
    const unsigned int MAX_SENSIBLE_CURRENT_NOTE = 100;
    ASSERT(441, currentNote < MAX_SENSIBLE_CURRENT_NOTE);
    ASSERT(442, currentNote < page.m_notes.size());
    const SongData::Note &note = page.m_notes.at(currentNote);
    bool okToTurnPage = true;
    unsigned int numberOfPages = songData->m_pages.size();
    bool lastpage = currentPage == numberOfPages - 1;
    bool firstpage = currentPage == 0;
    if (!lastpage)
    {
        if (page.m_notes.size() != 0)
        {
            ASSERT(457, !page.m_notes.empty());
            float thisPagesEndNoteTime = page.m_notes.back().GetEndTime();
            ASSERT(460, currentPage <= songData->m_pages.size() -2);
            SongData::Page nextPage(songData->m_pages[currentPage + 1]);
            ASSERT(462, !nextPage.m_notes.empty());
            SongData::Note nextPageStartNote(nextPage.m_notes.front());
            float nextPagesFirstNoteStartTime = nextPageStartNote.GetStartTime();
            float timeToTurn = (nextPagesFirstNoteStartTime - thisPagesEndNoteTime) * 0.5f;
            zoeMath::Clamp(timeToTurn, 0.0f, 1.0f);
            float approxTurnPageTime = thisPagesEndNoteTime + timeToTurn;
            if (m_timer < approxTurnPageTime)
            {
                okToTurnPage = false;
            }
        }
    }
    if (m_timer >= note.GetEndTime())
    {
        if (currentNote < page.m_notes.size() - 1)
        {
            m_players[playerIdx]->SetCurrentNote(++currentNote);
        }
        if (currentNote >= page.m_notes.size() - 1 && okToTurnPage)
        {
            GoToNextPage(playerIdx);
        }
    }
    if (Frontend::g_FE->GetGameInput()->m_gameMode == GameInput::kSingleMicDuet)
    {
        UpdateMicHandoverInfo();
    }
}

/*
================
SingItLogic::GoToNextPage

Records the completed page's accuracy and advances the player to the next page or ends the song.
From the last page but one on, the multiplier is cleared, which adds the bonus to the score.
================
*/
void SingItLogic::GoToNextPage(const unsigned int playerIdx)
{
    SongData::Song *songData = m_players[playerIdx]->GetSongData();
    unsigned int currentPage = m_players[playerIdx]->GetCurrentPage();
    m_players[playerIdx]->SetHitPageMultiplier(false);
    m_players[playerIdx]->SetMissedPageMultiplier(false);
    bool emptyPage = false;
    const float pagePercentage = CalculatePagePercentage(*m_players[playerIdx], emptyPage);
    if (!emptyPage)
    {
        m_players[playerIdx]->GetScoreKeeper()->PercentageForPage(currentPage, pagePercentage);
    }
    if (currentPage + 1 >= songData->m_pages.size() - 1)
    {
        m_players[playerIdx]->SetMissedPageMultiplier(true);
        m_players[playerIdx]->GetScoreKeeper()->ClearMultiplier();
    }
    if (currentPage + 1 >= songData->m_pages.size())
    {
        m_gameOver = true;
    }
    else
    {
        currentPage++;
        m_players[playerIdx]->SetCurrentPage(currentPage);
        Player::PlayerMicHolder micHolder = songData->m_pages[currentPage].GetMicrophone();
        m_players[playerIdx]->SetCurrentMicrophone(micHolder);
    }
    m_players[playerIdx]->SetCurrentNote(0);
}

/*
================
SingItLogic::ClearPlayers

Deletes all active players and empties the player list
================
*/
void SingItLogic::ClearPlayers()
{
    std::vector<Player*>::iterator i;
    for (i = m_players.begin(); i != m_players.end(); ++i)
    {
        delete *i;
    }
    m_players.clear();
}

/*
================
SingItLogic::CalculatePagePercentage

Returns the percentage of singable note time the player hit on their current page, setting emptyPage if the page has no singable notes
================
*/
const float SingItLogic::CalculatePagePercentage(Player &player, bool &emptyPage)
{
    SongData::Page *currentPage = &player.GetSongData()->m_pages[player.GetCurrentPage()];
    float totalLengthOfNotesOnPage = 0.0f;
    std::vector<SongData::Note>::iterator i;
    for (i = currentPage->m_notes.begin(); i != currentPage->m_notes.end(); ++i)
    {
        // Note 36 isn't sung. SongLoader::Load takes its lyric and its length away.
        if (i->GetNote() != 36.0f)
        {
            totalLengthOfNotesOnPage += (i->GetEndTime() - i->GetStartTime());
        }
    }
    float lengthOfNotesHitOnPage = player.GetPitchHistory()->CalculateLengthOfHitNotes(currentPage);
    float pagePercentage = 0.0f;
    if (totalLengthOfNotesOnPage > 0.0f)
    {
        pagePercentage = lengthOfNotesHitOnPage / totalLengthOfNotesOnPage * 100.0f;
    }
    else
    {
        emptyPage = true;
    }
    return pagePercentage;
}

/*
================
SingItLogic::CheckPlayerMultiplier

Adds a page to the player's chain once per page when its accuracy reaches the next level.
After the page ends, accuracy below the current level's minimum clears the chain and resets the multiplier to 1x.
Accuracy between the two thresholds clears only the chain. Spoken pages and pages without singable notes are left out.
================
*/
void SingItLogic::CheckPlayerMultiplier(Player &player)
{
    SongData::Page *currentPage = &player.GetSongData()->m_pages[player.GetCurrentPage()];
    if (currentPage->GetSpoken())
    {
        return;
    }
    bool emptyPage = false;
    float pagePercentage = CalculatePagePercentage(player, emptyPage);
    if (emptyPage == true)
    {
        return;
    }
    float pageEndTime = currentPage->GetEndTime();
    int minNeeded = 0;
    int scoreNeededForNextLevel = 0;
    switch (player.GetScoreKeeper()->GetMultiplier())
    {
    case 1:
        minNeeded = 0;
        scoreNeededForNextLevel = m_multiplier_level_2;
        break;
    case 2:
        minNeeded = m_multiplier_level_2;
        scoreNeededForNextLevel = m_multiplier_level_3;
        break;
    case 3:
        minNeeded = m_multiplier_level_3;
        scoreNeededForNextLevel = m_multiplier_level_4;
        break;
    case 4:
        minNeeded = m_multiplier_level_4;
        scoreNeededForNextLevel = 100000;
        break;
    default:
        zoePrintf("If you're reaching here something is wrong with multiplier value \n");
        ASSERT(654, 0);
    }
    if (pagePercentage >= scoreNeededForNextLevel && !player.GetHitPageMultiplier() && !player.GetMissedPageMultiplier())
    {
        player.GetScoreKeeper()->IncreaseNumberOfPagesInChain();
        player.SetHitPageMultiplier(true);
    }
    else if (pagePercentage < minNeeded && m_timer > pageEndTime)
    {
        player.GetScoreKeeper()->ClearNumberOfPagesInChain();
        player.GetScoreKeeper()->ClearMultiplier();
        player.SetMissedPageMultiplier(true);
    }
    else if (pagePercentage >= minNeeded && pagePercentage < scoreNeededForNextLevel && m_timer > pageEndTime)
    {
        player.GetScoreKeeper()->ClearNumberOfPagesInChain();
    }
}

/*
================
SingItLogic::ScorePlayer

Scores the player's current sung pitch against the active target note after octave folding, and records the target note in their pitch history
================
*/
void SingItLogic::ScorePlayer(Player &player)
{
    unsigned int currentPage = player.GetCurrentPage();
    const SongData::Note *const targetNote = GetTargetNote(player);
    bool hit = false;
    // Note 36 isn't sung, nor is anything below it. SongLoader::Load takes its lyric and its length away.
    if (targetNote != NULL && targetNote->GetNote() >= 37)
    {
        float target = targetNote->GetNote();
        float singing = 0.0f;
        float difference = 0.0f;
        bool spoken = player.GetSongData()->m_pages[currentPage].GetSpoken();
        if (!Frontend::g_FE->GetGameIO()->m_in.m_cheatMode)
        {
            singing = player.GetCurrentlySungNote();
        }
        else
        {
            singing = target;
        }
        if (!spoken && singing > 0.0f && target != 0.0f)
        {
            float lowestPitch = target - 6.0f;
            float highestPitch = target + 6.0f;
            while (singing < lowestPitch)
            {
                singing += 12.0f;
            }
            while (singing > highestPitch)
            {
                singing -= 12.0f;
            }
            difference = fabs(singing - target);
            if (difference <= player.GetLenience())
            {
                player.GetScoreKeeper()->ScoreNote(GetPrevFrameTime());
                hit = true;
            }
        }
        m_target = target;
        m_singing = singing;
        m_difference = difference;
        m_hit = hit;
    }
    SongData::Song *song = player.GetSongData();
    SongData::Page page(song->m_pages[currentPage]);
    float startTime = page.GetStartTime();
    float length = page.GetPageTime();
    if (targetNote != NULL)
    {
        SongRenderer::Bar renderableBar = SongRenderer::SongConverter::ToRenderableBar(
            *targetNote, startTime, length, song->GetLowestNote(), song->GetHighestNote(),
            Frontend::g_FE->GetGameIO()->m_in.m_difficultyLevel[player.GetPlayerNumber()], player.GetLenience());
        player.GetPitchHistory()->InputTarget(m_timer, hit, targetNote, &renderableBar);
    }
    else
    {
        player.GetPitchHistory()->InputTarget(m_timer, hit, targetNote, NULL);
    }
}

/*
================
SingItLogic::RenderDebugNoteInfo

Draws a debug text overlay showing the last scored target pitch, adjusted sung pitch, pitch difference and hit state
================
*/
void SingItLogic::RenderDebugNoteInfo() const
{
    char buf[128];
    zoeFont::Font f;
    f.SetSize(40.0f);
    f.SetColor(0xFFFFFFFF);
    sprintf(buf, "Target: %2f, Adjusted Pitch: %2f, Difference: %2f, Hit: %s",
        m_target, m_singing, m_difference, m_hit ? "TRUE" : "FALSE");
    zoeFont::PrintText(0.0f, 524.0f, 0.0f, 1707.0f, 100.0f, buf, &f, zoeFont::CENTER_X_ALIGN);
}

/*
================
SingItLogic::GetTargetMidiNote

Returns the MIDI note number of the player's active target note, or 0 if no note is active
================
*/
const char SingItLogic::GetTargetMidiNote(const Player &player) const
{
    const SongData::Note *const note = GetTargetNote(player);
    if (note != NULL)
    {
        return note->GetNote();
    }
    else
    {
        return 0;
    }
}

/*
================
SingItLogic::GetTargetNote

Returns the player's active target note at the current song time, or NULL outside a singable note
================
*/
const SongData::Note *const SingItLogic::GetTargetNote(const Player &player) const
{
    SongData::Song *songData = player.GetSongData();
    unsigned int currentPage = player.GetCurrentPage();
    if (currentPage < songData->m_pages.size())
    {
        const SongData::Page &page = songData->m_pages[currentPage];
        unsigned int currentNote = player.GetCurrentNote();
        if (currentNote < page.m_notes.size())
        {
            const SongData::Note *note = &page.m_notes[currentNote];
            // Note 36 isn't sung. SongLoader::Load takes its lyric and its length away.
            if (note->GetStartTime() < m_timer && note->GetEndTime() > m_timer && note->GetNote() != 36)
            {
                return note;
            }
        }
    }
    return NULL;
}

/*
================
SingItLogic::MicHandoverEvent
================
*/
bool SingItLogic::MicHandoverEvent()
{
    return m_players[0]->GetMicHandoverEvent();
}

/*
================
SingItLogic::GetMicHolder
================
*/
int SingItLogic::GetMicHolder()
{
    return m_players[0]->GetCurrentMicrophone();
}

/*
================
SingItLogic::QueryMicHandoverInfo

Writes the previous and next duet microphone handover times and the upcoming player ID into the output parameters
================
*/
void SingItLogic::QueryMicHandoverInfo(float &previousHandover, float &nextHandover, int &nextHandoverPlayerID) const
{
    previousHandover = m_lastHandover;
    nextHandover = m_nextHandover;
    nextHandoverPlayerID = m_nextMicHolder;
}

/*
================
SingItLogic::UpdateMicHandoverInfo

Updates the last and next microphone handover times and upcoming player ID when playback reaches the next holder's page
================
*/
void SingItLogic::UpdateMicHandoverInfo()
{
    SongData::Song *song = m_players[0]->GetSongData();
    unsigned int pageIdx = m_players[0]->GetCurrentPage();
    if (song->m_pages[pageIdx].GetMicrophone() == m_nextMicHolder + 1)
    {
        m_lastHandover = song->m_pages[pageIdx].GetStartTime();
        for (unsigned int i = pageIdx; i < song->m_pages.size(); i++)
        {
            if (song->m_pages[i].GetMicrophone() != m_nextMicHolder + 1)
            {
                m_nextHandover = song->m_pages[i].GetStartTime();
                m_nextMicHolder = song->m_pages[i].GetMicrophone() - 1;
                return;
            }
        }
        m_nextMicHolder = -1;
        m_nextHandover = song->m_pages.back().GetEndTime();
    }
}

/*
================
SingItLogic::GetDuetMode
================
*/
int SingItLogic::GetDuetMode()
{
    return m_DuetMode;
}
