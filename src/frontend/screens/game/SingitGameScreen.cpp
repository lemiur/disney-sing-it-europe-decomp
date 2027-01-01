// SingitGameScreen.cpp -- gameplay screen for singing: video, backplates, bars, lyrics, scoring, pause menu and attract mode

#include "game.h"
#include "zoeMath.h"
#include "MatrixOperations.h"

static unsigned int RED = Frontend::RED_MASK | Frontend::ALPHA_MASK;

namespace Frontend
{
bool g_home_menu_was_shown = false;
SongRenderer::Backplate SingItGameScreen::m_barBackplate[3];
SongRenderer::Backplate SingItGameScreen::m_lyricBackplate[3];
static unsigned int SCALE = 4;
static unsigned int HEIGHT_SCALE = 4;
static bool g_graphOn = false;
static const unsigned int MAX_NOTES_PER_PAGE = 1024;
}

namespace Frontend
{
static void HalveParticlesInTwoPlayer(Caret *carets, unsigned int num);
static void RenderPitchDetectionGraph(unsigned int col, unsigned int bottom, const PitchDetection *pd);
static void UpdateOnOff();
static void DrawSingleValue(unsigned int bottom, unsigned int x, float value);
static void SetBuildNum(glScene::World &world);

/*
================
SingItGameScreen::SingItGameScreen

Initialises the gameplay screen with default fade times, reserved note and bar buffers, and closed bonus score plates
================
*/
SingItGameScreen::SingItGameScreen(const std::string &name)
    : m_gameFadeIn(1.0f), m_gameFadeOut(1.0f), m_homeMenuTimer(0.0f)
{
    m_name = name;
    m_transitionOnTime = 0.0f;
    m_transitionOffTime = 0.0f;
    m_pageCorrectNotes.reserve(MAX_NOTES_PER_PAGE);
    m_pageCorrectBars.reserve(MAX_NOTES_PER_PAGE);
    m_video = NULL;
    m_passThreshold = 0;
    m_pageLastFlash[0] = -1;
    m_pageLastFlash[1] = -1;
    m_drawTimer = false;
    for (int i = 0; i < 3; i++)
    {
        m_fTimeThroughBonusPlateOpen[i] = 0.0f;
        m_fTimeThroughBonusPlateClose[i] = 0.0f;
        m_eBonusScorePlateState[i] = kIdleClosed;
        m_Last_Multiplier[i] = 0;
        m_page_shatter_bars_last_spawned_on[i] = 0;
    }
    m_entered = false;
}

/*
================
SingItGameScreen::~SingItGameScreen
================
*/
SingItGameScreen::~SingItGameScreen()
{
}

/*
================
SingItGameScreen::UpdateInput

Handles controller input during gameplay when not in attract mode. Pressing Start
or returning from the home menu pauses the game, Select finishes the song early,
and holding Up enables cheat mode.
================
*/
void SingItGameScreen::UpdateInput()
{
    if (m_io->m_in.m_attractMode)
    {
        return;
    }
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        if (pad->IsPressed(zoePad::Pad::kStart, 0) || g_home_menu_was_shown)
        {
            if (!m_gamePaused)
            {
                PauseGame();
            }
            g_home_menu_was_shown = false;
        }
        if (pad->IsPressed(zoePad::Pad::kSelect, 0))
        {
            FinishGame();
        }
        if (pad->IsHeld(zoePad::Pad::kUp))
        {
            m_io->m_in.m_cheatMode = true;
        }
        else
        {
            m_io->m_in.m_cheatMode = m_cheatModeOnEnter;
        }
    }
}

/*
================
SingItGameScreen::UpdateActive

While unpaused, updates the display and advances through lead-in, play and fade-out. Team games go to team scores,
Academy uses player one's pass threshold and other modes use the success screen.
While paused, handles the pause menu unless leaving early or dismissing a warning.
================
*/
void SingItGameScreen::UpdateActive(const float elapsed)
{
    Screen::UpdateActive(elapsed);
    if (!m_gamePaused)
    {
        UpdateFrameNumber();
        const bool singleMicMode = m_io->m_in.m_gameMode == GameInput::kSingleMicDuet;
        const unsigned int numPlayers = singleMicMode ? 3 : m_io->m_in.m_numPlayers;
        for (unsigned int i = 0; i < numPlayers; i++)
        {
            m_barBackplate[i].Update();
            m_lyricBackplate[i].Update();
        }
        for (unsigned int i = 0; i < m_io->m_in.m_numPlayers; i++)
        {
            GameSkin *skin = g_FE->GetGameSkin();
            PositionBonusScorePlate(skin->GetScore(i), skin->GetBonusScore(i), i, m_game);
            const Player *player = m_game->GetPlayer(i);
            unsigned int pageIdx = m_game->CurrentPageIdx(i);
            m_feedback_widgets[i].Update(pageIdx, player);
        }
        if (m_mode == Mode_LeadIn)
        {
            m_fadeinTimer += elapsed;
            if (m_fadeinTimer >= m_gameFadeIn)
            {
                StartGame();
            }
        }
        if (m_mode == Mode_Game)
        {
            if (m_barBackplate[0].IsOpen())
            {
                if (m_fadeinTimer < m_gameFadeIn)
                {
                    m_fadeinTimer += elapsed;
                }
            }
            m_game->Update();
            UpdateCaretData();
            UpdatePageFlashes();
            UpdateCamera();
            if (m_game->IsOver())
            {
                FinishGame();
            }
        }
        if (m_mode == Mode_Complete)
        {
            m_fadeoutTimer += elapsed;
            if (m_fadeoutTimer >= m_gameFadeOut)
            {
                if (m_io->m_in.m_gameMode == GameInput::kTeamVersus || m_io->m_in.m_gameMode == GameInput::kTeamDuet)
                {
                    TransitionTo(m_teamScoreScreen);
                }
                else if (m_io->m_in.m_gameMode != GameInput::kAcademy)
                {
                    TransitionTo(m_successScreen);
                }
                else if (m_passThreshold <= m_game->GetPlayerScore(0))
                {
                    TransitionTo(m_successScreen);
                }
                else
                {
                    TransitionTo(m_failureScreen);
                }
            }
        }
        UpdateAttractModeOverlay();
    }
    else if (!m_earlyExit)
    {
        if (PadRemovedScreen::JustExitedMessageBox() && !m_earlyExit)
        {
            PadRemovedScreen::JustExitedMessageBox(false);
        }
        else
        {
            UpdatePauseMenu();
        }
    }
}

/*
================
SingItGameScreen::Draw

Draws the video until completion and the backplates for the current players. Adds the play display, pause or attract overlay and exit fade as needed.
================
*/
void SingItGameScreen::Draw()
{
    if (m_mode != Mode_Complete)
    {
        DrawVid(IsCameraConnected());
        if (IsCameraConnected())
        {
            DrawCamera();
        }
    }
    DrawBorders();
    GameInput *input = g_FE->GetGameInput();
    unsigned int numPlayers = input->m_numPlayers;
    const bool singleMicMode = m_io->m_in.m_gameMode == GameInput::kSingleMicDuet;
    if (!singleMicMode)
    {
        for (unsigned int i = 0; i < numPlayers; i++)
        {
            m_barBackplate[i].Render();
            m_lyricBackplate[i].Render();
        }
    }
    else
    {
        SongData::Song *song = m_game->GetSongData(0);
        unsigned int pageIdx = m_game->CurrentPageIdx(0);
        SongData::Page currentpage(song->m_pages[pageIdx]);
        int currentPlayer = currentpage.GetMicrophone() - 1;
        if (currentPlayer < 0)
        {
            currentPlayer = 0;
        }
        if (currentPlayer >= 0 && currentPlayer < 3)
        {
            m_barBackplate[currentPlayer].Render();
            m_lyricBackplate[currentPlayer].Render();
        }
    }
    if (m_mode == Mode_Game)
    {
        DrawGame();
        DrawTimer();
    }
    if (m_gamePaused)
    {
        RenderPauseMenu();
    }
    const PitchDetection *pd1 = m_game->GetPlayerPitchDetector(0);
    RenderPitchDetectionGraph(0x0000FFFF, 800, pd1);
    if (input->m_numPlayers >= 2)
    {
        const PitchDetection *pd2 = m_game->GetPlayerPitchDetector(1);
        RenderPitchDetectionGraph(0xFF0000FF, 400, pd2);
    }
    RenderAttractModeOverlay();
    if (m_earlyExit || m_attractModeExit)
    {
        unsigned int alpha = GetTransitionAlpha();
        g_FE->GetScreenManager()->FadeBackBufferToColour(alpha, BLACK);
    }
}

/*
================
SingItGameScreen::TransitionToSongSelectScreen

Returns to the selection screen for this mode. Requests a long transition for every destination except AcademyMenu, including gig screens.
================
*/
void SingItGameScreen::TransitionToSongSelectScreen()
{
    m_nxtScreenIsSongSelect = true;
    std::string nxtScreen;
    switch (m_io->m_in.m_gameMode)
    {
    case GameInput::kSingle:
        if (m_io->m_in.m_gigMode)
        {
            nxtScreen = "GigModeSingle";
        }
        else if (m_io->m_in.m_hideOSD)
        {
            nxtScreen = "SongSelectChallengeOnYourOwn";
        }
        else
        {
            nxtScreen = "SongSelectSolo";
        }
        break;
    case GameInput::kDuet:
        if (m_io->m_in.m_gigMode)
        {
            nxtScreen = "GigModeMulti";
        }
        else
        {
            nxtScreen = "SongSelectDuet";
        }
        break;
    case GameInput::kVersus:
        nxtScreen = "SongSelectVersus";
        break;
    case GameInput::kAcademy:
        nxtScreen = "AcademyMenu";
        m_nxtScreenIsSongSelect = false;
        break;
    case GameInput::kSingleMicDuet:
        nxtScreen = "SongSelectDuet";
        break;
    case GameInput::kTeamVersus:
        nxtScreen = "TeamSongSelectVersus";
        break;
    case GameInput::kTeamDuet:
        nxtScreen = "TeamSongSelectDuet";
        break;
    default:
        nxtScreen = "SongSelectSolo";
        break;
    }
    TransitionTo(nxtScreen);
    if (m_nxtScreenIsSongSelect)
    {
        SongSelectScreen *songSel = (SongSelectScreen *) g_FE->GetScreenManager()->GetScreen(nxtScreen);
        songSel->SetLongTransition();
    }
}

/*
================
SingItGameScreen::DrawBorders

Draws the top and bottom letterbox borders when the display is not widescreen
================
*/
void SingItGameScreen::DrawBorders()
{
    if (!IsWidescreenDisplay())
    {
        zoeGlColor(0xFFFFFFFF);
        zoeGlSetTexture(m_letterboxTop);
        zoeGlDrawNonRotatableSpriteTL(0.0f, 134.0f, 0.0f, g_kGameWidth, -134.0f);
        zoeGlSetTexture(m_letterboxBottom);
        zoeGlDrawNonRotatableSpriteTL(0.0f, 826.0f, 0.0f, g_kGameWidth, 134.0f);
    }
}

/*
================
SingItGameScreen::DrawGame

Draws the page, lyrics and score display when page view is enabled outside On Your Own.
Academy replaces the score display with the exercise title and, in cheat mode, a second label.
================
*/
void SingItGameScreen::DrawGame()
{
    SongData::Song *song = NULL;
    GameInput *input = g_FE->GetGameInput();
    ASSERT(524, input);
    unsigned int numPlayers = input->m_numPlayers;
    unsigned int pageIdx = 0;
    bool drawPage = false;
    const bool isSingleMicDuet = g_FE->GetGameInput()->m_gameMode == GameInput::kSingleMicDuet;
    unsigned int fade = 255;
    if (m_fadeinTimer < m_gameFadeIn)
    {
        float fadePct = m_fadeinTimer / m_gameFadeIn;
        fade = (unsigned int) (fadePct * 255.0f) & 0xFF;
    }
    if (m_drawPageView)
    {
        if (SingItLogic::OnYourOwn() != true)
        {
            pageIdx = m_game->CurrentPageIdx(0);
            if (m_io->m_in.m_gameMode != GameInput::kAcademy)
            {
                if (pageIdx != 0)
                {
                    RenderProgressBar(fade);
                }
            }
            unsigned int idx = 0;
            SongData::Song *songData = NULL;
            for (unsigned int i = 0; i < m_io->m_in.m_numPlayers; i++)
            {
                if (ShouldRenderSongComponents(i))
                {
                    idx = GetTrueIndex(i, isSingleMicDuet);
                    songData = m_game->GetSongData(i);
                    pageIdx = m_game->CurrentPageIdx(i);
                    unsigned int noPages = songData->m_pages.size() - 1;
                    RenderLeadIn(idx, fade);
                    if (pageIdx != 0 && pageIdx != noPages)
                    {
                        m_carets[idx].RenderParticles();
                        m_carets[idx].RenderCaret();
                    }
                    RenderSong(i, fade);
                }
            }
            RenderSungBars();
            RenderLyrics(false);
            RenderLyrics(true);
            if (g_FE->GetGameInput()->m_gameMode == GameInput::kSingleMicDuet && ShouldRenderSongComponents(0))
            {
                unsigned int noPages = songData->m_pages.size() - 1;
                if (pageIdx != 0 && pageIdx != noPages)
                {
                    RenderSingleMicIndicators(fade);
                }
            }
            for (unsigned int i = 0; i < m_io->m_in.m_numPlayers; i++)
            {
                if (ShouldRenderSongComponents(i))
                {
                    songData = m_game->GetSongData(i);
                    pageIdx = m_game->CurrentPageIdx(i);
                    unsigned int noPages = songData->m_pages.size() - 1;
                    if (pageIdx != 0 && pageIdx != noPages)
                    {
                        idx = GetTrueIndex(i, isSingleMicDuet);
                        m_carets[idx].RenderBall();
                    }
                }
            }
            if (m_io->m_in.m_gameMode != GameInput::kAcademy)
            {
                if (g_FE->GetGameInput()->m_gameMode != GameInput::kSingleMicDuet)
                {
                    for (unsigned int i = 0; i < m_io->m_in.m_numPlayers; i++)
                    {
                        RenderScore(i, fade);
                    }
                }
                else
                {
                    song = m_game->GetSongData(0);
                    pageIdx = m_game->CurrentPageIdx(0);
                    SongData::Page currentpage(song->m_pages[pageIdx]);
                    const int currentPlayer = currentpage.GetMicrophone() - 1;
                    if (currentPlayer >= 0)
                    {
                        RenderScore(currentPlayer, fade);
                    }
                }
            }
            else
            {
                glScene::World *skinWorld = g_FE->GetSkinWorld();
                std::list<glScene::Component*> &sceneList = skinWorld->m_components;
                std::list<glScene::Component*>::iterator cmpIt;
                glScene::Font *sceneFont = NULL;
                for (cmpIt = sceneList.begin(); cmpIt != sceneList.end(); ++cmpIt)
                {
                    sceneFont = dynamic_cast<glScene::Font *>(*cmpIt);
                    if (sceneFont != NULL)
                    {
                        break;
                    }
                }
                const zoeFont::Typeface *typeface = &zoeFont::DefaultTypeface();
                if (sceneFont != NULL)
                {
                    typeface = sceneFont->m_typeface;
                }
                zoeFont::Font titleFont;
                titleFont.SetSize(75.0f);
                titleFont.SetColor(0xFFFFFFFF);
                zoeFont::PrintText(0.0f, 30.0f, 0.0f, g_kGameWidth, 100.0f,
                                   Language::GetString(m_io->m_in.m_exerciseTitle), &titleFont, zoeFont::CENTER_X_ALIGN);
                // guess: probably a subtitle that was switched off, as in VideoScreen::RenderTitles. What stood here is lost.
                if (false)
                {
                    zoeFont::Font f;
                }
                if (m_io->m_in.m_cheatMode == true)
                {
                    int demoStringId = 95;
                    const char *demoText = Language::GetString(demoStringId);
                    zoeFont::Font f;
                    f.SetSize(60.0f);
                    f.SetColor(255);
                    zoeFont::PrintText(0.0f, 480.0f, 0.0f, g_kGameWidth, 100.0f, demoText, &f, zoeFont::CENTER_X_ALIGN);
                }
            }
        }
    }
}

/*
================
SingItGameScreen::DrawVid

Draws the video when playback is running or game time is positive. The onlyAudio argument is ignored.
================
*/
void SingItGameScreen::DrawVid(bool onlyAudio)
{
    if (m_video == NULL)
    {
        return;
    }
    if (!(m_game->GetTime() > 0.0f || (m_video != NULL && m_video->IsPlaying())))
    {
        return;
    }
    ASSERT(704, m_video);
    if (IsWidescreenDisplay())
    {
        m_video->Render(0.0f, 0.0f, g_kGameWidth, g_kGameHeight);
    }
    else
    {
        m_video->Render(g_kCutOffX, 120.0f, 1280.0f, 720.0f);
    }
}

/*
================
SingItGameScreen::OnEnter

Loads the scene, display assets and song video, then prepares the pause menu. Starts the song logic for the chosen mode and requests
one microphone playback per player, or zero in attract mode.
================
*/
void SingItGameScreen::OnEnter()
{
    g_home_menu_was_shown = false;
    LoadingScreen::GetInstance()->Enable();
    m_next_frame_increment = 0.0f;
    m_cur_frame_num = 0.0f;
    m_transitionOffTime = 1.0f;
    m_fadeinTimer = 0.0f;
    m_fadeoutTimer = 0.0f;
    m_gamePaused = false;
    m_earlyExit = false;
    g_FE->SetInGame(true);
    m_drawPageView = true;
    m_attractModeExit = false;
    m_mode = Mode_LeadIn;
    m_justExitedMessageBox = false;
    g_FE->PrepareGame();
    g_FE->SetAllCursorsHidden(true);
    m_io = g_FE->GetGameIO();
    m_cheatModeOnEnter = m_io->m_in.m_cheatMode;
    if (m_io->m_in.m_attractMode)
    {
        m_worldHelper.m_scriptName = "scripts/attract.lua";
    }
    else
    {
        m_worldHelper.m_scriptName = "scripts/pause.lua";
    }
    Screen::OnEnter();
    SetBuildNum(*m_worldHelper.m_world);
    if (m_io->m_in.m_gameMode != GameInput::kAcademy)
    {
        zoePad::PadManager::SetAutoSleepTime(0);
    }
    Data::Song *song = g_contentPack->GetSong(g_FE->GetGameIO()->m_in.m_songId);
    ASSERT(790, song);
    char buf[256];
    sprintf(buf, "%s\n%s", song->GetArtist()->GetName().c_str(), song->GetName().c_str());
    std::string songName(buf);
    GameInput *input = g_FE->GetGameInput();
    GameSkin *skin = g_FE->GetGameSkin();
    const bool singleMicMode = m_io->m_in.m_gameMode == GameInput::kSingleMicDuet;
    unsigned int numPlayers = singleMicMode ? 3 : input->m_numPlayers;
    for (unsigned int i = 0; i < numPlayers; i++)
    {
        m_page_shatter_bars_last_spawned_on[i] = 0;
        const unsigned int posIdx = singleMicMode ? 0 : i;
        const GameSkin::BackplateComponents &bp = skin->GetBackPlate(posIdx);
        const GameSkin::BackplateComponents &bpTex = skin->GetBackPlate(i);
        m_barBackplate[i].Init(
            bpTex.m_backplate, bpTex.m_backplateEnd, "",
            bp.m_mainX, bp.m_mainY, bp.m_mainW, bp.m_mainH, bp.m_gap, bp.m_endW, bp.m_endH);
        const GameSkin::BackplateComponents &lb = skin->GetLyricBar(posIdx);
        const GameSkin::BackplateComponents &lbTex = skin->GetLyricBar(i);
        m_lyricBackplate[i].Init(
            lbTex.m_backplate, lbTex.m_backplateEnd, lbTex.m_backplateEndBright,
            lb.m_mainX, lb.m_mainY, lb.m_mainW, lb.m_mainH, lb.m_gap, lb.m_endW, lb.m_endH);
        m_lyricBackplate[i].SetBrightFadeTime(lb.m_fade);
        const GameSkin::ScoreComponents &scoreCmps = skin->GetScore(i);
        m_BonusScorePlateX[i] = scoreCmps.m_plateX;
        m_BonusScorePlateW[i] = scoreCmps.m_plateW - 100.0f;
        m_BonusScoreTextX[i] = scoreCmps.m_textX;
        m_BonusScoreTextW[i] = scoreCmps.m_textW - 50.0f;
        m_fTimeThroughBonusPlateOpen[i] = 0.0f;
        m_fTimeThroughBonusPlateClose[i] = 0.0f;
        m_eBonusScorePlateState[i] = kIdleClosed;
        m_Last_Multiplier[i] = 0;
    }
    SingItLogic::InitParameters params;
    params.m_video = &m_video;
    m_game = SingItLogic::GetInstance();
    SingItLogic::DuetMode duetMode;
    switch (m_io->m_in.m_gameMode)
    {
    case GameInput::kDuet:
    case GameInput::kTeamDuet:
        duetMode = SingItLogic::DuetMode_DoubleMicrophone;
        break;
    case GameInput::kSingleMicDuet:
        duetMode = SingItLogic::DuetMode_SingleMicrophone;
        break;
    case GameInput::kSingle:
    default:
        duetMode = SingItLogic::DuetMode_Off;
        break;
    }
    m_game->Start(m_io->m_in.m_numPlayers, m_io->m_in.m_songPlayer, params, duetMode);
    SingItLogic::OnYourOwn(m_io->m_in.m_hideOSD);
    m_io->m_out.m_scoreOne.SetSongId(m_io->m_in.m_songId);
    m_io->m_out.m_scoreTwo.SetSongId(m_io->m_in.m_songId);
    m_song = new SongRenderer::Song[m_io->m_in.m_numPlayers];
    SongRenderer::SongConverter conv;
    for (unsigned int i = 0; i < m_io->m_in.m_numPlayers; i++)
    {
        SongData::Song *songData = m_game->GetSongData(i);
        conv.ToRenderableSong(*songData, &m_song[i], m_io->m_in.m_difficultyLevel[i], m_game->GetPlayerLenience(i));
    }
    m_songRenderer = new SongRenderer::Song_Renderer();
    m_barRenderer = new SongRenderer::BarRenderer(true);
    const unsigned int numCarets = m_io->m_in.m_gameMode != GameInput::kSingleMicDuet ? m_io->m_in.m_numPlayers : 3;
    m_carets = new Caret[numCarets];
    m_feedback_widgets = new FeedbackWidget[3];
    for (unsigned int j = 0; j < numCarets; j++)
    {
        const unsigned int songIdx = m_io->m_in.m_gameMode != GameInput::kSingleMicDuet ? j : 0;
        SongData::Song *songData = m_game->GetSongData(songIdx);
        m_carets[j].SetPlayerID(songIdx, j);
        m_carets[j].SetNoteRange(songData->GetLowestNote(), songData->GetHighestNote());
        m_carets[j].SetLenience(m_game->GetPlayerLenience(songIdx));
        m_carets[j].SetDampingRate(m_game->GetCaretDampingRate());
        m_leadIns[j] = new ProgressBarWidget(skin->GetLeadIn(j).c_str());
        m_scorePlate[j] = LoadTexture(skin->GetScore(j).m_backplateTex.c_str());
        m_bonusScorePlate[0][j][0] = LoadTexture(skin->GetBonusScore(j).m_backPlateTex11.c_str());
        m_bonusScorePlate[1][j][0] = LoadTexture(skin->GetBonusScore(j).m_backPlateTex21.c_str());
        m_bonusScorePlate[2][j][0] = LoadTexture(skin->GetBonusScore(j).m_backPlateTex31.c_str());
        m_bonusScorePlate[0][j][1] = LoadTexture(skin->GetBonusScore(j).m_backPlateTex12.c_str());
        m_bonusScorePlate[1][j][1] = LoadTexture(skin->GetBonusScore(j).m_backPlateTex22.c_str());
        m_bonusScorePlate[2][j][1] = LoadTexture(skin->GetBonusScore(j).m_backPlateTex32.c_str());
        m_bonusScorePlate[0][j][2] = LoadTexture(skin->GetBonusScore(j).m_backPlateTex13.c_str());
        m_bonusScorePlate[1][j][2] = LoadTexture(skin->GetBonusScore(j).m_backPlateTex23.c_str());
        m_bonusScorePlate[2][j][2] = LoadTexture(skin->GetBonusScore(j).m_backPlateTex33.c_str());
        m_bonusFlashPlate[j] = LoadTexture(skin->GetBonusScore(j).m_flashBackPlate.c_str());
        m_feedback_widgets[j].Init(skin->GetFeedback(j));
    }
    HalveParticlesInTwoPlayer(m_carets, numCarets);
    const GameSkin::ProgressBarComponents &pb = skin->GetProgressBar();
    m_progressBar = new ProgressBarWidget(pb.m_progressbar.c_str());
    m_progressBackdrop = LoadTexture(pb.m_progressbackdrop.c_str());
    m_score = new ScoreWidget();
    m_letterboxTop = LoadTexture(skin->GetLetterboxTop().c_str());
    m_letterboxBottom = LoadTexture(skin->GetLetterboxBottom().c_str());
    for (unsigned int i = 0; i < 3; i++)
    {
        m_singleMicBarIndicators[i] = new ProgressBarWidget(skin->GetSingleMicDuet(i).m_progressBar.c_str());
        m_singleMicIconIndicators[i] = LoadTexture(skin->GetSingleMicDuet(i).m_icon.c_str());
    }
    LoadingScreen::GetInstance()->Disable();
    LoadVideo(m_io->m_in.m_videoFilename);
    LoadAudio(m_io->m_in.m_audioFilename);
    SetupCamera();
    SetupPauseMenu();
    unsigned int micPlaybacks = input->m_numPlayers;
    if (input->m_attractMode)
    {
        micPlaybacks = 0;
    }
    Audio::InitMicPlayback2(micPlaybacks);
    ASSERT(1013, !m_entered);
    m_entered = true;
}

/*
================
HalveParticlesInTwoPlayer

Halves the particle emission rate of each caret's trail emitters when more than one caret is in use
================
*/
static void HalveParticlesInTwoPlayer(Caret *carets, unsigned int num)
{
    if (num == 1)
    {
        return;
    }
    for (unsigned int i = 0; i < num; i++)
    {
        Caret &c = carets[i];
        ParticleSystem *particles = c.GetParticleSystem();
        ASSERT(1027, particles);
        for (unsigned int j = 0; j < particles->m_numEmitters; j++)
        {
            ParticleEmitter *emitter = particles->m_emitters[j];
            ASSERT(1031, emitter);
            float rate = emitter->GetRate();
            rate /= 2.0f;
            emitter->SetRate(rate);
        }
    }
}

/*
================
SingItGameScreen::GetBarBackplate
================
*/
SongRenderer::Backplate *SingItGameScreen::GetBarBackplate(const int kPlayer)
{
    return &m_barBackplate[kPlayer];
}

/*
================
SingItGameScreen::GetLyricBackplate
================
*/
SongRenderer::Backplate *SingItGameScreen::GetLyricBackplate(const int kPlayer)
{
    return &m_lyricBackplate[kPlayer];
}

/*
================
SingItGameScreen::OnExit

Stops play and releases the screen's resources. A quit through pause option 2 restores the background.
Enables score submission whenever the configured success screen is FinalScoreBreakdown, even on an early exit.
================
*/
void SingItGameScreen::OnExit()
{
    ASSERT(1061, m_entered);
    m_entered = false;
    zoeGlSetTexture(0);
    Audio::ShutdownMicPlayback2();
    if (m_gamePaused && m_video != NULL && !m_earlyExit)
    {
        g_videoSystem->NestedResumeAllVideos();
        m_gamePaused = false;
    }
    if (m_earlyExit)
    {
        ResumeGame();
        FinishGame();
        if (m_pauseMenuSelectedButton == 2)
        {
            g_FE->SetDrawBackground(true);
            if (m_nxtScreenIsSongSelect)
            {
                g_FE->UseTextureBackground();
            }
            else
            {
                g_FE->UseVideoBackground();
            }
        }
    }
    if (m_successScreen == "FinalScoreBreakdown")
    {
        FinalScoreBreakdown *finalScoreScreen = (FinalScoreBreakdown *) g_FE->GetScreenManager()->GetScreen(m_successScreen);
        if (finalScoreScreen != NULL)
        {
            finalScoreScreen->SetSubmitHighScores(true);
        }
    }
    StopAudio();
    StopVideo();
    DestroyCamera();
    delete m_barRenderer;
    m_barRenderer = NULL;
    delete m_songRenderer;
    m_songRenderer = NULL;
    delete[] m_song;
    m_song = NULL;
    delete[] m_carets;
    m_carets = NULL;
    m_game->Stop();
    m_game = NULL;
    delete m_progressBar;
    m_progressBar = NULL;
    for (unsigned int i = 0; i < 3; i++)
    {
        delete m_leadIns[i];
        m_leadIns[i] = NULL;
    }
    delete m_score;
    m_score = NULL;
    for (unsigned int i = 0; i < 3; i++)
    {
        delete m_singleMicBarIndicators[i];
        m_singleMicBarIndicators[i] = NULL;
    }
    if (m_feedback_widgets != NULL)
    {
        delete[] m_feedback_widgets;
        m_feedback_widgets = NULL;
    }
    g_FE->UnloadGame();
    if (m_pauseMenuSelectedButton != 1)
    {
        g_FE->SetAllCursorsHidden(false);
    }
    Screen::OnExit();
    if (m_io->m_in.m_attractMode)
    {
        zoePad::PadManager::SetAutoSleepTime(5);
    }
    const unsigned int numPlayers = m_io->m_in.m_gameMode != GameInput::kSingleMicDuet ? m_io->m_in.m_numPlayers : 3;
    m_barBackplate[0].Clear();
    for (unsigned int i = 1; i < numPlayers; i++)
    {
        m_barBackplate[i].Clear();
    }
    m_lyricBackplate[0].Clear();
    for (unsigned int i = 1; i < numPlayers; i++)
    {
        m_lyricBackplate[i].Clear();
    }
    UnloadAssets();
    g_FE->SetInGame(false);
    g_FE->SetAllCursorsHidden(false);
    g_FE->GetGameInput()->m_cheatMode = false;
}

/*
================
SingItGameScreen::OnActive

Queues the logo script in attract mode
================
*/
void SingItGameScreen::OnActive()
{
    StartAttractMode();
}

/*
================
SingItGameScreen::OnDeactive

Requests the overlay fade in attract mode
================
*/
void SingItGameScreen::OnDeactive()
{
    EndAttractMode();
}

/*
================
SingItGameScreen::OnLostDevice
================
*/
void SingItGameScreen::OnLostDevice()
{
}

/*
================
SingItGameScreen::OnRestoreDevice
================
*/
void SingItGameScreen::OnRestoreDevice()
{
}

/*
================
SingItGameScreen::UnloadAssets

Releases the HUD textures loaded for the gameplay screen, including score
plates, bonus plates, letterbox borders, progress backdrop and single-mic
indicators
================
*/
void SingItGameScreen::UnloadAssets()
{
    const unsigned int numPlayers = m_io->m_in.m_gameMode != GameInput::kSingleMicDuet ? m_io->m_in.m_numPlayers : 3;
    for (unsigned int i = 0; i < numPlayers; i++)
    {
        zoeGlDeleteTextureRef(m_scorePlate[i]);
        for (unsigned int j = 0; j < 3; j++)
        {
            zoeGlDeleteTextureRef(m_bonusScorePlate[0][i][j]);
            zoeGlDeleteTextureRef(m_bonusScorePlate[1][i][j]);
            zoeGlDeleteTextureRef(m_bonusScorePlate[2][i][j]);
        }
        zoeGlDeleteTextureRef(m_bonusFlashPlate[i]);
    }
    zoeGlDeleteTextureRef(m_letterboxTop);
    zoeGlDeleteTextureRef(m_letterboxBottom);
    zoeGlDeleteTextureRef(m_progressBackdrop);
    for (unsigned int i = 0; i < 3; i++)
    {
        zoeGlDeleteTextureRef(m_singleMicIconIndicators[i]);
    }
}

/*
================
SingItGameScreen::LoadAssets
================
*/
void SingItGameScreen::LoadAssets()
{
}

/*
================
SingItGameScreen::SetPassThreshold
================
*/
void SingItGameScreen::SetPassThreshold(const unsigned int threshold)
{
    m_passThreshold = threshold;
}

/*
================
SingItGameScreen::SetSuccessScreen
================
*/
void SingItGameScreen::SetSuccessScreen(const std::string &screenName)
{
    m_successScreen = screenName;
}

/*
================
SingItGameScreen::SetFailureScreen
================
*/
void SingItGameScreen::SetFailureScreen(const std::string &screenName)
{
    m_failureScreen = screenName;
}

/*
================
SingItGameScreen::SetPauseQuitScreen
================
*/
void SingItGameScreen::SetPauseQuitScreen(const std::string &screenName)
{
    m_pauseQuitScreen = screenName;
}

/*
================
SingItGameScreen::SetTeamScoreScreen
================
*/
void SingItGameScreen::SetTeamScoreScreen(const std::string &screenName)
{
    m_teamScoreScreen = screenName;
}

/*
================
SingItGameScreen::StartGame

Starts video playback if available, resets the timer and enters gameplay
================
*/
void SingItGameScreen::StartGame()
{
    StartVideo();
    StartAudio();
    m_game->ResetTimer();
    m_mode = Mode_Game;
}

/*
================
SingItGameScreen::FinishGame

Closes the players' backplates, stops the video and records scores. Updates profile milestones only outside attract mode and early exits.
In attract mode, starts the overlay fade.
================
*/
void SingItGameScreen::FinishGame()
{
    for (unsigned int i = 0; i < m_io->m_in.m_numPlayers; i++)
    {
        m_barBackplate[i].Close();
        m_lyricBackplate[i].Close();
    }
    StopVideo();
    StopAudio();
    m_mode = Mode_Complete;
    g_FE->GetGameIO()->m_out.m_scoreOne.SetTotal(m_game->GetPlayerScore(0));
    float multiplierScores[4];
    m_game->GetPlayerMultiplierScore(0, multiplierScores);
    g_FE->GetGameIO()->m_out.m_scoreOne.SetMultiplierTotals(multiplierScores);
    if (m_io->m_in.m_numPlayers >= 2)
    {
        g_FE->GetGameIO()->m_out.m_scoreTwo.SetTotal(m_game->GetPlayerScore(1));
        m_game->GetPlayerMultiplierScore(1, multiplierScores);
        g_FE->GetGameIO()->m_out.m_scoreTwo.SetMultiplierTotals(multiplierScores);
    }
    else
    {
        g_FE->GetGameIO()->m_out.m_scoreTwo.SetTotal(0.0f);
        float emptyScore[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
        g_FE->GetGameIO()->m_out.m_scoreTwo.SetMultiplierTotals(emptyScore);
    }
    if (!m_io->m_in.m_attractMode && !m_earlyExit)
    {
        float l_PercentageNoteHit = m_game->m_players[0]->m_scoreKeeper->GetOverallNotePercentage();
        if (l_PercentageNoteHit > 75.0f)
        {
            if (SingItLogic::OnYourOwn() == true)
            {
                Profile_Space::getProfile()->SetCompleteYourOnYourOwn75();
            }
        }
        Score &score = g_FE->GetGameIO()->m_out.m_scoreOne;
        int sng_id = Profile_Space::getProfile()->ContentIDToProfileID(score.GetSongId());
        if (g_FE->GetGameIO()->m_in.m_gameMode == GameInput::kSingle)
        {
            Profile_Space::getProfile()->SetSungAsSolo(sng_id);
        }
        if (g_FE->GetGameIO()->m_in.m_gameMode == GameInput::kTeamDuet)
        {
            Profile_Space::getProfile()->SetSungAsDuet(sng_id);
        }
        if (g_FE->GetGameIO()->m_in.m_gameMode == GameInput::kDuet)
        {
            Profile_Space::getProfile()->SetSungAsDuet(sng_id);
        }
        if (g_FE->GetGameIO()->m_in.m_gameMode == GameInput::kSingleMicDuet)
        {
            Profile_Space::getProfile()->SetSungAsDuet(sng_id);
        }
        if (SingItLogic::OnYourOwn())
        {
            Profile_Space::getProfile()->SetCompleteYourOnYourOwn();
        }
        if (g_FE->GetGameIO()->m_in.m_gameMode == GameInput::kTeamVersus)
        {
            Profile_Space::getProfile()->SetCompletePartyStarter();
        }
        if (g_FE->GetGameIO()->m_in.m_gameMode == GameInput::kTeamDuet)
        {
            Profile_Space::getProfile()->SetCompletePartyStarter();
        }
        if (g_FE->GetGameIO()->m_in.m_gameMode == GameInput::kTeamDuet)
        {
            Profile_Space::getProfile()->SetCompleteInThisTogether();
        }
        if (g_FE->GetGameIO()->m_in.m_gameMode == GameInput::kDuet)
        {
            Profile_Space::getProfile()->SetCompleteInThisTogether();
        }
        if (g_FE->GetGameIO()->m_in.m_gameMode == GameInput::kSingleMicDuet)
        {
            Profile_Space::getProfile()->SetCompleteInThisTogether();
        }
        if (g_FE->GetGameIO()->m_in.m_gameMode == GameInput::kTeamVersus)
        {
            Profile_Space::getProfile()->SetCompleteHeadToHead();
        }
        if (g_FE->GetGameIO()->m_in.m_gameMode == GameInput::kVersus)
        {
            Profile_Space::getProfile()->SetCompleteHeadToHead();
        }
    }
    EndAttractMode();
}

/*
================
SingItGameScreen::PauseGame

When in play and unpaused, mutes microphones, pauses any video and shows the cursors. Requests the pause menu outside attract mode
and sets the controller sleep time to 5 outside Academy.
================
*/
void SingItGameScreen::PauseGame()
{
    if (g_FE->IsInGame())
    {
        if (!m_gamePaused)
        {
            Audio::MuteMics();
            m_pausePlayPulse = 1.0f;
            m_pausePulseDirection = 1;
            if (m_video != NULL)
            {
                g_videoSystem->NestedPauseAllVideos();
            }
            m_gamePaused = true;
            PlaySound(kFrontEndSoundScoreTableExpanding);
            ShowPauseMenu();
            g_FE->SetAllCursorsHidden(false);
            if (m_io->m_in.m_gameMode != GameInput::kAcademy)
            {
                zoePad::PadManager::SetAutoSleepTime(5);
            }
        }
    }
}

/*
================
SingItGameScreen::ResumeGame

When paused in game, unmutes microphones, resumes any video and hides the cursors. Sets the sleep time to zero outside Academy.
================
*/
void SingItGameScreen::ResumeGame()
{
    if (g_FE->IsInGame())
    {
        if (m_gamePaused)
        {
            Audio::UnMuteMics();
            if (m_video != NULL)
            {
                g_videoSystem->NestedResumeAllVideos();
            }
            m_gamePaused = false;
            g_FE->SetAllCursorsHidden(true);
            if (m_io->m_in.m_gameMode != GameInput::kAcademy)
            {
                zoePad::PadManager::SetAutoSleepTime(0);
            }
        }
    }
}

/*
================
SingItGameScreen::RestartGame

Finishes the current song and immediately transitions back to this screen to replay it
================
*/
void SingItGameScreen::RestartGame()
{
    FinishGame();
    m_transitionOffTime = 0.0f;
    TransitionTo(m_name);
}

/*
================
SingItGameScreen::LoadVideo

Creates a streaming video with sound for the given filename if the video system is available
================
*/
void SingItGameScreen::LoadVideo(const std::string &filename)
{
    if (g_videoSystem == NULL)
    {
        return;
    }
    ASSERT(1669, !m_video);
    m_video = g_videoSystem->CreateVideo(filename, VIDEO_USE_SOUND | VIDEO_STREAM_FROM_DISK);
    ASSERT(1672, m_video);
}

/*
================
SingItGameScreen::StartVideo

Starts playing the loaded song video if one is present
================
*/
void SingItGameScreen::StartVideo()
{
    if (m_video != NULL)
    {
        m_video->Play();
    }
}

/*
================
SingItGameScreen::StopVideo

If the video system is available, removes the current video and clears its pointer
================
*/
void SingItGameScreen::StopVideo()
{
    if (g_videoSystem == NULL)
    {
        return;
    }
    if (m_video != NULL)
    {
        g_videoSystem->RemoveVideo(m_video);
        m_video = NULL;
    }
}

/*
================
SingItGameScreen::LoadAudio

Empty on this platform. The song video is opened with sound.
================
*/
void SingItGameScreen::LoadAudio(const std::string &filename)
{
}

/*
================
SingItGameScreen::StartAudio

Empty on this platform. The song video is opened with sound.
================
*/
void SingItGameScreen::StartAudio()
{
}

/*
================
SingItGameScreen::StopAudio

Empty on this platform. The song video is opened with sound.
================
*/
void SingItGameScreen::StopAudio()
{
}

/*
================
SingItGameScreen::DrawTimer

Draws the elapsed song time in whole seconds centred on screen when the timer display is enabled
================
*/
void SingItGameScreen::DrawTimer()
{
    if (m_drawTimer)
    {
        float time_elapsed = m_game->GetTime();
        char buf[128];
        sprintf(buf, "%.0f", time_elapsed);
        zoeFont::Font f;
        f.SetSize(60.0f);
        f.SetColor(255);
        zoeFont::PrintText(0.0f, 480.0f, 0.0f, g_kGameWidth, 100.0f, buf, &f, zoeFont::CENTER_X_ALIGN);
    }
}

/*
================
SingItGameScreen::UpdateCaretData

Updates each caret's pitch, page timing and particles. A zero target leaves the previous target pitch in place.
================
*/
void SingItGameScreen::UpdateCaretData()
{
    float pitch;
    float startTime;
    float length;
    char target;
    float time = m_game->GetTime();
    unsigned int pageIdx = 0;
    SongData::Song *songData;
    const unsigned int numCarets = m_io->m_in.m_gameMode != GameInput::kSingleMicDuet ? m_io->m_in.m_numPlayers : 3;
    for (unsigned int iCaret = 0; iCaret < numCarets; iCaret++)
    {
        const unsigned int iPlayer = m_io->m_in.m_gameMode != GameInput::kSingleMicDuet ? iCaret : 0;
        pageIdx = m_game->CurrentPageIdx(iPlayer);
        pitch = m_game->GetPlayerPitch(iPlayer);
        m_carets[iCaret].SetPitch(pitch);
        target = m_game->GetPlayerTarget(iPlayer);
        if (target != 0)
        {
            m_carets[iCaret].SetTargetPitch(target);
        }
        songData = m_game->GetSongData(iPlayer);
        startTime = songData->m_pages[pageIdx].GetStartTime();
        m_carets[iCaret].SetPageStartTime(startTime);
        length = songData->m_pages[pageIdx].GetPageTime();
        m_carets[iCaret].SetPageLength(length);
        m_carets[iCaret].SetTime(time);
        m_carets[iCaret].Update();
        m_carets[iCaret].UpdateParticles();
    }
}

/*
================
SingItGameScreen::UpdatePageFlashes

Flashes the lyric backplate once the timer passes the start of a page with a higher index than the last flash
================
*/
void SingItGameScreen::UpdatePageFlashes()
{
    SongData::Song *song;
    unsigned int page;
    float startTime;
    for (unsigned int i = 0; i < m_io->m_in.m_numPlayers; i++)
    {
        page = m_game->CurrentPageIdx(i);
        if ((int) page > m_pageLastFlash[i])
        {
            song = m_game->GetSongData(i);
            startTime = song->m_pages[page].GetStartTime();
            if (startTime < m_game->GetTimer())
            {
                m_pageLastFlash[i] = page;
                m_lyricBackplate[i].ActivateFader();
            }
        }
    }
}

/*
================
SingItGameScreen::ShouldRenderSongComponents

Returns true if the player's current page is active and has both notes and
rendered bars to draw
================
*/
const bool SingItGameScreen::ShouldRenderSongComponents(const unsigned int playerIdx) const
{
    SongData::Song *song = m_game->GetSongData(playerIdx);
    unsigned int pageIdx = m_game->CurrentPageIdx(playerIdx);
    bool drawPage = m_game->PageIsActive(playerIdx, pageIdx);
    SongData::Page currentpage(song->m_pages[pageIdx]);
    SongRenderer::Page currentRenderedPage(m_song[playerIdx].m_pages[pageIdx]);
    return !currentpage.m_notes.empty() && !currentRenderedPage.m_bars.empty() && drawPage;
}

/*
================
SingItGameScreen::RenderSong

Draws the note bars of the player's current page using the given fade alpha
================
*/
void SingItGameScreen::RenderSong(const unsigned int playerIdx, const unsigned int fade) const
{
    SongData::Song *song = m_game->GetSongData(playerIdx);
    unsigned int pageIdx = m_game->CurrentPageIdx(playerIdx);
    bool renderSecondLine = m_game->PageHasSecondLine(playerIdx, pageIdx);
    unsigned int col = zoeGlGetColor();
    zoeGlColor(fade | 0xFFFFFF00);
    m_songRenderer->Render(m_song[playerIdx], pageIdx, playerIdx, false, false, true, false);
    zoeGlColor(col);
}

/*
================
SingItGameScreen::RenderSungBars

Draws bars for hit notes within each player's current page, skipping spoken pages and pages without positive duration.
Requests the shatter effect at most once per player and page while that page stays current.
================
*/
void SingItGameScreen::RenderSungBars()
{
    for (unsigned int plr = 0; plr < m_io->m_in.m_numPlayers; plr++)
    {
        SongData::Song *song = m_game->GetSongData(plr);
        SongData::Page page(song->m_pages[m_game->CurrentPageIdx(plr)]);
        if (!page.GetSpoken() && page.GetPageTime() > 0.0f)
        {
            float startTime = page.GetStartTime();
            float length = page.GetPageTime();
            m_pageCorrectNotes.clear();
            m_pageCorrectBars.clear();
            ASSERT(1867, m_pageCorrectNotes.capacity() > m_pageCorrectNotes.size() + 1 && "Vector being resized in-game - reserve more space in ctor!");
            ASSERT(1869, m_pageCorrectBars.capacity() > m_pageCorrectBars.size() + 1 && "Vector being resized in-game - reserve more space in ctor!");
            m_game->FillVectorWithNotes(m_pageCorrectNotes, plr);
            std::vector<SongData::Note>::iterator i;
            for (i = m_pageCorrectNotes.begin(); i != m_pageCorrectNotes.end(); ++i)
            {
                SongRenderer::Bar bar = SongRenderer::SongConverter::ToRenderableBar(
                    *i, startTime, length, song->GetLowestNote(), song->GetHighestNote(),
                    g_FE->GetGameIO()->m_in.m_difficultyLevel[plr], m_game->GetPlayerLenience(plr));
                m_pageCorrectBars.push_back(bar);
            }
            const int multiplierIndex = m_game->GetPlayer(plr)->GetScoreKeeper()->GetMultiplier() - 1;
            unsigned int playerIdx = GetTrueIndex(plr, m_io->m_in.m_gameMode == GameInput::kSingleMicDuet);
            m_barRenderer->UpdateFrameNumber(m_cur_frame_num);
            bool create_shatter_bars = false;
            if (m_page_shatter_bars_last_spawned_on[plr] != m_game->CurrentPageIdx(plr))
            {
                create_shatter_bars = m_game->GetPlayer(plr)->GetMissedPageMultiplier();
                if (create_shatter_bars)
                {
                    m_page_shatter_bars_last_spawned_on[plr] = m_game->CurrentPageIdx(plr);
                }
            }
            m_barRenderer->Render(m_pageCorrectBars, playerIdx, multiplierIndex, create_shatter_bars, m_gamePaused);
        }
    }
}

/*
================
SingItGameScreen::UpdateFrameNumber

Steps the animation at most once per 0.03333 seconds. Reverses above 2.2 or at and below zero.
================
*/
void SingItGameScreen::UpdateFrameNumber()
{
    const unsigned int current_time = GetCurrentTimeMicro();
    float timeDiff = (current_time - m_prev_update_time) * 0.000001f;
    if (timeDiff >= 0.03333f)
    {
        if (m_cur_frame_num > 2.2f)
        {
            m_next_frame_increment = -0.2f;
        }
        else if (m_cur_frame_num <= 0.0f)
        {
            m_next_frame_increment = 0.2f;
        }
        m_cur_frame_num += m_next_frame_increment;
        m_prev_update_time = current_time;
    }
}

/*
================
SingItGameScreen::CalculatePositionThroughText

Returns the horizontal screen position of the current lyric highlight on the
player's first line, or the display width once past the last note
================
*/
const float SingItGameScreen::CalculatePositionThroughText(const unsigned int playerIdx) const
{
    SongRenderer::Song *song = &m_song[playerIdx];
    SongRenderer::Page *page = &song->m_pages[m_game->CurrentPageIdx(playerIdx)];
    SongRenderer::Line *line = &page->m_lines[0];
    SongData::Song *songData = m_game->GetSongData(playerIdx);
    SongData::Page *pageData = &songData->m_pages[m_game->CurrentPageIdx(playerIdx)];
    const float notePos = m_game->GetPlayerNoteIdx(playerIdx);
    const unsigned int noteIdx = notePos;
    if (notePos >= pageData->m_notes.size())
    {
        return IsWidescreenDisplay() ? g_kGameWidth : 1280.0f;
    }
    const float timeThroughNote = notePos - noteIdx;
    SongRenderer::LineRenderer lineRenderer;
    const float startPoint = lineRenderer.GetXPosAtStartOfWord(*line, noteIdx);
    const float endPoint = lineRenderer.GetXPosAtEndOfWord(*line, noteIdx);
    const float range = endPoint - startPoint;
    const float midPoint = startPoint + timeThroughNote * range;
    return midPoint;
}

/*
================
SingItGameScreen::SetLyricScissorRegion

Clips rendering to either the already-sung left portion or the unsung right
portion of the player's current lyric line
================
*/
void SingItGameScreen::SetLyricScissorRegion(const unsigned int playerIdx, const bool sung) const
{
    const float xPosAcrossScreen = CalculatePositionThroughText(playerIdx);
    float divisor = IsWidescreenDisplay() ? g_kGameWidth : 1280.0f;
    float leftOffset = (g_kGameWidth - divisor) * 0.5f;
    float normalisedX = (xPosAcrossScreen - leftOffset) / divisor;
    if (normalisedX < 0.0f)
    {
        normalisedX = 0.0f;
    }
    if (sung)
    {
        zoeGlSetScissorRegion(0.0f, normalisedX, 0.0f, 1.0f);
    }
    else
    {
        zoeGlSetScissorRegion(normalisedX, 1.0f, 0.0f, 1.0f);
    }
}

/*
================
SingItGameScreen::RenderLeadIn

Draws a bar for a first lyric line other than an empty string or a single space.
Progress runs from zero to one over the lead-in, shortened if necessary to start after the previous page.
================
*/
void SingItGameScreen::RenderLeadIn(const unsigned int playerIdx, const unsigned int fade) const
{
    unsigned int col = zoeGlGetColor();
    zoeGlColor(fade | 0xFFFFFF00);
    const unsigned int idx = g_FE->GetGameInput()->m_gameMode != GameInput::kSingleMicDuet ? playerIdx : 0;
    SongData::Song *song = m_game->GetSongData(idx);
    const unsigned int pageIdx = m_game->CurrentPageIdx(idx);
    SongData::Page *currentPage = &song->m_pages[pageIdx];
    float timer = m_game->GetTime();
    float prevPageEnd = 0.0f;
    if (pageIdx != 0)
    {
        SongData::Page *prevPage = &song->m_pages[pageIdx - 1];
        prevPageEnd = prevPage->GetEndTime();
    }
    float leadIn = m_game->GetPageLeadIn();
    float start = currentPage->GetStartTime() - leadIn;
    if (start < prevPageEnd)
    {
        start = prevPageEnd;
        leadIn = currentPage->GetStartTime() - prevPageEnd;
    }
    float t = 0.0f;
    if (timer > start)
    {
        if (timer >= currentPage->GetStartTime())
        {
            t = 1.0f;
        }
        else
        {
            t = (timer - start) / leadIn;
        }
    }
    SongRenderer::Song *songR = &m_song[idx];
    SongRenderer::Page *page = &songR->m_pages[m_game->CurrentPageIdx(idx)];
    SongRenderer::Line *line = &page->m_lines[0];
    std::string lineText(line->GetPreBuiltText());
    if (!lineText.empty() && !(lineText.size() == 1 && lineText[0] == ' '))
    {
        SongRenderer::LineRenderer lineRenderer;
        const float startPoint = lineRenderer.GetXPosAtStartOfWord(*line, 0) - 10.0f;
        static const float leadInWidth = 57.0f;
        float leadInY = 803.0f;
        if (g_FE->GetGameInput()->m_gameMode != GameInput::kSingleMicDuet && playerIdx == 1)
        {
            leadInY = 79.0f;
        }
        m_leadIns[playerIdx]->Render(t, startPoint - leadInWidth, leadInY, leadInWidth, 32.0f);
    }
    zoeGlColor(col);
}

/*
================
SingItGameScreen::RenderLyrics

Draws either the sung highlight or the unsung lyrics of the first line for each
active player using the lyric scissor region, and also draws the upcoming second
line during the unsung pass
================
*/
void SingItGameScreen::RenderLyrics(const bool sung)
{
    SongData::Song *song = NULL;
    unsigned int pageIdx = 0;
    unsigned int col = 0;
    bool renderSecondLine = false;
    for (unsigned int i = 0; i < m_io->m_in.m_numPlayers; i++)
    {
        if (ShouldRenderSongComponents(i))
        {
            song = m_game->GetSongData(i);
            pageIdx = m_game->CurrentPageIdx(i);
            renderSecondLine = m_game->PageHasSecondLine(i, pageIdx);
            SetLyricScissorRegion(i, sung);
            m_songRenderer->Render(m_song[i], pageIdx, i, true, false, false, sung);
            zoeGlSetScissorRegion(0.0f, 1.0f, 0.0f, 1.0f);
            if (!sung && renderSecondLine)
            {
                m_songRenderer->Render(m_song[i], pageIdx, i, false, true, false, false);
            }
        }
    }
}

/*
================
SingItGameScreen::RenderProgressBar

Draws the song progress bar and its backdrop using the given fade alpha, filled
to the fraction of the song elapsed
================
*/
void SingItGameScreen::RenderProgressBar(const unsigned int fade) const
{
    unsigned int col = zoeGlGetColor();
    zoeGlColor(fade | 0xFFFFFF00);
    SongData::Song *song = m_game->GetSongData(0);
    SongData::Page *lastPage = &*(song->m_pages.end() - 1);
    float songLength = lastPage->GetEndTime();
    GameSkin *skin = g_FE->GetGameSkin();
    const GameSkin::ProgressBarComponents &pb = skin->GetProgressBar();
    zoeGlSetTexture(m_progressBackdrop);
    zoeGlDrawNonRotatableSpriteTL(pb.m_bdX, pb.m_bdY, 0.0f, pb.m_bdW, pb.m_bdH);
    m_progressBar->Render(m_game->GetTime() / songLength, pb.m_pbX, pb.m_pbY, pb.m_pbW, pb.m_pbH);
    zoeGlColor(col);
}

/*
================
SingItGameScreen::RenderScore

Draws a player's score plate, current score, feedback widget, and animated bonus
multiplier plate or flash overlay using the given fade alpha
================
*/
void SingItGameScreen::RenderScore(const unsigned int playerIdx, const unsigned int fade) const
{
    if (playerIdx >= 3)
    {
        return;
    }
    unsigned int col = zoeGlGetColor();
    zoeGlColor(fade | 0xFFFFFF00);
    const unsigned int idx = g_FE->GetGameInput()->m_gameMode != GameInput::kSingleMicDuet ? playerIdx : 0;
    GameSkin *skin = g_FE->GetGameSkin();
    const GameSkin::ScoreComponents &scoreCmps = skin->GetScore(idx);
    const GameSkin::BonusScoreComponents &bonusScoreCmps = skin->GetBonusScore(idx);
    const int multiplier = m_game->GetPlayerMultiplier(idx);
    int frameIndex = 0;
    if (multiplier > 0)
    {
        frameIndex = m_cur_frame_num;
    }
    if (m_eBonusScorePlateState[idx] != kIdleClosed && m_eBonusScorePlateState[idx] != kFlashPlate)
    {
        if (multiplier < 2)
        {
            zoeGlSetTexture(m_bonusScorePlate[m_Last_Multiplier[idx] - 2][idx][frameIndex]);
        }
        else
        {
            zoeGlSetTexture(m_bonusScorePlate[multiplier - 2][idx][frameIndex]);
            m_Last_Multiplier[idx] = multiplier;
        }
        zoeGlDrawNonRotatableSpriteTL(m_BonusScorePlateX[idx], bonusScoreCmps.m_plateY, 0.0f, m_BonusScorePlateW[idx], bonusScoreCmps.m_plateH);
        m_score->Render(m_game->GetPlayerBonusScore(idx), m_BonusScoreTextX[idx], bonusScoreCmps.m_textY, m_BonusScoreTextW[idx], bonusScoreCmps.m_textH);
    }
    zoeGlSetTexture(m_scorePlate[playerIdx]);
    zoeGlDrawNonRotatableSpriteTL(scoreCmps.m_plateX, scoreCmps.m_plateY, 0.0f, scoreCmps.m_plateW, scoreCmps.m_plateH);
    if (m_eBonusScorePlateState[idx] == kFlashPlate)
    {
        zoeGlSetTexture(m_bonusFlashPlate[idx]);
        zoeGlDrawNonRotatableSpriteTL(scoreCmps.m_plateX, scoreCmps.m_plateY, 0.0f, scoreCmps.m_plateW, scoreCmps.m_plateH);
    }
    m_score->Render(m_game->GetPlayerScore(idx), scoreCmps.m_textX, scoreCmps.m_textY, scoreCmps.m_textW, scoreCmps.m_textH);
    m_feedback_widgets[idx].Render();
    zoeGlColor(col);
}

/*
================
SingItGameScreen::RenderSingleMicIndicators

Draws the current microphone icon and a second icon when the next line is shown.
Draws handover progress for a valid destination and a positive handover interval.
================
*/
void SingItGameScreen::RenderSingleMicIndicators(const unsigned int fade) const
{
    SongData::Song *song = m_game->GetSongData(0);
    unsigned int pageIdx = m_game->CurrentPageIdx(0);
    SongData::Page currentpage(song->m_pages[pageIdx]);
    unsigned int thisLinePlayer = 0;
    switch (currentpage.GetMicrophone())
    {
    case Player::PlayerMicHolder_Player1:
        thisLinePlayer = 0;
        break;
    case Player::PlayerMicHolder_Player2:
        thisLinePlayer = 1;
        break;
    case Player::PlayerMicHolder_Together:
        thisLinePlayer = 2;
        break;
    default:
        thisLinePlayer = 0;
        break;
    }
    unsigned int col = zoeGlGetColor();
    zoeGlColor(fade | 0xFFFFFF00);
    const float w = 80.0f;
    const float h = 40.0f;
    const float x = 304.0f;
    const float y1 = 804.0f;
    zoeGlSetTexture(m_singleMicIconIndicators[thisLinePlayer]);
    zoeGlDrawNonRotatableSpriteTL(x, y1, 0.0f, w, h);
    bool renderSecondLine = m_game->PageHasSecondLine(0, pageIdx);
    if (renderSecondLine)
    {
        SongData::Page nextpage(song->m_pages[pageIdx + 1]);
        thisLinePlayer = nextpage.GetMicrophone() - 1;
        const float y2 = 844.0f;
        switch (nextpage.GetMicrophone())
        {
        case Player::PlayerMicHolder_Player1:
            thisLinePlayer = 0;
            break;
        case Player::PlayerMicHolder_Player2:
            thisLinePlayer = 1;
            break;
        case Player::PlayerMicHolder_Together:
            thisLinePlayer = 2;
            break;
        default:
            thisLinePlayer = 0;
            break;
        }
        zoeGlSetTexture(m_singleMicIconIndicators[thisLinePlayer]);
        zoeGlDrawNonRotatableSpriteTL(x, y2, 0.0f, w, h);
    }
    float prevHandover = 0.0f;
    float nextHandover = 0.0f;
    int handoverTo = -1;
    m_game->QueryMicHandoverInfo(prevHandover, nextHandover, handoverTo);
    if (handoverTo >= 0 && handoverTo < 3)
    {
        float range = nextHandover - prevHandover;
        if (range > 0.0f)
        {
            float t = (m_game->GetTime() - prevHandover) / range;
            const float pBarW = 200.0f;
            const float pBarH = 36.0f;
            const float pBarX = 753.5f;
            const float pBarY = 771.0f;
            m_singleMicBarIndicators[handoverTo]->Render(t, pBarX, pBarY, pBarW, pBarH);
        }
    }
    zoeGlColor(col);
}

/*
================
SingItGameScreen::PositionBonusScorePlate

Advances the bonus score plate open, close, and flash animation state for a
player based on whether their score multiplier is active, interpolating the
plate and text bounds toward their target positions
================
*/
void SingItGameScreen::PositionBonusScorePlate(
    const GameSkin::ScoreComponents &scoreCmps, const GameSkin::BonusScoreComponents &bonusScoreCmps,
    unsigned int playerIdx, SingItLogic *gameLogic)
{
    int multiplierValue = gameLogic->GetPlayer(playerIdx)->GetScoreKeeper()->GetMultiplier();
    if (multiplierValue >= 2 && m_eBonusScorePlateState[playerIdx] == kIdleClosed)
    {
        m_eBonusScorePlateState[playerIdx] = kOpen;
    }
    else if (multiplierValue < 2 && m_eBonusScorePlateState[playerIdx] == kIdleOpened)
    {
        m_eBonusScorePlateState[playerIdx] = kClose;
    }
    const float frameTime = GetPrevFrameTime();
    if (m_eBonusScorePlateState[playerIdx] == kOpen)
    {
        static const float kOpenTime = 0.6f;
        float coeff = m_fTimeThroughBonusPlateOpen[playerIdx] / kOpenTime;
        if (coeff > 1.0f)
        {
            coeff = 1.0f;
            m_eBonusScorePlateState[playerIdx] = kIdleOpened;
        }
        const float bonusPlateCurrentX = m_BonusScorePlateX[playerIdx];
        const float bonusPlateCurrentW = m_BonusScorePlateW[playerIdx];
        const float bonusTextCurrentX = m_BonusScoreTextX[playerIdx];
        const float bonusTextCurrentW = m_BonusScoreTextW[playerIdx];
        m_BonusScorePlateX[playerIdx] = Lerp(coeff, bonusPlateCurrentX, bonusScoreCmps.m_plateX);
        m_BonusScorePlateW[playerIdx] = Lerp(coeff, bonusPlateCurrentW, bonusScoreCmps.m_plateW);
        m_BonusScoreTextX[playerIdx] = Lerp(coeff, bonusTextCurrentX, bonusScoreCmps.m_textX);
        m_BonusScoreTextW[playerIdx] = Lerp(coeff, bonusTextCurrentW, bonusScoreCmps.m_textW);
        m_fTimeThroughBonusPlateOpen[playerIdx] += frameTime;
    }
    else if (m_eBonusScorePlateState[playerIdx] == kClose)
    {
        static const float kCloseTime = 0.19999999f;
        float coeff = m_fTimeThroughBonusPlateClose[playerIdx] / kCloseTime;
        if (coeff > 1.0f)
        {
            coeff = 1.0f;
            m_eBonusScorePlateState[playerIdx] = kFlashPlate;
        }
        const float bonusPlateCurrentX = m_BonusScorePlateX[playerIdx];
        const float bonusPlateCurrentW = m_BonusScorePlateW[playerIdx];
        const float bonusTextCurrentX = m_BonusScoreTextX[playerIdx];
        const float bonusTextCurrentW = m_BonusScoreTextW[playerIdx];
        m_BonusScorePlateX[playerIdx] = Lerp(coeff, bonusPlateCurrentX, scoreCmps.m_plateX);
        m_BonusScorePlateW[playerIdx] = Lerp(coeff, bonusPlateCurrentW, scoreCmps.m_plateW - 100.0f);
        m_BonusScoreTextX[playerIdx] = Lerp(coeff, bonusTextCurrentX, scoreCmps.m_textX);
        m_BonusScoreTextW[playerIdx] = Lerp(coeff, bonusTextCurrentW, scoreCmps.m_textW - 50.0f);
        m_fTimeThroughBonusPlateClose[playerIdx] += frameTime;
    }
    else if (m_eBonusScorePlateState[playerIdx] == kFlashPlate)
    {
        static const int kFlashLength = 5;
        static int kFlashTime[2] = { 0, 0 };
        kFlashTime[playerIdx]++;
        if (kFlashTime[playerIdx] > kFlashLength)
        {
            m_eBonusScorePlateState[playerIdx] = kIdleClosed;
            kFlashTime[playerIdx] = 0;
        }
    }
    else
    {
        m_fTimeThroughBonusPlateOpen[playerIdx] = 0.0f;
        m_fTimeThroughBonusPlateClose[playerIdx] = 0.0f;
    }
}

/*
================
SingItGameScreen::GetTrueIndex

Uses the page's microphone slot for a single-mic duet with a valid holder. Otherwise returns idx.
================
*/
const unsigned int SingItGameScreen::GetTrueIndex(const unsigned int idx, const bool isSingleMicDuet) const
{
    if (isSingleMicDuet)
    {
        SongData::Song *song = m_game->GetSongData(0);
        unsigned int pageIdx = m_game->CurrentPageIdx(0);
        SongData::Page currentpage(song->m_pages[pageIdx]);
        const Player::PlayerMicHolder currentPlayer = currentpage.GetMicrophone();
        if (currentPlayer > Player::PlayerMicHolder_NOP && currentPlayer < Player::PlayerMicHolder_MAX)
        {
            return currentPlayer - 1;
        }
    }
    return idx;
}

/*
================
RenderPitchDetectionGraph

Draws a debug bar graph of the first half of the pitch detector's FFT amplitude
buffer along the given baseline when the graph overlay is enabled
================
*/
static void RenderPitchDetectionGraph(unsigned int col, unsigned int bottom, const PitchDetection *pd)
{
    UpdateOnOff();
    if (!g_graphOn)
    {
        return;
    }
    ASSERT(2381, pd);
    const float *values = pd->m_pFftAmplitudeBuffer;
    ASSERT(2383, values);
    unsigned int numValues = Audio::kTransformSize;
    unsigned int numPixels = numValues / 2;
    unsigned int prev = zoeGlGetColor();
    zoeGlColor(col);
    const unsigned int INSET = 214;
    for (unsigned int u = 0; u < numPixels; u++)
    {
        unsigned int x = u * SCALE + INSET;
        DrawSingleValue(bottom, x, values[u]);
    }
    zoeGlColor(prev);
}

/*
================
UpdateOnOff

Keeps the debug pitch-detection graph disabled despite polling controller 0's Up
button
================
*/
static void UpdateOnOff()
{
    zoePad::Pad *pad = g_FE->GetController(0);
    const bool ENABLED = false;
    bool toggle = pad->IsPressed(zoePad::Pad::kUp, 0);
    g_graphOn = false;
}

/*
================
DrawSingleValue

Draws one scaled vertical bar of the debug pitch-detection graph rising from
bottom at horizontal position x
================
*/
static void DrawSingleValue(unsigned int bottom, unsigned int x, float value)
{
    unsigned int height = value;
    height *= HEIGHT_SCALE;
    unsigned int top = bottom - height;
    unsigned int width = SCALE;
    zoeGlDrawQuadTL(x, top, 0.0f, width, height);
}

/*
================
SingItGameScreen::SetupPauseMenu

Looks up the pause menu highlight and four option nodes in the pause scene and
sets the pause menu state to hidden (3) unless in attract mode
================
*/
void SingItGameScreen::SetupPauseMenu()
{
    if (m_io->m_in.m_attractMode)
    {
        return;
    }
    m_pauseMenuHighlightButton = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "pause_Button_HL");
    ASSERT(2444, m_pauseMenuHighlightButton);
    char nameBuf[32];
    for (int i = 0; i < 4; i++)
    {
        sprintf(nameBuf, "pause_Button%.2d", i + 1);
        m_pauseMenuOptions[i] = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, nameBuf);
        ASSERT(2452, m_pauseMenuOptions); // BUG: tests the array address instead of m_pauseMenuOptions[i], so a missing button is never caught
    }
    m_pauseMenuState = 3;
}

/*
================
SingItGameScreen::ShowPauseMenu

Resets the pause menu selection to the first button, positions the highlight,
starts the show animation, sets the pause menu state to showing (0), and shows
the cursors unless in attract mode
================
*/
void SingItGameScreen::ShowPauseMenu()
{
    if (m_io->m_in.m_attractMode)
    {
        return;
    }
    m_pauseMenuSelectedButton = 0;
    m_pauseMenuHighlightButton->m_position.SetY(m_pauseMenuSelectedButton * 105.0f + 380.0f);
    m_worldHelper.RunGlSceneScript("Show_Pause");
    m_pauseMenuState = 0;
    g_FE->SetAllCursorsHidden(false);
}

/*
================
SingItGameScreen::HidePauseMenu

Plays the pause-menu closing sound, starts the hide animation, sets the pause
menu state to hiding (1), and hides the cursors unless in attract mode
================
*/
void SingItGameScreen::HidePauseMenu()
{
    if (m_io->m_in.m_attractMode)
    {
        return;
    }
    PlaySound(kFrontEndSoundScoreTableShrinking);
    m_worldHelper.RunGlSceneScript("Hide_Pause");
    m_pauseMenuState = 1;
    g_FE->SetAllCursorsHidden(true);
}

/*
================
SingItGameScreen::UpdatePauseMenu

Waits for the show or hide command to finish and resumes play after hiding with Resume selected.
Start chooses Resume directly. Up and Down cycle through Resume, Restart and Quit, with confirmation for the last two.
================
*/
void SingItGameScreen::UpdatePauseMenu()
{
    if (m_io->m_in.m_attractMode)
    {
        return;
    }
    if (m_justExitedMessageBox)
    {
        m_justExitedMessageBox = false;
        return;
    }
    if (m_pauseMenuState == 0)
    {
        if (m_worldHelper.m_world->CommandExists("Show_Pause"))
        {
            if (!m_worldHelper.m_world->IsCommandRunning("Show_Pause"))
            {
                m_pauseMenuState = 2;
            }
        }
    }
    else if (m_pauseMenuState == 1)
    {
        if (m_worldHelper.m_world->CommandExists("Hide_Pause"))
        {
            if (!m_worldHelper.m_world->IsCommandRunning("Hide_Pause"))
            {
                if (m_pauseMenuSelectedButton == 0)
                {
                    ResumeGame();
                }
                m_pauseMenuState = 3;
            }
        }
    }
    else if (m_pauseMenuState == 2)
    {
        zoePad::Pad *pad = g_FE->GetController(0);
        if (pad != NULL)
        {
            if (pad->IsPressed(zoePad::Pad::kStart, 0))
            {
                m_pauseMenuSelectedButton = 0;
                HidePauseMenu();
            }
            else if (pad->IsPressed(zoePad::Pad::kGo, 0))
            {
                PlaySound(kFrontEndSoundMenuSelect);
                if (m_pauseMenuSelectedButton != 0)
                {
                    if (m_pauseMenuSelectedButton == 2)
                    {
                        g_FE->PlaySound(kFrontEndSound_Basic_Score);
                        g_FE->GetMessageBox()->Activate(Language::GetString(319), 174, 179, QuitMsgBoxCallback, this);
                    }
                    else if (m_pauseMenuSelectedButton == 1)
                    {
                        g_FE->PlaySound(kFrontEndSound_Basic_Score);
                        g_FE->GetMessageBox()->Activate(Language::GetString(320), 174, 179, RestartMsgBoxCallback, this);
                    }
                }
                else
                {
                    HidePauseMenu();
                }
            }
            else if (pad->IsPressed(zoePad::Pad::kUp, 0))
            {
                PlaySound(kFrontEndSoundMenuNavigate);
                m_pauseMenuSelectedButton--;
                if (m_pauseMenuSelectedButton < 0)
                {
                    m_pauseMenuSelectedButton = 2;
                }
                m_pauseMenuHighlightButton->m_position.SetY(m_pauseMenuSelectedButton * 105.0f + 380.0f);
            }
            else if (pad->IsPressed(zoePad::Pad::kDown, 0))
            {
                PlaySound(kFrontEndSoundMenuNavigate);
                m_pauseMenuSelectedButton++;
                if (m_pauseMenuSelectedButton >= 3)
                {
                    m_pauseMenuSelectedButton = 0;
                }
                m_pauseMenuHighlightButton->m_position.SetY(m_pauseMenuSelectedButton * 105.0f + 380.0f);
            }
        }
    }
}

/*
================
SingItGameScreen::RenderPauseMenu

Draws the pause menu scene with full white colour and blend mode 1 unless in
attract mode, restoring the previous colour and blend mode afterwards. Pulses
the pause highlight button's alpha smoothly between 0 and 255 each frame.
================
*/
void SingItGameScreen::RenderPauseMenu()
{
    if (m_io->m_in.m_attractMode)
    {
        return;
    }
    unsigned int col = zoeGlGetColor();
    int prevBlendMode = zoeGetBlendmode();
    zoeGlColor(0xFFFFFFFF);
    zoeSetBlendmode(1);
    m_worldHelper.Render();
    zoeSetBlendmode(prevBlendMode);
    zoeGlColor(col);
    float f_frameTime = GetPrevFrameTime();
    if (m_pausePulseDirection == 0)
    {
        m_pausePlayPulse += f_frameTime;
        if (m_pausePlayPulse >= 1.0f)
        {
            m_pausePlayPulse = 1.0f;
            m_pausePulseDirection = 1;
        }
    }
    else
    {
        m_pausePlayPulse -= f_frameTime;
        if (m_pausePlayPulse <= 0.0f)
        {
            m_pausePlayPulse = 0.0f;
            m_pausePulseDirection = 0;
        }
    }
    unsigned int a = m_pausePlayPulse * 255.0f;
    unsigned int c = 0xFFFFFF00;
    c |= a;
    m_pauseMenuHighlightButton->m_color = c;
}

/*
================
SingItGameScreen::RestartMsgBoxCallback

Handles the restart confirmation message box. If confirmed (result 1), marks an
early exit, hides cursors and transitions to RetryGame to replay the song;
otherwise returns the pause menu to its active state (2).
================
*/
void SingItGameScreen::RestartMsgBoxCallback(void *pParam, int result)
{
    SingItGameScreen *gameScreen = (SingItGameScreen *) pParam;
    if (result == 1)
    {
        gameScreen->m_transitionOffTime = 1.0f;
        gameScreen->m_earlyExit = true;
        g_FE->SetAllCursorsHidden(true);
        RetryGameScreen *retryGameScreen = dynamic_cast<RetryGameScreen *>(g_FE->GetScreenManager()->GetScreen("RetryGame"));
        retryGameScreen->SetNextScreen(gameScreen);
        retryGameScreen->SetCheatMode(g_FE->GetGameIO()->m_in.m_cheatMode);
        gameScreen->TransitionTo("RetryGame");
    }
    else
    {
        gameScreen->m_pauseMenuState = 2;
        gameScreen->m_justExitedMessageBox = true;
    }
}

/*
================
SingItGameScreen::QuitMsgBoxCallback

Option 1 hides the cursors and starts an early exit to the selection screen for this mode.
Cancellation reactivates the pause menu and skips its next input update.
================
*/
void SingItGameScreen::QuitMsgBoxCallback(void *pParam, int result)
{
    SingItGameScreen *gameScreen = (SingItGameScreen *) pParam;
    if (result == 1)
    {
        gameScreen->m_transitionOffTime = 1.0f;
        gameScreen->m_earlyExit = true;
        g_FE->SetAllCursorsHidden(true);
        gameScreen->TransitionToSongSelectScreen();
    }
    else
    {
        gameScreen->m_pauseMenuState = 2;
        gameScreen->m_justExitedMessageBox = true;
    }
}

/*
================
SingItGameScreen::StartAttractMode

Starts the attract mode logo scene script when the screen is running in attract mode
================
*/
void SingItGameScreen::StartAttractMode()
{
    if (m_io->m_in.m_attractMode)
    {
        m_worldHelper.RunGlSceneScript("ShowSingItLogo");
    }
}

/*
================
SingItGameScreen::EndAttractMode

Stops the attract mode text animation, fades out the attract mode overlay and
marks attract mode as exiting
================
*/
void SingItGameScreen::EndAttractMode()
{
    if (m_io->m_in.m_attractMode)
    {
        m_worldHelper.StopGlSceneScript("AnimateText");
        m_worldHelper.RunGlSceneScript("FadeAttractOff");
        m_attractModeExit = true;
    }
}

/*
================
SingItGameScreen::ExitAttractMode

Sets a one-second transition-off time and flags attract mode for exit so the screen fades out
================
*/
void SingItGameScreen::ExitAttractMode()
{
    m_transitionOffTime = 1.0f;
    m_attractModeExit = true;
}

/*
================
SingItGameScreen::UpdateAttractModeOverlay

Restarts the attract mode text animation script whenever it finishes while
attract mode is active and not exiting
================
*/
void SingItGameScreen::UpdateAttractModeOverlay()
{
    if (m_io->m_in.m_attractMode && !m_attractModeExit)
    {
        if (m_worldHelper.m_world->CommandExists("AnimateText"))
        {
            if (!m_worldHelper.m_world->IsCommandRunning("AnimateText"))
            {
                m_worldHelper.RunGlSceneScript("AnimateText");
            }
        }
    }
}

/*
================
SingItGameScreen::RenderAttractModeOverlay

Draws the attract mode scene overlay with full white colour and blend mode 1,
restoring the previous colour and blend mode afterwards
================
*/
void SingItGameScreen::RenderAttractModeOverlay()
{
    if (m_io->m_in.m_attractMode)
    {
        unsigned int col = zoeGlGetColor();
        int prevBlendMode = zoeGetBlendmode();
        zoeGlColor(0xFFFFFFFF);
        zoeSetBlendmode(1);
        m_worldHelper.Render();
        zoeSetBlendmode(prevBlendMode);
        zoeGlColor(col);
    }
}

/*
================
SingItGameScreen::SetupCamera

Does nothing; camera input is unused
================
*/
void SingItGameScreen::SetupCamera()
{
}

/*
================
SingItGameScreen::DestroyCamera

Does nothing; camera input is unused
================
*/
void SingItGameScreen::DestroyCamera()
{
}

/*
================
SingItGameScreen::UpdateCamera

Does nothing; camera input is unused
================
*/
void SingItGameScreen::UpdateCamera()
{
}

/*
================
SingItGameScreen::DrawCamera

Does nothing; camera input is unused
================
*/
void SingItGameScreen::DrawCamera()
{
}

/*
================
SingItGameScreen::IsCameraConnected

Returns false; camera input is unused
================
*/
bool SingItGameScreen::IsCameraConnected()
{
    bool connected = false;
    return connected;
}

/*
================
SingItGameScreen::PlaySound

Looks up the frontend sound event for the given FrontEndSounds index and plays
it if present
================
*/
void SingItGameScreen::PlaySound(int kSoundIn)
{
    Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent((FrontEndSounds) kSoundIn);
    if (pEvent != NULL)
    {
        StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
    }
}

/*
================
SingItGameScreen::UpdateMicVolumes

Accumulates time while controller 0 reports shoulder presses. After more than 0.3 seconds, raises or lowers the corresponding profile volume by one,
limiting increases to 10 and decreases to zero.
================
*/
void SingItGameScreen::UpdateMicVolumes(float elapsed)
{
    static float player1HeldUp = 0.0f;
    static float player1HeldDown = 0.0f;
    static float player2HeldUp = 0.0f;
    static float player2HeldDown = 0.0f;
    static float threshold = 0.3f;
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        if (pad->IsPressed(zoePad::Pad::kLShoulder1, 0))
        {
            player1HeldDown = 0.0f;
            player1HeldUp += elapsed;
        }
        else
        {
            player1HeldUp = 0.0f;
            if (pad->IsPressed(zoePad::Pad::kLShoulder2, 0))
            {
                player1HeldDown += elapsed;
            }
            else
            {
                player1HeldDown = 0.0f;
            }
        }
        if (player1HeldUp > threshold)
        {
            player1HeldUp = 0.0f;
            int volume = 0;
            Profile_Space::Profile *profile = Profile_Space::getProfile();
            profile->GetMicrophone01Volume(volume);
            volume++;
            if (volume > 10)
            {
                volume = 10;
            }
            profile->SetMicrophone01Volume(volume);
        }
        else if (player1HeldDown > threshold)
        {
            player1HeldDown = 0.0f;
            int volume = 0;
            Profile_Space::Profile *profile = Profile_Space::getProfile();
            profile->GetMicrophone01Volume(volume);
            volume--;
            if (volume < 0)
            {
                volume = 0;
            }
            profile->SetMicrophone01Volume(volume);
        }
        if (pad->IsPressed(zoePad::Pad::kRShoulder1, 0))
        {
            player2HeldDown = 0.0f;
            player2HeldUp += elapsed;
        }
        else
        {
            player2HeldUp = 0.0f;
            if (pad->IsPressed(zoePad::Pad::kRShoulder2, 0))
            {
                player2HeldDown += elapsed;
            }
            else
            {
                player2HeldDown = 0.0f;
            }
        }
        if (player2HeldUp > threshold)
        {
            player2HeldUp = 0.0f;
            int volume = 0;
            Profile_Space::Profile *profile = Profile_Space::getProfile();
            profile->GetMicrophone02Volume(volume);
            volume++;
            if (volume > 10)
            {
                volume = 10;
            }
            profile->SetMicrophone02Volume(volume);
        }
        else if (player2HeldDown > threshold)
        {
            player2HeldDown = 0.0f;
            int volume = 0;
            Profile_Space::Profile *profile = Profile_Space::getProfile();
            profile->GetMicrophone02Volume(volume);
            volume--;
            if (volume < 0)
            {
                volume = 0;
            }
            profile->SetMicrophone02Volume(volume);
        }
    }
}

/*
================
SingItGameScreen::ForceGameToQuit

Requests an immediate transition to the main menu and hides the cursors. OnExit handles the early quit and restores the video background.
================
*/
void SingItGameScreen::ForceGameToQuit()
{
    m_transitionOffTime = 0.0f;
    m_earlyExit = true;
    m_pauseMenuSelectedButton = 2;
    g_FE->SetAllCursorsHidden(true);
    TransitionTo("MainMenu");
    m_nxtScreenIsSongSelect = false;
}

/*
================
Lerp

Linearly interpolates from startPos to endPos by coeff
================
*/
float Lerp(const float &coeff, const float &startPos, const float &endPos)
{
    return startPos + coeff * (endPos - startPos);
}

/*
================
SetBuildNum

Displays the build timestamp in the scene's "build num" text component if one is present
================
*/
static void SetBuildNum(glScene::World &world)
{
    const char *BUILD_NUM_NAME = "build num";
    glScene::Component *cmp = glScene::CmpListFindByName(world.m_components, BUILD_NUM_NAME);
    if (cmp != NULL)
    {
        glScene::Text *t = dynamic_cast<glScene::Text *>(cmp);
        ASSERT(3111, t);
        char buf[1024];
        buf[0] = '\0';
        sprintf(buf, "Build: %s", g_singBuildTimestamp);
        t->m_text = buf;
    }
}
}
