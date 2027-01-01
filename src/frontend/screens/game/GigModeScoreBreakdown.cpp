// GigModeScoreBreakdown.cpp -- end-of-gig screen showing each song's score and rolling up player totals

#include "game.h"
#include "zoeMath.h"

static unsigned int RED = Frontend::RED_MASK | Frontend::ALPHA_MASK;

namespace Frontend
{
/*
================
GigModeScoreBreakdown::GigModeScoreBreakdown

Configures the gig score breakdown screen with its scene script, transition times, default next screen, and per-track reveal delay
================
*/
GigModeScoreBreakdown::GigModeScoreBreakdown(const std::string &name)
{
    m_name = name;
    m_transitionOnTime = 0.3f;
    m_transitionOffTime = 0.3f;
    m_worldHelper.m_scriptName = "scripts/gigscore.lua";
    m_nextScreen = "MainMenu";
    scoreTransInTime = 0.5f;
}

/*
================
GigModeScoreBreakdown::~GigModeScoreBreakdown
================
*/
GigModeScoreBreakdown::~GigModeScoreBreakdown()
{
}

/*
================
GigModeScoreBreakdown::UpdateInput

On Go, sets the controller sleep time to 5, starts the transition, enables the background and requests the exit sound
================
*/
void GigModeScoreBreakdown::UpdateInput()
{
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        if (pad->IsPressed(zoePad::Pad::kGo, 0))
        {
            zoePad::PadManager::SetAutoSleepTime(5);
            TransitionTo(m_nextScreen);
            g_FE->SetDrawBackground(true);
            Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent(kFrontEndSoundScoreTableShrinking);
            if (pEvent != NULL)
            {
                StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
            }
        }
    }
}

/*
================
GigModeScoreBreakdown::UpdateActive

Counts each player's displayed total score up toward their final gig score and triggers the timed reveal animation for each track played.
Plays the score tick sound while player 1's total is still counting and the track sound as each song's score appears.
================
*/
void GigModeScoreBreakdown::UpdateActive(const float elapsed)
{
    Screen::UpdateActive(elapsed);
    if (p1_scoreIter < p1_totalScore)
    {
        p1_scoreIter += (int) (p1_scorePerSec * elapsed);
        sprintf(buffer, "%d", p1_scoreIter);
        p1totalScoreText->m_text = std::string(buffer);
        PlaySound(kFrontEndSound_Basic_Score);
    }
    else
    {
        sprintf(buffer, "%d", p1_totalScore);
        p1totalScoreText->m_text = std::string(buffer);
    }
    if (p2_scoreIter < p2_totalScore)
    {
        p2_scoreIter += (int) (p2_scorePerSec * elapsed);
        sprintf(buffer, "%d", p2_scoreIter);
        p2totalScoreText->m_text = std::string(buffer);
    }
    else
    {
        sprintf(buffer, "%d", p2_totalScore);
        p2totalScoreText->m_text = std::string(buffer);
    }
    scoreTransInIter += elapsed;
    for (int i = 0; i < i_tracksPlayed; i++)
    {
        if (scoreTransInIter >= scoreTransInTime * (i + 1) && !scoreTransIn[i])
        {
            sprintf(buffer, "Score%dIn", i + 1);
            m_worldHelper.RunGlSceneScript(buffer);
            scoreTransIn[i] = true;
            PlaySound(kFrontEndSound_Gig_Track);
        }
    }
}

/*
================
GigModeScoreBreakdown::Draw
================
*/
void GigModeScoreBreakdown::Draw()
{
    Screen::Draw();
}

/*
================
GigModeScoreBreakdown::OnEnter

Sets up the gig score breakdown screen for solo or duet play, updates the gig mode profile flag, and fills in each track's title, artist, and scores.
Plays the score table sound, hides unused song rows, and computes how fast each player's total score rolls up.
================
*/
void GigModeScoreBreakdown::OnEnter()
{
    Screen::OnEnter();
    Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent(kFrontEndSoundScoreTableExpanding);
    if (pEvent != NULL)
    {
        StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
    }
    g_FE->UseVideoBackground();
    g_FE->SetDrawBackground(true);
    int i;
    glScene::Text *trackText;
    glScene::Text *tempText;
    int p1song_scores[5];
    int p2song_scores[5];
    p1_totalScore = 0;
    p1_scoreIter = 0;
    p2_totalScore = 0;
    p2_scoreIter = 0;
    scoreTransInIter = 0.0f;
    bool twoScoreBoards = false;
    switch (g_FE->GetGameIO()->m_in.m_gameMode)
    {
    case GameInput::kSingle:
        break;
    case GameInput::kDuet:
        twoScoreBoards = true;
        break;
    default:
        break;
    }
    if (twoScoreBoards == true)
    {
        Profile_Space::getProfile()->SetCompleteSetInGigModeDuet();
    }
    else
    {
        Profile_Space::getProfile()->SetCompleteSetInGigModeSolo();
    }
    if (twoScoreBoards)
    {
        glScene::NodeGroup *temp = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_bgcomponents");
        ASSERT(184, temp);
        temp->m_visible = false;
        temp = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP2_bgcomponents");
        ASSERT(189, temp);
        temp->m_visible = true;
        temp = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_seperator");
        ASSERT(194, temp);
        temp->m_scale.SetX(1.56f);
        temp = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_totalscorebg");
        ASSERT(198, temp);
        temp->m_scale.SetX(1.58f);
        temp = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_scores");
        ASSERT(203, temp);
        temp->m_scale.SetX(-1.0f);
        temp->m_position.SetX(1480.0f);
        for (i = 1; i < 6; i++)
        {
            sprintf(buffer, "FINALSCOREP1_scoreListing%d_score", i);
            tempText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, buffer);
            ASSERT(211, tempText);
            tempText->m_scale.SetX(-1.0f);
        }
        temp = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_trackcomponents");
        ASSERT(217, temp);
        temp->m_position.SetX(137.5f);
        temp = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_totalscoreStatic");
        ASSERT(221, temp);
        temp->m_position.SetX(877.5f);
        temp = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_totalscore");
        ASSERT(226, temp);
        temp->m_position.SetX(550.0f);
        temp = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_name");
        ASSERT(230, temp);
        temp->m_position.SetX(560.0f);
        temp = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_namebarfront");
        ASSERT(234, temp);
        temp->m_position.SetX(560.0f);
        temp = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP2_scores");
        ASSERT(239, temp);
        temp->m_visible = true;
        temp = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP2_frontcomponents");
        ASSERT(243, temp);
        temp->m_visible = true;
    }
    for (i = 0; i < 5; i++)
    {
        scoreTransIn[i] = false;
    }
    i_tracksPlayed = TrackHighScoresAction::GetTrackedScoresCount(0);
    Score scr;
    for (i = 0; i < 5; i++)
    {
        if (i < (int) TrackHighScoresAction::GetTrackedScoresCount(0))
        {
            scr = TrackHighScoresAction::GetTrackedScore(0, i);
        }
        sprintf(buffer, "FINALSCOREP1_trackListing%d_track", i + 1);
        trackText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, buffer);
        ASSERT(262, trackText);
        if (i < (int) TrackHighScoresAction::GetTrackedScoresCount(0))
        {
            trackText->m_text = g_contentPack->GetSong(scr.GetSongId())->GetName();
        }
        else
        {
            trackText->m_visible = false;
        }
        sprintf(buffer, "FINALSCOREP1_trackListing%d_artist", i + 1);
        trackText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, buffer);
        ASSERT(277, trackText);
        if (i < (int) TrackHighScoresAction::GetTrackedScoresCount(0))
        {
            trackText->m_text = g_contentPack->GetSong(scr.GetSongId())->GetArtist()->GetName();
        }
        else
        {
            trackText->m_visible = false;
        }
        sprintf(buffer, "FINALSCOREP1_scoreListing%d_score", i + 1);
        trackText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, buffer);
        ASSERT(292, trackText);
        if (i < (int) TrackHighScoresAction::GetTrackedScoresCount(0))
        {
            p1song_scores[i] = scr.GetTotal();
            p1_totalScore += p1song_scores[i];
            sprintf(buffer, "%d", p1song_scores[i]);
            trackText->m_text = std::string(buffer);
        }
        else
        {
            p1song_scores[i] = 0;
            trackText->m_visible = false;
            sprintf(buffer, "FINALSCOREP1_scoreListing%d", i + 1);
            glScene::NodeGroup *temp = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, buffer);
            ASSERT(311, temp);
            temp->m_visible = false;
            sprintf(buffer, "FINALSCOREP1_trackListing%d", i + 1);
            temp = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, buffer);
            ASSERT(316, temp);
            temp->m_visible = false;
        }
        // BUG: runs for all 5 slots even when fewer tracks were played, recounting the last tracked song
        int sng_id = Profile_Space::getProfile()->ContentIDToProfileID(scr.GetSongId());
        Profile_Space::getProfile()->IncrementSungCount(sng_id);
    }
    for (i = 0; i < 5; i++)
    {
        if (i < (int) TrackHighScoresAction::GetTrackedScoresCount(1))
        {
            scr = TrackHighScoresAction::GetTrackedScore(1, i);
        }
        sprintf(buffer, "FINALSCOREP2_scoreListing%d_score", i + 1);
        trackText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, buffer);
        ASSERT(334, trackText);
        if (i < (int) TrackHighScoresAction::GetTrackedScoresCount(1))
        {
            p2song_scores[i] = scr.GetTotal();
            p2_totalScore += p2song_scores[i];
            sprintf(buffer, "%d", p2song_scores[i]);
            trackText->m_text = std::string(buffer);
        }
        else
        {
            p2song_scores[i] = 0;
            trackText->m_visible = false;
            sprintf(buffer, "FINALSCOREP2_scoreListing%d", i + 1);
            glScene::NodeGroup *temp = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, buffer);
            ASSERT(352, temp);
            temp->m_visible = false;
        }
    }
    p1_scorePerSec = p1_totalScore / 2.5f;
    p2_scorePerSec = p2_totalScore / 2.5f;
    p1totalScoreText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_totalscore");
    ASSERT(363, p1totalScoreText);
    p1totalScoreText->m_text = "0";
    p2totalScoreText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP2_totalscore");
    ASSERT(369, p2totalScoreText);
    p2totalScoreText->m_text = "0";
    tempText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_name");
    ASSERT(374, tempText);
    tempText->m_text = Language::GetString(228);
    tempText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP2_name");
    ASSERT(378, tempText);
    tempText->m_text = Language::GetString(229);
    sprintf(buffer, "%d", 0);
}

/*
================
GigModeScoreBreakdown::PlaySound

Plays a one-shot sound event once and marks it as fired so later calls do nothing
================
*/
void GigModeScoreBreakdown::PlaySound(GigModeScoreBreakdown::OneFireSoundEvent *oneShotEvent)
{
    if (!oneShotEvent->m_fired)
    {
        PlaySound(oneShotEvent->m_eventId);
        oneShotEvent->m_fired = true;
    }
}

/*
================
GigModeScoreBreakdown::PlaySound

Looks up a frontend sound event by ID and plays it if present
================
*/
void GigModeScoreBreakdown::PlaySound(int kSoundIn)
{
    Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent((FrontEndSounds) kSoundIn);
    if (pEvent != NULL)
    {
        StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
    }
}

/*
================
GigModeScoreBreakdown::OnExit

Leaves the gig score breakdown screen and triggers an autosave
================
*/
void GigModeScoreBreakdown::OnExit()
{
    Screen::OnExit();
    AutoSave::Save();
}

/*
================
GigModeScoreBreakdown::UnloadAssets
================
*/
void GigModeScoreBreakdown::UnloadAssets()
{
}

/*
================
GigModeScoreBreakdown::LoadAssets
================
*/
void GigModeScoreBreakdown::LoadAssets()
{
}
}
