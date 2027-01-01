// Player.cpp -- a singing player's song data, pitch tracking, score keeper, and microphone state

#include "game.h"
#include "zoeMath.h"

/*
================
Player::Player

Creates the pitch detector, pitch history, and score keeper for a player.
Sets the total song score to 1,000,000 and starts with player 1 holding the microphone.
================
*/
Player::Player(const unsigned int playerNumber)
    : m_playerNumber(playerNumber),
      m_songData(NULL),
      m_pitchDetector(NULL),
      m_pitchHistory(NULL),
      m_scoreKeeper(NULL),
      m_currentPage(0),
      m_currentNote(0),
      m_lenience(0.0f),
      m_currentlySungNote(0.0f),
      m_hit_page_multiplier(false),
      m_missed_page_multiplier(false),
      m_framesSinceLastGoodNote(0),
      m_lastGoodNote(0.0f),
      m_lastGoodFrequency(0.0f),
      m_scoreTotal(1000000)
{
    m_pitchDetector = new PitchDetection(playerNumber);
    m_pitchHistory = new PitchHistory;
    m_scoreKeeper = new ScoreKeeper;
    m_microphoneHolder = PlayerMicHolder_Player1;
}

/*
================
Player::~Player

Frees the player's score keeper, pitch history, pitch detector, and loaded song data
================
*/
Player::~Player()
{
    delete m_scoreKeeper;
    m_scoreKeeper = NULL;
    delete m_pitchHistory;
    m_pitchHistory = NULL;
    delete m_pitchDetector;
    m_pitchDetector = NULL;
    delete m_songData;
    m_songData = NULL;
}

/*
================
Player::LoadSongData

Loads the song XML into a new song, updates its note range, and computes the score per second.
In duet mode the player's share of the score total is halved.
================
*/
void Player::LoadSongData(const std::string &songXMLFilename, const bool isDuetMode)
{
    SongData::SongLoader l;
    m_songData = new SongData::Song;
    l.Load(songXMLFilename, m_songData);
    m_songData->UpdateNoteRange();
    CalculateScorePerNote(isDuetMode ? m_scoreTotal / 2 : m_scoreTotal);
}

/*
================
Player::Update

Runs pitch detection against the target MIDI note's frequency, falling back to 440 Hz when there is no target note.
Updates the player's currently sung note and records it in the pitch history.
================
*/
void Player::Update(const unsigned int targetNote)
{
    float targetFreq = 0.0f;
    if (targetNote == 0)
    {
        targetFreq = 440.0f;
    }
    else
    {
        targetFreq = StaticSingleton<MidiInfo>::Instance().GetFrequency(targetNote);
    }
    TextProfilerStartTimer();
    m_pitchDetector->Update(targetFreq);
    TextProfilerStopTimer("Pitch Detection");
    UpdateCurrentlySungNote();
    m_pitchHistory->InputSample(m_currentlySungNote);
}

/*
================
Player::GetSongData
================
*/
SongData::Song *Player::GetSongData() const
{
    return m_songData;
}

/*
================
Player::GetPitchDetector
================
*/
PitchDetection *Player::GetPitchDetector() const
{
    return m_pitchDetector;
}

/*
================
Player::GetPitchHistory
================
*/
PitchHistory *Player::GetPitchHistory() const
{
    return m_pitchHistory;
}

/*
================
Player::GetScoreKeeper
================
*/
ScoreKeeper *Player::GetScoreKeeper() const
{
    return m_scoreKeeper;
}

/*
================
Player::GetCurrentPage
================
*/
const unsigned int Player::GetCurrentPage() const
{
    return m_currentPage;
}

/*
================
Player::SetCurrentPage
================
*/
void Player::SetCurrentPage(const unsigned int page)
{
    m_currentPage = page;
}

/*
================
Player::GetCurrentNote
================
*/
const unsigned int Player::GetCurrentNote() const
{
    return m_currentNote;
}

/*
================
Player::SetCurrentNote
================
*/
void Player::SetCurrentNote(const unsigned int note)
{
    m_currentNote = note;
}

/*
================
Player::GetLenience
================
*/
const float Player::GetLenience() const
{
    return m_lenience;
}

/*
================
Player::SetLenience
================
*/
void Player::SetLenience(const float lenience)
{
    m_lenience = lenience;
}

/*
================
Player::GetHitPageMultiplier
================
*/
bool Player::GetHitPageMultiplier() const
{
    return m_hit_page_multiplier;
}

/*
================
Player::SetHitPageMultiplier
================
*/
void Player::SetHitPageMultiplier(bool hit_page_multiplier)
{
    m_hit_page_multiplier = hit_page_multiplier;
}

/*
================
Player::GetMissedPageMultiplier
================
*/
bool Player::GetMissedPageMultiplier() const
{
    return m_missed_page_multiplier;
}

/*
================
Player::SetMissedPageMultiplier
================
*/
void Player::SetMissedPageMultiplier(bool missed_page_multiplier)
{
    m_missed_page_multiplier = missed_page_multiplier;
}

/*
================
Player::GetCurrentlySungNote
================
*/
const float Player::GetCurrentlySungNote() const
{
    return m_currentlySungNote;
}

/*
================
Player::UpdateCurrentlySungNote

Updates the currently sung MIDI note from the latest detected pitch when it falls within the valid MIDI frequency range.
Holds the last valid note for up to 4 frames without a valid pitch before clearing it to zero.
================
*/
void Player::UpdateCurrentlySungNote()
{
    float frequency = m_pitchDetector->GetCurrentFrequency();
    if (StaticSingleton<MidiInfo>::Instance().GetMidiNoteMin()->GetFrequency() <= frequency
        && frequency <= StaticSingleton<MidiInfo>::Instance().GetMidiNoteMax()->GetFrequency())
    {
        float midiNote = m_pitchDetector->GetCurrentMidiNote();
        if (midiNote != 0.0f)
        {
            m_framesSinceLastGoodNote = 0;
            m_lastGoodNote = midiNote;
            m_lastGoodFrequency = frequency;
            m_currentlySungNote = midiNote;
            return;
        }
    }
    m_framesSinceLastGoodNote++;
    if (m_framesSinceLastGoodNote < 5)
    {
        m_currentlySungNote = m_lastGoodNote;
    }
    else
    {
        m_currentlySungNote = 0.0f;
    }
}

/*
================
Player::CalculateScorePerNote

Sums the duration of all non-spoken notes with a MIDI pitch of 37 or higher across the song.
Sets the score keeper's points per second so that totalNoteScore is spread evenly over that singing time.
================
*/
void Player::CalculateScorePerNote(const unsigned int totalNoteScore)
{
    float singingTime = 0.0f;
    float noteLength;
    std::vector<SongData::Note>::iterator note;
    std::vector<SongData::Page>::iterator page;
    page = m_songData->m_pages.begin();
    while (page != m_songData->m_pages.end())
    {
        if (!page->GetSpoken())
        {
            note = page->m_notes.begin();
            while (note != page->m_notes.end())
            {
                if (note->GetNote() >= 37)
                {
                    noteLength = note->GetEndTime() - note->GetStartTime();
                    singingTime += noteLength;
                }
                ++note;
            }
        }
        ++page;
    }
    m_scoreKeeper->SetScorePerSecond(totalNoteScore / singingTime);
}

/*
================
Player::SetCurrentMicrophone

Updates who holds the microphone and flags a handover event when the holder changes.
Ignores PlayerMicHolder_NOP and clears the handover flag when no change occurs.
================
*/
void Player::SetCurrentMicrophone(Player::PlayerMicHolder micHolder)
{
    m_micHandoverEvent = false;
    if (micHolder == PlayerMicHolder_NOP)
    {
        return;
    }
    if (m_microphoneHolder == micHolder)
    {
        return;
    }
    m_micHandoverEvent = true;
    m_microphoneHolder = micHolder;
}

/*
================
Player::GetMicHandoverEvent
================
*/
bool Player::GetMicHandoverEvent()
{
    return m_micHandoverEvent;
}

/*
================
Player::GetCurrentMicrophone
================
*/
Player::PlayerMicHolder Player::GetCurrentMicrophone()
{
    return m_microphoneHolder;
}
