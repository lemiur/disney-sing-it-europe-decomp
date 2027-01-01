// HighScores.cpp -- the high-scores screen: browsing score tables and entering names for new high scores

#include "game.h"
#include "zoeMath.h"

static float gHoldCounter = 0.0f;
static float gSpeedMultiplier = 1.0f;
static int gMoveCount = 0;
static unsigned int RED = Frontend::RED_MASK | Frontend::ALPHA_MASK;

namespace Frontend
{
/*
================
HighScores::HighScores

Sets up the high-scores screen with its scene script, initial placeholder scores, and default display state.
Clears both players' highlights and pending name-entry flags, with the song-completed screen as the default exit.
================
*/
HighScores::HighScores(const std::string &name)
{
    m_name = name;
    m_transitionOnTime = 0.3f;
    m_transitionOffTime = 0.3f;
    m_worldHelper.m_scriptName = "scripts/hiscores.lua";
    for (unsigned int i = 1; i < 6; i++)
    {
        Score score;
        score.SetSongId(g_contentPack->m_songs[i]->GetID());
        score.SetTotal(i * 10000);
        m_scores.push_back(score);
    }
    for (int iplr = 0; iplr < 2; iplr++)
    {
        m_playerHighlightPos[iplr] = -1;
    }
    m_scores.sort();
    m_nextScreen = "SongCompletedScreen";
    m_DisplayMode = 1;
    m_Difficulty = GameInput::kEasy;
    for (int i = 0; i < 2; i++)
    {
        m_ScoresSubmitted[i] = false;
    }
    m_bNameSubEntryMode = false;
}

/*
================
HighScores::~HighScores
================
*/
HighScores::~HighScores()
{
}

/*
================
HighScores::UpdateInput

Skips input during name entry and on the first call afterwards. Directions scroll rows or change columns.
Go continues except when returning to BarrelSelect, and Back is disabled for TitleScreen and SongCompletedScreen.
================
*/
void HighScores::UpdateInput()
{
    if (IsInNameEntryMode())
    {
        return;
    }
    if (m_justExitedNameEntry)
    {
        m_justExitedNameEntry = false;
        return;
    }
    int ln_ScoreCount = Profile_Space::getProfile()->GetScoreTableEntryCount();
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        if (pad->IsPressed(zoePad::Pad::kGo, 0))
        {
            if (m_nextScreen != "BarrelSelect")
            {
                if (IsInsideHighlight(m_upBtnSel))
                {
                    PressUp(ln_ScoreCount);
                }
                else if (IsInsideHighlight(m_downBtnSel))
                {
                    PressDown(ln_ScoreCount);
                }
                else
                {
                    TransitionTo(m_nextScreen);
                    g_FE->SetDrawBackground(true);
                    PlaySound(kFrontEndSound_DRAW_SELECT);
                }
            }
            else
            {
                if (IsInsideHighlight(m_leftBtnSel))
                {
                    PressLeft(ln_ScoreCount);
                }
                else if (IsInsideHighlight(m_rightBtnSel))
                {
                    PressRight(ln_ScoreCount);
                }
                else if (IsInsideHighlight(m_upBtnSel))
                {
                    PressUp(ln_ScoreCount);
                }
                else if (IsInsideHighlight(m_downBtnSel))
                {
                    PressDown(ln_ScoreCount);
                }
            }
        }
        else if (pad->IsHeld(zoePad::Pad::kGo))
        {
            if (m_nextScreen == "BarrelSelect")
            {
                if (IsInsideHighlight(m_leftBtnSel))
                {
                    HoldLeft(ln_ScoreCount);
                }
                else if (IsInsideHighlight(m_rightBtnSel))
                {
                    HoldRight(ln_ScoreCount);
                }
                else if (IsInsideHighlight(m_upBtnSel))
                {
                    HoldUp(ln_ScoreCount);
                }
                else if (IsInsideHighlight(m_downBtnSel))
                {
                    HoldDown(ln_ScoreCount);
                }
            }
            else if (m_nextScreen != "BarrelSelect")
            {
                if (IsInsideHighlight(m_upBtnSel))
                {
                    HoldUp(ln_ScoreCount);
                }
                else if (IsInsideHighlight(m_downBtnSel))
                {
                    HoldDown(ln_ScoreCount);
                }
            }
        }
        else if (pad->IsPressed(zoePad::Pad::kBack, 0))
        {
            if (m_nextScreen != "TitleScreen" && m_nextScreen != "SongCompletedScreen")
            {
                TransitionBack();
                g_FE->SetDrawBackground(true);
            }
        }
        if (pad->IsPressed(zoePad::Pad::kUp, 0))
        {
            PressUp(ln_ScoreCount);
        }
        if (pad->IsHeld(zoePad::Pad::kUp))
        {
            HoldUp(ln_ScoreCount);
        }
        else
        {
            m_upBtnSel->m_color = 0xFFFFFF00;
        }
        if (pad->IsPressed(zoePad::Pad::kDown, 0))
        {
            PressDown(ln_ScoreCount);
        }
        if (pad->IsHeld(zoePad::Pad::kDown))
        {
            HoldDown(ln_ScoreCount);
        }
        else
        {
            m_downBtnSel->m_color = 0xFFFFFF00;
        }
        if (pad->IsPressed(zoePad::Pad::kRight, 0))
        {
            PressRight(ln_ScoreCount);
        }
        else
        {
            m_rightBtnSel->m_color = 0xFFFFFF00;
        }
        if (pad->IsPressed(zoePad::Pad::kLeft, 0))
        {
            PressLeft(ln_ScoreCount);
        }
        else
        {
            m_leftBtnSel->m_color = 0xFFFFFF00;
        }
    }
    if (m_leftBtnSel != NULL)
    {
        ProcessHighlight(m_leftBtnSel);
    }
    if (m_rightBtnSel != NULL)
    {
        ProcessHighlight(m_rightBtnSel);
    }
    if (m_upBtnSel != NULL)
    {
        ProcessHighlight(m_upBtnSel);
    }
    if (m_downBtnSel != NULL)
    {
        ProcessHighlight(m_downBtnSel);
    }
    ProcessRumble(pad);
}

/*
================
HighScores::UpdateActive

Updates the screen and, while a player is entering a high-score name, updates the name-entry box
================
*/
void HighScores::UpdateActive(const float elapsed)
{
    Screen::UpdateActive(elapsed);
    if (IsInNameEntryMode())
    {
        m_NameEntryMessageBox.Update(elapsed);
    }
}

/*
================
HighScores::Draw

Draws the screen, adjusts the visible score window around the highlighted entry, and updates each row's texts and highlight position.
Also draws the name-entry dialog while a player is entering a new high-score name.
================
*/
void HighScores::Draw()
{
    Screen::Draw();
    Profile_Space::Profile::ScoreTable *lp_ScoreTable = Profile_Space::getProfile()->ActiveScoreTable();
    int ln_ScoreCount = Profile_Space::getProfile()->GetScoreTableEntryCount();
    int ln_SungCount = lp_ScoreTable->TimesSung;
    char buf[128];
    buf[0] = '\0';
    char nodeName[256];
    nodeName[0] = '\0';
    glScene::Text *text;
    glScene::NodeGroup *scoreNodeHighlightBut;
    glScene::NodeGroup *scoreNodeHighlight;
    glScene::NodeGroup *scoreNode;
    glScene::NodeGroup *scoreNodeButt;
    glScene::NodeGroup *franchiseNode;
    if (m_highlightedScore + 1 == m_endPos)
    {
        if (m_endPos < ln_ScoreCount)
        {
            m_endPos++;
            m_startPos++;
            zoeMath::Clamp(m_endPos, 0, ln_ScoreCount);
            zoeMath::Clamp(m_startPos, 0, ln_ScoreCount);
        }
    }
    if (m_highlightedScore == m_startPos)
    {
        if (m_startPos > 0)
        {
            m_endPos--;
            m_startPos--;
            zoeMath::Clamp(m_endPos, 0, ln_ScoreCount);
            zoeMath::Clamp(m_startPos, 0, ln_ScoreCount);
        }
    }
    int scoreTab = 0;
    for (int i = m_startPos; i < m_endPos; i++)
    {
        Profile_Space::Profile::Score *lp_Score = &lp_ScoreTable->m_ScoreList[i][m_Difficulty];
        sprintf(nodeName, "scoreElementBut%.2d", scoreTab + 1);
        scoreNodeButt = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, nodeName);
        ASSERT(340, scoreNodeButt);
        if (i == m_highlightedScore)
        {
            sprintf(nodeName, "scoreElementHighlightBut");
            scoreNodeHighlightBut = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, nodeName);
            if (scoreNodeHighlightBut != NULL)
            {
                scoreNodeHighlightBut->m_position = scoreNodeButt->m_position;
            }
        }
        sprintf(nodeName, "scoreElement%.2d", scoreTab + 1);
        scoreNode = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, nodeName);
        ASSERT(354, scoreNode);
        if (i == m_highlightedScore)
        {
            sprintf(nodeName, "scoreElementHighlight");
            scoreNodeHighlight = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, nodeName);
            if (scoreNodeHighlight != NULL)
            {
                scoreNodeHighlight->m_position = scoreNode->m_position;
            }
        }
        sprintf(nodeName, "scorePosNumber%.2d", scoreTab + 1);
        scoreNode = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, nodeName);
        text = (glScene::Text *) scoreNode;
        if (text != NULL)
        {
            char buff[128];
            sprintf(buff, "%d", i + 1);
            text->m_text = buff;
        }
        sprintf(nodeName, "playerName%.2d", scoreTab + 1);
        scoreNode = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, nodeName);
        text = (glScene::Text *) scoreNode;
        if (text != NULL)
        {
            text->m_text = std::string(lp_ScoreTable->m_ScoreList[i][m_Difficulty].PlayerName);
        }
        sprintf(nodeName, "songName%.2d", scoreTab + 1);
        scoreNode = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, nodeName);
        text = (glScene::Text *) scoreNode;
        if (text != NULL)
        {
            int ln_SongIndex = Profile_Space::getProfile()->ProfileIDToContentIndex(lp_Score->SongID);
            std::string songName = g_contentPack->m_songs[ln_SongIndex]->GetName();
            text->m_text = songName;
        }
        sprintf(nodeName, "score%.2d", scoreTab + 1);
        scoreNode = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, nodeName);
        text = (glScene::Text *) scoreNode;
        if (text != NULL)
        {
            char buff[128];
            sprintf(buff, "%d", lp_Score->Value);
            text->m_text = buff;
        }
        sprintf(nodeName, "difficulty%.2d", scoreTab + 1);
        scoreNode = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, nodeName);
        text = (glScene::Text *) scoreNode;
        if (text != NULL)
        {
            switch (lp_Score->Difficulty)
            {
            case GameInput::kEasy:
                text->m_text = Language::GetString(Language::GetStringId("SONGSELECT_Easy"));
                break;
            case GameInput::kMedium:
                text->m_text = Language::GetString(Language::GetStringId("SONGSELECT_Normal"));
                break;
            case GameInput::kHard:
                text->m_text = Language::GetString(Language::GetStringId("SONGSELECT_Hard"));
                break;
            }
        }
        scoreTab++;
    }
    if (IsInNameEntryMode())
    {
        m_NameEntryMessageBox.Draw();
    }
}

/*
================
HighScores::SetPlayerScoreHighlight
================
*/
void HighScores::SetPlayerScoreHighlight(int playerNo, int scorePosition)
{
    m_playerHighlightPos[playerNo] = scorePosition;
}

/*
================
HighScores::PlaySound

Plays a front-end sound effect unless a player is currently entering a high-score name
================
*/
void HighScores::PlaySound(int kEventId)
{
    if (IsInNameEntryMode())
    {
        return;
    }
    Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent((FrontEndSounds) kEventId);
    if (pEvent != NULL)
    {
        StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
    }
}

/*
================
HighScores::OnEnter

Checks for pending name entry, prepares the first four rows and sets the song header. Hides the side arrows in single-table mode.
SongCompletedScreen takes precedence over the two-button prompt.
================
*/
void HighScores::OnEnter()
{
    Screen::OnEnter();
    CheckForNewScoreEntries();
    if (IsInNameEntryMode())
    {
        CheckForNewScoreEntries();
        m_NameEntryMessageBox.OnEnter();
        m_NameEntryMessageBox.SetScreenState(Screen_Active);
    }
    m_insideThisFrame = false;
    m_rumble_in = 4;
    m_selected = NULL;
    m_justExitedNameEntry = false;
    g_FE->SetDrawBackground(true);
    m_highlightedScore = 0;
    m_startPos = 0;
    m_endPos = 4;
    m_leftBtnSel = (glScene::Sprite *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "scoreTable_VertBarL_S");
    m_rightBtnSel = (glScene::Sprite *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "scoreTable_VertBarR_S");
    m_upBtnSel = (glScene::Sprite *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "scoreTable_HzBarT_S");
    m_downBtnSel = (glScene::Sprite *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "scoreTable_HzBarB_S");
    Profile_Space::Profile::ScoreTable *lp_ScoreTable = Profile_Space::getProfile()->ActiveScoreTable();
    int ln_SungCount = lp_ScoreTable->TimesSung;
    char buf[128];
    buf[0] = '\0';
    char nodeName[256];
    nodeName[0] = '\0';
    glScene::Text *text;
    glScene::NodeGroup *scoreNodeHighlightBut;
    glScene::NodeGroup *scoreNodeHighlight;
    glScene::NodeGroup *scoreNode;
    glScene::NodeGroup *scoreNodeButt;
    scoreNode = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "scoreSongNameAndCount");
    text = (glScene::Text *) scoreNode;
    if (text != NULL)
    {
        char buff[128];
        int ln_SongIndex = Profile_Space::getProfile()->ProfileIDToContentIndex(Profile_Space::getProfile()->GetActiveScoreTable());
        std::string l_SongName = g_contentPack->m_songs[ln_SongIndex]->GetName();
        if (Profile_Space::getProfile()->GetActiveScoreTable() == 0)
        {
            sprintf(buff, "%s %d", Language::GetString(Language::GetStringId("SCORE_TotalPlayedInfo")), ln_SungCount);
        }
        else
        {
            sprintf(buff, "%s - %s %d", l_SongName.c_str(), Language::GetString(Language::GetStringId("SCORE_TimesPlayedInfo")), ln_SungCount);
        }
        text->m_text = buff;
        zoeFont::Typeface *typeface;
        if (text->m_font)
        {
            typeface = text->m_font->m_typeface;
        }
        else
        {
            typeface = const_cast<zoeFont::Typeface *>(&zoeFont::DefaultTypeface());
        }
        zoeFont::Font font(*typeface, text->m_size);
        const float fullLineWidth = zoeFont::GetStringWidth(font, buff);
        const float screenCentre = g_kGameWidth * 0.5f;
        const float startPointOfLine = screenCentre - (fullLineWidth * 0.5f);
        text->m_position.SetX(startPointOfLine);
        text->m_position.SetX(screenCentre);
    }
    glScene::NodeGroup *leftRightTemp;
    if (m_DisplayMode == 0)
    {
        leftRightTemp = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "scoreTable_VertBarL_S");
        ASSERT(598, leftRightTemp);
        leftRightTemp->m_visible = false;
        leftRightTemp = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "scoreTable_VertBarR_S");
        ASSERT(601, leftRightTemp);
        leftRightTemp->m_visible = false;
        leftRightTemp = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "scoreTable_VertBarL_N");
        ASSERT(604, leftRightTemp);
        leftRightTemp->m_visible = false;
        leftRightTemp = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "scoreTable_VertBarR_N");
        ASSERT(607, leftRightTemp);
        leftRightTemp->m_visible = false;
        text = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "highscores_InfoBarOverlay");
        ASSERT(611, text);
        std::string newInfobarOverlayText;
        newInfobarOverlayText += Language::GetString(Language::GetStringId("FRONTEND_InfobarAccept"));
        newInfobarOverlayText += " ";
        newInfobarOverlayText += Language::GetString(Language::GetStringId("FRONTEND_InfobarBack"));
        text->m_text = newInfobarOverlayText;
    }
    if (m_nextScreen == "SongCompletedScreen")
    {
        glScene::Text *text = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "highscores_InfoBarOverlay");
        text->m_text = Language::GetString(Language::GetStringId("FRONTEND_InfobarAccept"));
    }
}

/*
================
HighScores::OnExit

Closes the screen and name box, clears both submission flags and replaces each pending score with a default score
================
*/
void HighScores::OnExit()
{
    Screen::OnExit();
    m_NameEntryMessageBox.OnExit();
    for (int i = 0; i < 2; i++)
    {
        m_ScoresSubmitted[i] = false;
        Profile_Space::Profile::Score zero_Score;
        memcpy(&m_SubmittedScores[i], &zero_Score, sizeof(Profile_Space::Profile::Score));
    }
}

/*
================
HighScores::UnloadAssets
================
*/
void HighScores::UnloadAssets()
{
}

/*
================
HighScores::LoadAssets
================
*/
void HighScores::LoadAssets()
{
}

/*
================
HighScores::SetTransitionToBarrelSelect

Sets the screen to return to the barrel-select menu and disables high-score name entry
================
*/
void HighScores::SetTransitionToBarrelSelect()
{
    SetNextScreen("BarrelSelect");
    m_bNameSubEntryMode = false;
}

/*
================
HighScores::SetTransitionToDefault

Sets the song-completed screen as the next screen and primes the name-entry box for new high scores
================
*/
void HighScores::SetTransitionToDefault()
{
    SetNextScreen("SongCompletedScreen");
    m_bNameSubEntryMode = true;
    m_NameEntryMessageBox.SetPrimed(true);
}

/*
================
HighScores::SetTableMode

Selects the difficulty filter and whether all score tables can be browsed or only the current one
================
*/
void HighScores::SetTableMode(int a_Difficulty, int a_AllTables)
{
    m_DisplayMode = a_AllTables;
    m_Difficulty = a_Difficulty;
}

/*
================
HighScores::SetViewedScore

Sets the first visible row of the score table from a 1-based score position
================
*/
void HighScores::SetViewedScore(int a_ViewedScore)
{
    m_startPos = a_ViewedScore != 0 ? a_ViewedScore - 1 : 0;
}

/*
================
HighScores::SubmitPlayerScore

Records a player's finished score as pending for high-score name entry and insertion
================
*/
void HighScores::SubmitPlayerScore(int an_PlayerIndex, Profile_Space::Profile::Score a_Score)
{
    // BUG: The check should accept only indices 0 and 1. It also allows 2 and negative indices into both arrays.
    if (an_PlayerIndex > 2)
    {
        ASSERT(712, 0);
    }
    m_SubmittedScores[an_PlayerIndex] = a_Score;
    m_ScoresSubmitted[an_PlayerIndex] = true;
}

/*
================
HighScores::IsInNameEntryMode

Processes at most one player per call and saves a finished entry to the profile. After player one, prepares the box for player two.
Ends name entry on a call that finds neither submission pending.
================
*/
bool HighScores::IsInNameEntryMode()
{
    if (m_bNameSubEntryMode)
    {
        if (m_ScoresSubmitted[0] == true)
        {
            if (m_NameEntryMessageBox.IsDone() == true)
            {
                Profile_Space::getProfile()->InsertScore(m_SubmittedScores[0]);
                Profile_Space::getProfile()->SetName(m_SubmittedScores[0].PlayerName);
                m_ScoresSubmitted[0] = false;
                m_NameEntryMessageBox.SetPrimed(true);
                m_NameEntryMessageBox.SetNameTarget(m_SubmittedScores[1].PlayerName);
                std::string l_title;
                l_title = Language::GetString(Language::GetStringId("FRONTEND_Player2")) + std::string(" ")
                    + Language::GetString(Language::GetStringId("PERSONALIZE_EnterName"));
                m_NameEntryMessageBox.SetTitle(l_title);
                m_NameEntryMessageBox.Highlight(0);
            }
        }
        else if (m_ScoresSubmitted[1] == true)
        {
            if (m_NameEntryMessageBox.IsDone() == true)
            {
                Profile_Space::getProfile()->InsertScore(m_SubmittedScores[1]);
                Profile_Space::getProfile()->SetPlayer2Name(m_SubmittedScores[1].PlayerName);
                m_ScoresSubmitted[1] = false;
                std::string l_title;
                l_title = Language::GetString(Language::GetStringId("FRONTEND_Player2")) + std::string(" ")
                    + Language::GetString(Language::GetStringId("PERSONALIZE_EnterName"));
                m_NameEntryMessageBox.SetTitle(l_title);
            }
        }
        else
        {
            m_bNameSubEntryMode = false;
            m_justExitedNameEntry = true;
        }
    }
    return m_bNameSubEntryMode;
}

/*
================
HighScores::SetNameTarget
================
*/
void HighScores::SetNameTarget(int an_PlayerIndex)
{
    m_NameEntryMessageBox.SetNameTarget(m_SubmittedScores[an_PlayerIndex].PlayerName);
}

/*
================
HighScores::CheckForNewScoreEntries

Drops submissions with no score position and checks whether name entry is still active. Targets the first remaining player.
================
*/
void HighScores::CheckForNewScoreEntries()
{
    if (Profile_Space::getProfile()->ScorePosition(m_SubmittedScores[0]) == 0)
    {
        m_ScoresSubmitted[0] = false;
    }
    if (Profile_Space::getProfile()->ScorePosition(m_SubmittedScores[1]) == 0)
    {
        m_ScoresSubmitted[1] = false;
    }
    m_bNameSubEntryMode = false;
    if (m_ScoresSubmitted[0] == true)
    {
        m_bNameSubEntryMode = true;
    }
    if (m_ScoresSubmitted[1] == true)
    {
        m_bNameSubEntryMode = true;
    }
    if (IsInNameEntryMode())
    {
        if (m_ScoresSubmitted[0] == true)
        {
            m_NameEntryMessageBox.SetNameTarget(m_SubmittedScores[0].PlayerName);
            std::string l_title;
            l_title = Language::GetString(Language::GetStringId("FRONTEND_Player1")) + std::string(" ")
                + Language::GetString(Language::GetStringId("PERSONALIZE_EnterName"));
            m_NameEntryMessageBox.SetTitle(l_title);
        }
        else if (m_ScoresSubmitted[1] == true)
        {
            m_NameEntryMessageBox.SetNameTarget(m_SubmittedScores[1].PlayerName);
            std::string l_title;
            l_title = Language::GetString(Language::GetStringId("FRONTEND_Player2")) + std::string(" ")
                + Language::GetString(Language::GetStringId("PERSONALIZE_EnterName"));
            m_NameEntryMessageBox.SetTitle(l_title);
        }
    }
}

/*
================
HighScores::ProcessHighlight

Does nothing
================
*/
void HighScores::ProcessHighlight(glScene::Sprite *sprite)
{
}

/*
================
HighScores::IsInsideHighlight

Always returns false
================
*/
bool HighScores::IsInsideHighlight(glScene::Sprite *sprite)
{
    return false;
}

/*
================
HighScores::ProcessRumble

Does nothing
================
*/
void HighScores::ProcessRumble(zoePad::Pad *pad)
{
}

/*
================
HighScores::PressDown

Highlights the down-scroll arrow, moves the selection one row down, and resets the hold-scroll speed.
Plays the navigation sound when the selection is not at the top or bottom entry.
================
*/
void HighScores::PressDown(int ln_ScoreCount)
{
    m_downBtnSel->m_color = 0xFFFFFFFF;
    m_highlightedScore++;
    zoeMath::Clamp(m_highlightedScore, 0, ln_ScoreCount - 1);
    gHoldCounter = 0.0f;
    gSpeedMultiplier = 1.0f;
    gMoveCount = 0;
    if (m_highlightedScore != ln_ScoreCount - 1 && m_highlightedScore != 0)
    {
        PlaySound(kFrontEndSound_DRAW_NAVIGATE);
    }
}

/*
================
HighScores::HoldDown

Keeps the down-scroll arrow highlighted and steps the selection down on a repeat timer while down is held.
Halves the repeat interval after the fourth and eighth steps, playing the navigation sound when not at either end.
================
*/
void HighScores::HoldDown(int ln_ScoreCount)
{
    m_downBtnSel->m_color = 0xFFFFFFFF;
    gHoldCounter += GetPrevFrameTime();
    if (gSpeedMultiplier * 0.25f <= gHoldCounter)
    {
        m_highlightedScore++;
        zoeMath::Clamp(m_highlightedScore, 0, ln_ScoreCount - 1);
        gMoveCount++;
        if (gMoveCount == 4 || gMoveCount == 8)
        {
            gSpeedMultiplier *= 0.5f;
        }
        gHoldCounter = 0.0f;
        if (m_highlightedScore != ln_ScoreCount - 1 && m_highlightedScore != 0)
        {
            PlaySound(kFrontEndSound_DRAW_NAVIGATE);
        }
    }
}

/*
================
HighScores::PressUp

Highlights the up-scroll arrow, moves the selection one row up, and resets the hold-scroll speed.
Plays the navigation sound when the selection is not at the top or bottom entry.
================
*/
void HighScores::PressUp(int ln_ScoreCount)
{
    m_upBtnSel->m_color = 0xFFFFFFFF;
    m_highlightedScore--;
    zoeMath::Clamp(m_highlightedScore, 0, ln_ScoreCount - 1);
    gHoldCounter = 0.0f;
    gSpeedMultiplier = 1.0f;
    gMoveCount = 0;
    if (m_highlightedScore != ln_ScoreCount - 1 && m_highlightedScore != 0)
    {
        PlaySound(kFrontEndSound_DRAW_NAVIGATE);
    }
}

/*
================
HighScores::HoldUp

Keeps the up-scroll arrow highlighted and steps the selection up on a repeat timer while up is held.
Halves the repeat interval after the fourth and eighth steps, playing the navigation sound when not at either end.
================
*/
void HighScores::HoldUp(int ln_ScoreCount)
{
    m_upBtnSel->m_color = 0xFFFFFFFF;
    gHoldCounter += GetPrevFrameTime();
    if (gSpeedMultiplier * 0.25f <= gHoldCounter)
    {
        m_highlightedScore--;
        zoeMath::Clamp(m_highlightedScore, 0, ln_ScoreCount - 1);
        gMoveCount++;
        if (gMoveCount == 4 || gMoveCount == 8)
        {
            gSpeedMultiplier *= 0.5f;
        }
        gHoldCounter = 0.0f;
        if (m_highlightedScore != ln_ScoreCount - 1 && m_highlightedScore != 0)
        {
            PlaySound(kFrontEndSound_DRAW_NAVIGATE);
        }
    }
}

/*
================
HighScores::PressLeft

Highlights the left arrow and, when all score tables are browsable, cycles to the previous difficulty table and plays the navigation sound
================
*/
void HighScores::PressLeft(int ln_ScoreCount)
{
    m_leftBtnSel->m_color = 0xFFFFFFFF;
    if (m_DisplayMode != 0)
    {
        m_Difficulty--;
        m_Difficulty &= 3;
        PlaySound(kFrontEndSound_DRAW_NAVIGATE);
    }
}

/*
================
HighScores::HoldLeft

Does nothing
================
*/
void HighScores::HoldLeft(int ln_ScoreCount)
{
}

/*
================
HighScores::PressRight

Highlights the right arrow and, when all score tables are browsable, cycles to the next difficulty table and plays the navigation sound
================
*/
void HighScores::PressRight(int ln_ScoreCount)
{
    m_rightBtnSel->m_color = 0xFFFFFFFF;
    if (m_DisplayMode != 0)
    {
        m_Difficulty++;
        m_Difficulty &= 3;
        PlaySound(kFrontEndSound_DRAW_NAVIGATE);
    }
}

/*
================
HighScores::HoldRight

Does nothing
================
*/
void HighScores::HoldRight(int ln_ScoreCount)
{
}
}
