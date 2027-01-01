// ScoreBreakdown.cpp -- score breakdown and team play result screens

#include "game.h"
#include "zoeMath.h"

static unsigned int RED = Frontend::RED_MASK | Frontend::ALPHA_MASK;
static std::string local_PauseName("Pause");
static std::string local_TNName("TeamIn");

namespace Frontend
{
/*
================
ScoreBreakdown::ScoreBreakdown

Sets up the score breakdown screen with its layout script, transition times and default next screen
================
*/
ScoreBreakdown::ScoreBreakdown(const std::string &name)
{
    m_name = name;
    m_transitionOnTime = 0.3f;
    m_transitionOffTime = 0.3f;
    m_worldHelper.m_scriptName = "scripts/scores.lua";
    m_nextScreen = "HighScores";
}

/*
================
ScoreBreakdown::~ScoreBreakdown
================
*/
ScoreBreakdown::~ScoreBreakdown()
{
}

/*
================
ScoreBreakdown::UpdateInput

Advances to the next screen and re-enables the background when the player presses confirm
================
*/
void ScoreBreakdown::UpdateInput()
{
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        if (pad->IsPressed(zoePad::Pad::kGo, 0))
        {
            g_FE->PlaySound(kFrontEndSoundMenuSelect);
            TransitionTo(m_nextScreen);
            g_FE->SetDrawBackground(true);
        }
    }
}

/*
================
ScoreBreakdown::UpdateActive
================
*/
void ScoreBreakdown::UpdateActive(const float elapsed)
{
    Screen::UpdateActive(elapsed);
}

/*
================
ScoreBreakdown::Draw
================
*/
void ScoreBreakdown::Draw()
{
    Screen::Draw();
}

/*
================
ScoreBreakdown::OnEnter

Displays the track, the artist and the score for the current mode and appends player one's score to HighScores.
================
*/
void ScoreBreakdown::OnEnter()
{
    Screen::OnEnter();
    Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent(kFrontEndSoundScoreTableExpanding);
    if (pEvent != NULL)
    {
        StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
    }
    g_FE->UseVideoBackground();
    g_FE->SetDrawBackground(true);
    Score &score = g_FE->GetGameIO()->m_out.m_scoreOne;
    Score &score2 = g_FE->GetGameIO()->m_out.m_scoreTwo;
    Data::Song *song = g_contentPack->GetSong(score.GetSongId());
    // BUG: looks for an artist with the song's ID. Songs have their own artist_id, so song->GetArtist() was meant.
    Data::Artist *artist = g_contentPack->GetArtist(score.GetSongId());
    glScene::Text *skuText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "scorebreakdown_SKU");
    ASSERT(104, skuText);
    skuText->m_text = "";
    glScene::Text *artistText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "scorebreakdown_ARTIST");
    ASSERT(110, artistText);
    artistText->m_text = artist->GetName();
    glScene::Text *trackText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "scorebreakdown_TRACK");
    ASSERT(116, trackText);
    trackText->m_text = song->GetName();
    glScene::Text *scoreText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "scorebreakdown_SCORE");
    ASSERT(123, scoreText);
    char buffer[256];
    switch (g_FE->GetGameIO()->m_in.m_gameMode)
    {
    case GameInput::kSingle:
        sprintf(buffer, "%d", (unsigned int) score.GetTotal());
        break;
    case GameInput::kVersus:
        sprintf(buffer, "Player One:\n    %d\nPlayer Two:\n    %d", (unsigned int) score.GetTotal(), (unsigned int) score2.GetTotal());
        break;
    case GameInput::kDuet:
        sprintf(buffer, "Duet:\n    %d", ((unsigned int) score.GetTotal() + (unsigned int) score2.GetTotal()) / 2);
        break;
    case GameInput::kSingleMicDuet:
        sprintf(buffer, "Duet:\n    %d", (unsigned int) score.GetTotal());
        break;
    default:
        ASSERT(147, 0);
    }
    scoreText->m_text = std::string(buffer);
    HighScores *highScores = (HighScores *) g_FE->GetScreenManager()->GetScreen("HighScores");
    highScores->m_scores.push_back(score);
}

/*
================
ScoreBreakdown::OnExit

Exits the screen and plays the score table shrinking sound
================
*/
void ScoreBreakdown::OnExit()
{
    Screen::OnExit();
    Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent(kFrontEndSoundScoreTableShrinking);
    if (pEvent != NULL)
    {
        StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
    }
}

/*
================
ScoreBreakdown::UnloadAssets
================
*/
void ScoreBreakdown::UnloadAssets()
{
}

/*
================
ScoreBreakdown::LoadAssets
================
*/
void ScoreBreakdown::LoadAssets()
{
}

/*
================
TeamResultBreakDown::TeamResultBreakDown

Sets up the team result breakdown screen with its layout script and sets the next screen to the main menu
================
*/
TeamResultBreakDown::TeamResultBreakDown(const std::string &name)
    : ScoreBreakdown(name)
{
    m_nextScreen = "MainMenu";
    m_worldHelper.m_scriptName = "scripts/teamRun.lua";
}

/*
================
TeamResultBreakDown::OnEnter

Plays the score table sound, scores the finished team round, and fills the scene with the two team names and their running score
================
*/
void TeamResultBreakDown::OnEnter()
{
    Screen::OnEnter();
    Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent(kFrontEndSoundScoreTableExpanding);
    if (pEvent != NULL)
    {
        StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
    }
    g_FE->UseVideoBackground();
    g_FE->SetDrawBackground(true);
    Score &score = g_FE->GetGameIO()->m_out.m_scoreOne;
    Score &score2 = g_FE->GetGameIO()->m_out.m_scoreTwo;
    char buffer[256];
    TeamPlayGameAction *tpga = TeamPlayGameAction::GetTeamPlayAction();
    glScene::Text *textNode;
    GameInput &input = g_FE->GetGameIO()->m_in;
    tpga->ScoreGame();
    glScene::Text *textTeam[2];
    for (int tm = 0; tm < 2; tm++)
    {
        sprintf(buffer, "scorebreakdown_Team_%d_txt", tm + 1);
        textTeam[tm] = dynamic_cast<glScene::Text *>(glScene::CmpListFindByName(m_worldHelper.m_world->m_components, buffer));
        ASSERT(236, textTeam[tm]);
        textTeam[tm]->m_text = input.m_teamTeamName[tm];
    }
    sprintf(buffer, "%02d   -   %02d", tpga->m_scores[0], tpga->m_scores[1]);
    glScene::Text *scoreText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "scorebreakdown_score_txt");
    scoreText->m_text = buffer;
}

/*
================
TeamNameBreakDown::TeamNameBreakDown

Sets up the team name breakdown screen with its layout script, pause menu items and main menu item
================
*/
TeamNameBreakDown::TeamNameBreakDown(const std::string &name)
    : ScoreBreakdown(name), m_pauseMenu(local_PauseName), m_menu(local_TNName)
{
    m_nextScreen = "MainMenu";
    m_worldHelper.m_scriptName = "scripts/teamIn.lua";
    m_mode = 0; // normal (1 = showing pause, 2 = paused, 3 = hiding pause)
    for (int num = 0; num < 2; num++)
    {
        m_pauseMenu.AddItem(new glSceneButtonMenuItem);
    }
    m_pauseMenu.SetSelectedItemNum(0);
    m_menu.AddItem(new glSceneButtonMenuItem);
    m_menu.SetSelectedItemNum(0);
}

/*
================
TeamNameBreakDown::OnExit

Exits the screen and records it as the last visited menu screen
================
*/
void TeamNameBreakDown::OnExit()
{
    Screen::OnExit();
    g_FE->SetLastMenuScreen((MenuScreen *) this);
}

/*
================
TeamNameBreakDown::OnEnter

Sets up the menus, sound, background and player name animation for the team roster screen.
Fills each team's name and player slots in the scene, hiding unused slots and positioning the highlight nodes.
================
*/
void TeamNameBreakDown::OnEnter()
{
    Screen::OnEnter();
    m_mode = 0;
    m_menu.SetWorld(m_worldHelper.m_world);
    m_menu.OnEnter(false);
    m_menu.EnableControls(false);
    m_pauseMenu.SetWorld(m_worldHelper.m_world);
    m_pauseMenu.OnEnter(false);
    m_pauseMenu.SetSelectedItemNum(0);
    Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent(kFrontEndSoundScoreTableExpanding);
    if (pEvent != NULL)
    {
        StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
    }
    g_FE->UseVideoBackground();
    g_FE->SetDrawBackground(true);
    Score &score = g_FE->GetGameIO()->m_out.m_scoreOne;
    Score &score2 = g_FE->GetGameIO()->m_out.m_scoreTwo;
    char buffer[256];
    TeamPlayGameAction *tpga = TeamPlayGameAction::GetTeamPlayAction();
    glScene::Text *textNode;
    GameInput &input = g_FE->GetGameIO()->m_in;
    i_plyrNameTotal = (rand() % 4) + 12;
    f_plyrTimeMin = 0.005f;
    f_plyrTimeMax = 0.05f;
    f_animTimeBetweenTeams = 0.5f;
    f_animTimeToFadeOutUnusedPlayers = 0.5f;
    f_plyrTimeCur = f_plyrTimeMin;
    f_playTimeIter = 0.0f;
    i_plyrNameIter = 0;
    i_animCurTeam = 0;
    i_shouldAnimate = 1;
    // start i_plyrNameTotal steps before the active player so the cycle lands on them
    i_curHLPlayer = (input.m_teamSize[0] * 10000 - i_plyrNameTotal + input.m_teamActivePlayerNum[0]) % input.m_teamSize[0];
    glScene::Text *textTeam[2];
    glScene::Node *playerBtn[2];
    for (int tm = 0; tm < 2; tm++)
    {
        sprintf(buffer, "scorebreakdown_Team_%d_txt", tm + 1);
        textTeam[tm] = dynamic_cast<glScene::Text *>(glScene::CmpListFindByName(m_worldHelper.m_world->m_components, buffer));
        ASSERT(348, textTeam[tm]);
        textTeam[tm]->m_text = input.m_teamTeamName[tm];
        sprintf(buffer, "scorebreakdown_Name_%d_%d", tm + 1, input.m_teamActivePlayerNum[tm] + 1);
        playerBtn[tm] = dynamic_cast<glScene::Node *>(glScene::CmpListFindByName(m_worldHelper.m_world->m_components, buffer));
        ASSERT(353, playerBtn[tm]);
        playerBtn[tm]->m_visible = false;
        sprintf(buffer, "scorebreakdown_Team_%d_hl", tm + 1);
        playerSel[tm] = dynamic_cast<glScene::Node *>(glScene::CmpListFindByName(m_worldHelper.m_world->m_components, buffer));
        ASSERT(358, playerSel[tm]);
        sprintf(buffer, "scorebreakdown_Team_%d_hlSel", tm + 1);
        playerSelFlash[tm] = dynamic_cast<glScene::Node *>(glScene::CmpListFindByName(m_worldHelper.m_world->m_components, buffer));
        ASSERT(362, playerSelFlash[tm]);
        for (int ply = 0; ply < MAX_PLAYERS; ply++)
        {
            sprintf(buffer, "scorebreakdown_Name_%d_%d_txt", tm + 1, ply + 1);
            textName[tm][ply] = dynamic_cast<glScene::Text *>(glScene::CmpListFindByName(m_worldHelper.m_world->m_components, buffer));
            ASSERT(369, textName[tm][ply]);
            sprintf(buffer, "scorebreakdown_Name_%d_%d", tm + 1, ply + 1);
            playerNameBtn[tm][ply] = dynamic_cast<glScene::Node *>(glScene::CmpListFindByName(m_worldHelper.m_world->m_components, buffer));
            ASSERT(373, playerNameBtn[tm][ply]);
            if (ply < input.m_teamSize[tm])
            {
                textName[tm][ply]->m_text = input.m_teamAllNames[tm][ply];
                playerNameBtn[tm][ply]->m_visible = true;
            }
            else
            {
                textName[tm][ply]->m_text = "";
                playerNameBtn[tm][ply]->m_visible = false;
            }
        }
        playerSel[tm]->m_position = playerNameBtn[tm][0]->m_position;
        playerSel[tm]->m_visible = false;
    }
    m_TickerTick = 100;
}

/*
================
TeamNameBreakDown::UpdateInput

Back or Start opens the pause menu. During a break in the name animation, allows confirmation after 60 input ticks.
The pause menu offers resume and quit.
================
*/
void TeamNameBreakDown::UpdateInput()
{
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad == NULL)
    {
        return;
    }
    if (m_mode == 0)
    {
        if (pad->IsPressed(zoePad::Pad::kBack, 0) || pad->IsPressed(zoePad::Pad::kStart, 0))
        {
            g_FE->PlaySound(kFrontEndSoundMenuSelect);
            m_mode = 1;
            m_worldHelper.RunGlSceneScript("Show_Pause");
            g_FE->PlaySound(kFrontEndSoundScoreTableExpanding);
        }
        else if (i_shouldAnimate == 0)
        {
            if (m_TickerTick < 60)
            {
                m_TickerTick++;
            }
            else
            {
                ScoreBreakdown::UpdateInput();
            }
        }
    }
    else if (m_mode == 2)
    {
        bool goBack = false;
        if (pad->IsPressed(zoePad::Pad::kGo, 0))
        {
            int selectedButtonNum = m_pauseMenu.GetSelectedItemNum();
            if (selectedButtonNum == 0)
            {
                g_FE->PlaySound(kFrontEndSoundMenuSelect);
                goBack = true;
            }
            else
            {
                g_FE->PlaySound(kFrontEndSound_Basic_Score);
                g_FE->GetMessageBox()->Activate(Language::GetString(321), 174, 179, TeamNameBreakDown::QuitMsgBoxCallback, this);
            }
        }
        if (pad->IsPressed(zoePad::Pad::kBack, 0))
        {
            goBack = true;
            g_FE->PlaySound(kFrontEndSoundMenuSelect);
        }
        if (goBack)
        {
            m_pauseMenu.OnDeactive();
            m_mode = 3;
            m_worldHelper.RunGlSceneScript("Hide_Pause");
            g_FE->PlaySound(kFrontEndSoundScoreTableShrinking);
        }
    }
}

/*
================
TeamNameBreakDown::QuitMsgBoxCallback

Hides the pause menu. Option 1 also starts the transition to the main menu.
================
*/
void TeamNameBreakDown::QuitMsgBoxCallback(void *pParam, int result)
{
    TeamNameBreakDown *gameScreen = (TeamNameBreakDown *) pParam;
    if (result == 1) // confirmed quit
    {
        gameScreen->TransitionTo("MainMenu");
        gameScreen->m_worldHelper.RunGlSceneScript("Hide_Pause");
    }
    else
    {
        gameScreen->m_pauseMenu.OnDeactive();
        gameScreen->m_mode = 3;
        gameScreen->m_worldHelper.RunGlSceneScript("Hide_Pause");
        g_FE->PlaySound(kFrontEndSoundScoreTableShrinking);
    }
}

/*
================
TeamNameBreakDown::OnActive

Activates the screen's menu and enables its controls when the screen becomes active
================
*/
void TeamNameBreakDown::OnActive()
{
    m_menu.OnActive();
    m_menu.EnableControls(true);
    Screen::OnActive();
}

/*
================
TeamNameBreakDown::OnDeactive

Deactivates the screen's menu and disables its controls when the screen becomes inactive
================
*/
void TeamNameBreakDown::OnDeactive()
{
    m_menu.OnDeactive();
    m_menu.EnableControls(false);
    Screen::OnDeactive();
}

/*
================
TeamNameBreakDown::UpdateActive

Advances the pause menu transitions and active menu updates, or steps the team player intro animation while unpaused
================
*/
void TeamNameBreakDown::UpdateActive(const float elapsed)
{
    if (m_mode == 1)
    {
        if (m_worldHelper.m_world->IsCommandRunning("Show_Pause"))
        {
            return;
        }
        m_pauseMenu.OnActive();
        m_mode = 2;
    }
    else if (m_mode == 3)
    {
        if (m_worldHelper.m_world->IsCommandRunning("Hide_Pause"))
        {
            return;
        }
        m_mode = 0;
        m_pauseMenu.SetSelectedButtonVisible(false);
    }
    else if (m_mode == 2)
    {
        m_pauseMenu.Update(elapsed);
    }
    else
    {
        m_menu.Update(elapsed);
        UpdateIntroAnimation(elapsed);
    }
    ScoreBreakdown::UpdateActive(elapsed);
}

/*
================
TeamNameBreakDown::UpdateIntroAnimation

Cycles the player selection highlight through each team's roster while slowing down to land on the active singer.
After each team's pick, flashes the selection and fades unselected players before advancing to the next team.
================
*/
void TeamNameBreakDown::UpdateIntroAnimation(const float elapsed)
{
    unsigned int a;
    unsigned int c;
    int i;
    if (i_plyrNameIter < i_plyrNameTotal && i_shouldAnimate != 0)
    {
        if (f_playTimeIter >= f_plyrTimeCur)
        {
            f_plyrTimeCur += (f_plyrTimeMax - f_plyrTimeMin) / i_plyrNameTotal;
            f_playTimeIter = 0.0f;
            i_plyrNameIter++;
            i_curHLPlayer++;
            i_curHLPlayer %= g_FE->GetGameIO()->m_in.m_teamSize[i_animCurTeam];
            g_FE->PlaySound(kFrontEndSound_Basic_Score);
            for (i = 0; i < g_FE->GetGameIO()->m_in.m_teamSize[i_animCurTeam]; i++)
            {
                if (i != i_curHLPlayer)
                {
                    playerNameBtn[i_animCurTeam][i]->m_visible = true;
                }
                else
                {
                    playerNameBtn[i_animCurTeam][i]->m_visible = false;
                    playerSel[i_animCurTeam]->m_position = playerNameBtn[i_animCurTeam][i]->m_position;
                    playerSelFlash[i_animCurTeam]->m_position = playerSel[i_animCurTeam]->m_position;
                    playerSel[i_animCurTeam]->m_visible = true;
                }
            }
        }
        else
        {
            f_playTimeIter += elapsed;
        }
    }
    else if (i_animCurTeam < 2)
    {
        if (i_shouldAnimate != 0)
        {
            f_playTimeIter = 0.0f;
            i_shouldAnimate = 0;
            m_TickerTick = 0;
            g_FE->PlaySound(kFrontEndSoundMenuNavigate);
        }
        else
        {
            f_playTimeIter += elapsed;
            float ratio = f_playTimeIter / f_animTimeToFadeOutUnusedPlayers;
            if (ratio > 0.5f)
            {
                ratio = 1.0f - ratio;
            }
            ratio *= 2.0f;
            a = ratio * 255.0f;
            c = 0xFFFFFF00; // white RGB; alpha ORed in below
            c |= a;
            playerSelFlash[i_animCurTeam]->m_color = c;
            for (i = 0; i < g_FE->GetGameIO()->m_in.m_teamSize[i_animCurTeam]; i++)
            {
                if (i != i_curHLPlayer)
                {
                    a = 255.0f - (f_playTimeIter / f_animTimeToFadeOutUnusedPlayers) * 128.0f;
                    c = 0xFFFFFF00;
                    c |= a;
                    playerNameBtn[i_animCurTeam][i]->m_color = c;
                    textName[i_animCurTeam][i]->m_color = c;
                }
            }
            if (ratio < 0.0f)
            {
                playerSelFlash[i_animCurTeam]->m_color = 0x00000000;
                for (i = 0; i < g_FE->GetGameIO()->m_in.m_teamSize[i_animCurTeam]; i++)
                {
                    if (i != i_curHLPlayer)
                    {
                        a = 128;
                        c = 0xFFFFFF00;
                        c |= a;
                        playerNameBtn[i_animCurTeam][i]->m_color = c;
                        textName[i_animCurTeam][i]->m_color = c;
                    }
                }
                i_curHLPlayer = (g_FE->GetGameIO()->m_in.m_teamSize[1] * 10000 - i_plyrNameTotal
                    + g_FE->GetGameIO()->m_in.m_teamActivePlayerNum[1]) % g_FE->GetGameIO()->m_in.m_teamSize[1];
                f_playTimeIter = 0.0f;
                i_plyrNameIter = 0;
                f_plyrTimeCur = f_plyrTimeMin;
                i_animCurTeam++;
                if (i_animCurTeam < 2)
                {
                    i_shouldAnimate = 1;
                }
            }
        }
    }
}

/*
================
TeamWinBreakDown::TeamWinBreakDown

Sets up the team win screen with its layout script, main menu as the next screen and no active video
================
*/
TeamWinBreakDown::TeamWinBreakDown(const std::string &name)
    : ScoreBreakdown(name)
{
    m_nextScreen = "MainMenu";
    m_worldHelper.m_scriptName = "scripts/teamWin.lua";
    m_video = NULL;
}

/*
================
TeamWinBreakDown::OnEnter

Starts the team victory video and populates the screen with the winning team's name or a draw message
================
*/
void TeamWinBreakDown::OnEnter()
{
    Screen::OnEnter();
    g_FE->SetDrawBackground(true);
    g_FE->UseTextureBackground();
    m_video = g_videoSystem->CreateVideo("songs/Team/WIN.vid", VIDEO_USE_SOUND | VIDEO_STREAM_FROM_DISK);
    ASSERT(670, m_video);
    m_video->Play();
    GameInput &input = g_FE->GetGameIO()->m_in;
    TeamPlayGameAction *tpga = TeamPlayGameAction::GetTeamPlayAction();
    glScene::Text *teamNode = dynamic_cast<glScene::Text *>(glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "team"));
    ASSERT(682, teamNode);
    glScene::Text *gratsNode = dynamic_cast<glScene::Text *>(glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "Congrats"));
    ASSERT(685, gratsNode);
    char buffer[256];
    std::string winTeam;
    if (tpga->m_scores[0] > tpga->m_scores[1])
    {
        winTeam = input.m_teamTeamName[0];
        sprintf(buffer, Language::GetString(67), winTeam.c_str());
        teamNode->m_text = buffer;
    }
    else if (tpga->m_scores[0] < tpga->m_scores[1])
    {
        winTeam = input.m_teamTeamName[1];
        sprintf(buffer, Language::GetString(67), winTeam.c_str());
        teamNode->m_text = buffer;
    }
    else
    {
        gratsNode->m_text = Language::GetString(58);
        teamNode->m_text = "";
    }
}

/*
================
TeamWinBreakDown::OnExit

Exits the screen, removes the victory video and restores the default video background
================
*/
void TeamWinBreakDown::OnExit()
{
    Screen::OnExit();
    if (m_video != NULL)
    {
        g_videoSystem->RemoveVideo(m_video);
        m_video = NULL;
    }
    g_FE->SetDrawBackground(false);
    g_FE->UseVideoBackground();
    g_FE->SetDrawBackground(true);
    g_FE->RevertDefaultBackgroundVideo();
}

/*
================
TeamWinBreakDown::UpdateActive

Updates the screen and transitions to the next screen with the background enabled once the victory video finishes
================
*/
void TeamWinBreakDown::UpdateActive(const float elapsed)
{
    Screen::UpdateActive(elapsed);
    if (m_video->IsFinishedPlaying())
    {
        TransitionTo(m_nextScreen);
        g_FE->SetDrawBackground(true);
    }
}

/*
================
TeamWinBreakDown::Draw

Renders the victory video across the screen behind the score breakdown overlay
================
*/
void TeamWinBreakDown::Draw()
{
    m_video->Render(0.0f, 0.0f, g_kGameWidth, g_kGameHeight);
    ScoreBreakdown::Draw();
}
}
