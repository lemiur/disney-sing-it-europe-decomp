// SongSelect.cpp -- song selection carousel screen, part and difficulty drawer, gig setlist picks, and background preview video

#include "game.h"
#include "zoeMath.h"
#include "MatrixOperations.h"

static unsigned int RED = Frontend::RED_MASK | Frontend::ALPHA_MASK;
static std::vector<unsigned int> g_videoThumbnails;
static const std::string g_HSM("HSM ");

namespace Frontend
{
Carousel SongSelectScreen::m_cards;
zthread_attr SongSelectScreen::m_loadVideoThreadAttr;
zthread_attr SongSelectScreen::m_closeVideoThreadAttr;
zthread_mutex_attr g_videoMutexAttr;
zthread_mutex_attr g_loadedVideoMutexAttr;
zthread_mutex_attr g_closedVideoMutexAttr;
static int g_numAcademySongs = 0;
static float g_songSelectTransitionTime = 0.6f;
static float g_videoFadeInTime = 0.5f;
enum { NUM_BUTTON_GROUPS = 2 };
zthread SongSelectScreen::m_loadVideoThread;
zthread SongSelectScreen::m_closeVideoThread;
std::string g_cardVideoFilename("not_set");
Video *g_cardVideo = NULL;
zthread_mutex g_videoMutex;
zthread_mutex g_loadedVideoMutex;
bool g_loadedVideo = false;
zthread_mutex g_closedVideoMutex;
bool g_closedVideo = false;
}

namespace Frontend
{
static void GetFilenames(std::vector<std::string> &filenames, const std::vector<Data::Song*> &songs);
static const std::string &ThumbnailFilenameForSong(const Data::Song &song);
static void LoadTextures(std::vector<unsigned int> &textures, const std::vector<std::string> &filenames);
static unsigned int FindString(const std::vector<std::string> &vec, const std::string &target);
static unsigned int CountAcademySongs(const std::vector<Data::Song*> &songs);

/*
================
LoadVideoThreadFunc

Worker thread entry point that opens the preview video for the selected song card and flags it as loaded. Always returns NULL.
================
*/
void *LoadVideoThreadFunc(void *data)
{
    zthread_mutex_lock(&g_videoMutex);
    int flags = VIDEO_USE_SOUND | VIDEO_STREAM_FROM_DISK | VIDEO_LOOPING | VIDEO_WII_NO_ERRORS;
    ASSERT(115, !g_cardVideo);
    g_cardVideo = g_videoSystem->CreateVideo(g_cardVideoFilename, flags);
    ASSERT(117, g_cardVideo);
    zthread_mutex_unlock(&g_videoMutex);
    zthread_mutex_lock(&g_loadedVideoMutex);
    g_loadedVideo = true;
    zthread_mutex_unlock(&g_loadedVideoMutex);
    return NULL;
}

/*
================
CloseVideoThreadFunc

Worker thread entry point that closes the current song preview video and flags it as closed. Always returns NULL.
================
*/
void *CloseVideoThreadFunc(void *data)
{
    zthread_mutex_lock(&g_videoMutex);
    g_videoSystem->RemoveVideo(g_cardVideo);
    g_cardVideo = NULL;
    zthread_mutex_unlock(&g_videoMutex);
    zthread_mutex_lock(&g_closedVideoMutex);
    g_closedVideo = true;
    zthread_mutex_unlock(&g_closedVideoMutex);
    return NULL;
}

/*
================
SongSelectScreen::SongSelectScreen

Sets the script, destination and transition times for song selection and prepares the preview thread attributes and mutexes
================
*/
SongSelectScreen::SongSelectScreen(const std::string &name, int screenMode)
    : m_screenMode(screenMode)
{
    m_name = name;
    m_worldHelper.m_scriptName = "scripts/songSel.lua";
    m_nextScreen = "SingItGame";
    m_transitionOnTime = g_songSelectTransitionTime;
    m_transitionOffTime = g_songSelectTransitionTime;
    CreateThreads();
}

/*
================
SongSelectScreen::~SongSelectScreen

Releases the preview mutexes and thread attributes
================
*/
SongSelectScreen::~SongSelectScreen()
{
    CleanupThreads();
}

/*
================
SongSelectScreen::UpdateInput

Handles controller input on the song select screen, including Start shortcuts for gig picks or starting the song, pointer controls, and mode navigation
================
*/
void SongSelectScreen::UpdateInput()
{
    if (!m_blockPadInput)
    {
        if (m_justExitedMessageBox)
        {
            m_justExitedMessageBox = false;
            return;
        }
        zoePad::Pad *pad = g_FE->GetController(0);
        if (pad != NULL && m_microphonesOK)
        {
            if (!IsTransitionMode(m_mode))
            {
                bool addRequest = false;
                bool startRequest = false;
                if (pad->IsPressed(zoePad::Pad::kStart, 0))
                {
                    if (IsGigMode() && !IsFlapsInMode(m_mode))
                    {
                        addRequest = true;
                    }
                    else
                    {
                        startRequest = true;
                    }
                }
                if (addRequest)
                {
                    ASSERT(216, IsGigMode());
                    if (m_numGigModeSongPicks < 5) // SetList::MAX_SONGS
                    {
                        AddGigModeSong();
                        if (!IsFlapsInMode(m_mode))
                        {
                            TriggerTransition(false);
                        }
                    }
                    else
                    {
                        if (IsFlapsInMode(m_mode))
                        {
                            SetMode(Mode_Gig_Start);
                        }
                        g_FE->PlaySound(kFrontEndSoundNo_Select);
                    }
                }
                if (startRequest)
                {
                    if (IsGigMode() && m_numGigModeSongPicks == 0)
                    {
                        g_FE->PlaySound(kFrontEndSoundNo_Select);
                    }
                    else
                    {
                        StartGame();
                    }
                }
            }
            m_pointerOnScreenLastFrame = pad->IsPointingAtTV();
            if (m_pointerOnScreenLastFrame)
            {
                if (UpdatePointerControls(pad))
                {
                    return;
                }
            }
            else
            {
                m_UpdateStartPulse = true;
            }
            if (m_mode == Mode_Song_Select_In || m_mode == Mode_Song_Select_Out)
            {
                UpdateSongSelection(pad);
            }
            else if (m_mode == Mode_Button_Part_Select)
            {
                UpdatePlayer1SongSettingsSelect(pad);
            }
            else if (m_mode == Mode_Button_Diff_Select)
            {
                UpdatePlayer1SongSettingsSelect(pad);
            }
            else if (m_mode == Mode_Button_SingIt)
            {
                UpdateSingItButton(pad);
            }
            else if (m_mode == Mode_Gig_Start)
            {
                UpdateGigStart(pad);
            }
        }
    }
    else
    {
        m_blockPadInput = false;
    }
}

/*
================
SongSelectScreen::UpdateActive

Verifies enough microphones are connected for the game mode, prompting with a message box if not.
Advances drawer transitions, button highlights, preview video, and mic indicators.
================
*/
void SongSelectScreen::UpdateActive(const float elapsed)
{
    unsigned int micCount = Frontend::CountConnectedMics();
    m_microphonesOK = micCount != 0 && Frontend::GetMic(0) != NULL;
    if (!m_microphonesOK)
    {
        g_FE->GetMessageBox()->Activate(Language::GetStringPlatform("FRONTEND_InsertMic1"), 329, 326, SongSelectScreen::MsgBoxCallbackMaybeExit, this);
        return;
    }
    if (m_screenMode == SCREEN_MODE_TEAM_DUET || m_screenMode == SCREEN_MODE_TEAM_VERSUS || m_screenMode == SCREEN_MODE_GIG_MULTI
        || m_screenMode == SCREEN_MODE_DUET || m_screenMode == SCREEN_MODE_VERSUS)
    {
        m_microphonesOK = micCount >= 2;
        if (!m_microphonesOK)
        {
            g_FE->GetMessageBox()->Activate(Language::GetStringPlatform("FRONTEND_InsertMic1"), 329, 326, SongSelectScreen::MsgBoxCallbackMaybeExit, this);
            return;
        }
    }
    Screen::UpdateActive(elapsed);
    if (m_mode == Mode_Button_Transition_Open)
    {
        if (m_worldHelper.m_world->CommandExists("OnSoloMenuRollout"))
        {
            if (!m_worldHelper.m_world->IsCommandRunning("OnSoloMenuRollout"))
            {
                DoOpenButtonFlow();
            }
        }
    }
    else if (m_mode == Mode_Button_Transition_Close)
    {
        if (m_worldHelper.m_world->CommandExists("OnSoloMenuRollin"))
        {
            if (!m_worldHelper.m_world->IsCommandRunning("OnSoloMenuRollin"))
            {
                SetMode(Mode_Song_Select_In);
            }
        }
    }
    FadeHighlightButton(elapsed);
    UpdateThumbVideo(elapsed);
    UpdateMicrophoneDisplay(elapsed);
}

/*
================
SongSelectScreen::SetMode

Switches the screen to a new selection mode, refreshing the info bar and the visibility and focus of the rollout, Sing It, and gig buttons
================
*/
void SongSelectScreen::SetMode(int to)
{
    if (m_mode == Mode_Button_Transition_Open)
    {
        m_DifficultySelectButtonSelectedP1->m_visible = true;
        m_PartSelectButtonSelectedP1->m_visible = true;
        DisplayCorrectP2SelectionButton(0);
    }
    m_mode = (Mode) to;
    HideOptionalButtons();
    SetInfoText();
    if (m_mode == Mode_Button_Transition_Open)
    {
        m_SingItButtonNormal->m_visible = true;
        if (IsGigMode())
        {
            m_SingItGigButtonText->m_visible = true;
            m_SingItButtonText->m_visible = false;
        }
        else
        {
            m_SingItButtonText->m_visible = true;
        }
    }
    else if (m_mode == Mode_Button_Transition_Close)
    {
        m_SingItButtonNormal->m_visible = false;
        if (IsGigMode())
        {
            m_SingItGigButtonText->m_visible = false;
            if (m_numGigModeSongPicks != 0)
            {
                m_SingItButtonText->m_visible = true;
                m_SingItButtonNormal->m_visible = true;
            }
        }
        else
        {
            m_SingItButtonText->m_visible = false;
        }
    }
    else if (IsPartOrDiffMode(to))
    {
        SelectButtonGroup(GetCurButtonGroup());
    }
    else if (IsCarouselMode(to))
    {
        SelectCarousel();
    }
    else if (m_mode == Mode_Button_SingIt)
    {
        SelectSingItButton();
    }
    else if (m_mode == Mode_Gig_Start)
    {
        m_SingItGigButtonHighlight->m_visible = true;
    }
}

/*
================
SongSelectScreen::TriggerTransition

Starts the song settings drawer roll-out or roll-in animation, plays its sound, switches analogue stick mapping, and hides or shows the gig mode panel
================
*/
void SongSelectScreen::TriggerTransition(bool rollOut)
{
    if (rollOut)
    {
        m_worldHelper.RunGlSceneScript("OnSoloMenuRollout");
        SetMode(Mode_Button_Transition_Open);
        m_activePlayer = 0;
        g_FE->PlaySound(kFrontEndSoundCAR_DRAWER_EXPANDING);
        MapControllerAnalogue(true);
        if (IsGigMode())
        {
            m_worldHelper.RunGlSceneScript("HideGigmodeNodeGroup");
        }
    }
    else
    {
        m_worldHelper.RunGlSceneScript("OnSoloMenuRollin");
        SetMode(Mode_Button_Transition_Close);
        g_FE->PlaySound(kFrontEndSoundCAR_DRAWER_SHRINKING);
        MapControllerAnalogue(false);
        if (IsGigMode())
        {
            m_worldHelper.RunGlSceneScript("ShowGigmodeNodeGroup");
        }
    }
}

/*
================
SongSelectScreen::SetInfoText

Builds and displays the info bar prompt for the current game mode, selection mode, and gig setlist count
================
*/
void SongSelectScreen::SetInfoText()
{
    char buffer[256] = "";
    if (!IsGigMode())
    {
        if (m_mode == Mode_Song_Select_In)
        {
            strcat(buffer, Language::GetString(305));
            strcat(buffer, " ");
        }
        else if (IsPartOrDiffMode(m_mode))
        {
        }
        else if (m_mode == Mode_Button_SingIt)
        {
            strcat(buffer, Language::GetString(296));
            strcat(buffer, " ");
            strcat(buffer, Language::GetString(64));
            strcat(buffer, " ");
        }
        strcat(buffer, Language::GetString(295));
        strcat(buffer, " ");
    }
    else if (m_mode == Mode_Song_Select_In)
    {
        strcat(buffer, Language::GetString(296));
        strcat(buffer, " ");
        strcat(buffer, Language::GetString(m_numGigModeSongPicks + 239));
        strcat(buffer, " ");
        strcat(buffer, Language::GetString(295));
        strcat(buffer, " ");
    }
    else if (m_mode == Mode_Gig_Start)
    {
        strcat(buffer, Language::GetString(296));
        strcat(buffer, " ");
        strcat(buffer, Language::GetString(64));
        strcat(buffer, " ");
    }
    else
    {
        if (IsPartOrDiffMode(m_mode))
        {
            AddPartDiffInfoText(buffer);
        }
        else if (m_mode == Mode_Button_SingIt)
        {
            strcat(buffer, Language::GetString(296));
            strcat(buffer, " ");
            strcat(buffer, Language::GetString(245));
            strcat(buffer, " ");
        }
        strcat(buffer, Language::GetString(295));
        strcat(buffer, " ");
    }
    m_InfoBarOverlay->m_text = buffer;
}

/*
================
SongSelectScreen::AddPartDiffInfoText

Appends the active player's part or difficulty selection prompt to the info bar text buffer
================
*/
void SongSelectScreen::AddPartDiffInfoText(char *buffer)
{
    strcat(buffer, Language::GetString(296));
    strcat(buffer, " ");
    if (m_activePlayer == 0)
    {
        if (m_mode == Mode_Button_Part_Select)
        {
            strcat(buffer, Language::GetString(73));
        }
        else
        {
            strcat(buffer, Language::GetString(75));
        }
    }
    else if (m_mode == Mode_Button_Part_Select)
    {
        strcat(buffer, Language::GetString(74));
    }
    else
    {
        strcat(buffer, Language::GetString(76));
    }
    strcat(buffer, " ");
}

/*
================
SongSelectScreen::IsPartMode
================
*/
bool SongSelectScreen::IsPartMode(int mode)
{
    return mode == Mode_Button_Part_Select;
}

/*
================
SongSelectScreen::IsDiffMode
================
*/
bool SongSelectScreen::IsDiffMode(int mode)
{
    return mode == Mode_Button_Diff_Select;
}

/*
================
SongSelectScreen::IsPartOrDiffMode
================
*/
bool SongSelectScreen::IsPartOrDiffMode(int mode)
{
    return IsPartMode(mode) || IsDiffMode(mode);
}

/*
================
SongSelectScreen::IsCarouselMode

Returns whether the song carousel has focus, with the settings drawer either closed or open
================
*/
bool SongSelectScreen::IsCarouselMode(int mode)
{
    return mode == Mode_Song_Select_In || mode == Mode_Song_Select_Out;
}

/*
================
SongSelectScreen::IsFlapsInMode

Returns whether the given mode keeps the song settings drawer closed
================
*/
bool SongSelectScreen::IsFlapsInMode(int mode)
{
    return mode == Mode_Song_Select_In || mode == Mode_Gig_Start || mode == Mode_Gig_Random;
}

/*
================
SongSelectScreen::IsTransitionMode

Returns whether the song settings drawer is rolling open or closed
================
*/
bool SongSelectScreen::IsTransitionMode(int mode)
{
    return mode == Mode_Button_Transition_Open || mode == Mode_Button_Transition_Close;
}

/*
================
SongSelectScreen::Update

Advances the screen, updates the song carousel, and refreshes the displayed song part names
================
*/
void SongSelectScreen::Update(const float elapsed)
{
    Screen::Update(elapsed);
    m_cards.Update(elapsed);
    FillinSongPartNames();
}

/*
================
SongSelectScreen::Draw

Draws the carousel, preview and scene, adding song details while active.
The black fade requires the configured destination and either a long entry or an exit away from the last menu.
================
*/
void SongSelectScreen::Draw()
{
    float alpha = 1.0f;
    if (m_screenState == Screen_TransitionOn
        || (m_screenState == Screen_TransitionOff && m_pNextScreen->GetName() == g_FE->GetLastMenuScreen()->GetName()))
    {
        unsigned int color_alpha = GetTransitionAlpha();
        alpha = 1.0f - color_alpha / 255.0f;
        if (m_screenState == Screen_TransitionOn)
        {
            alpha = zoeMath::SinInterp(alpha);
        }
        else
        {
            alpha = zoeMath::HermitInterp(alpha);
        }
    }
    m_cards.Render(alpha);
    RenderThumbVideo();
    Screen::Draw();
    if (m_screenState == Screen_Active)
    {
        DrawSongInfo();
    }
    if ((m_screenState == Screen_TransitionOff && m_pNextScreen->GetName() != g_FE->GetLastMenuScreen()->GetName())
        || (m_screenState == Screen_TransitionOn && m_longTransition))
    {
        Screen *screen = g_FE->GetScreenManager()->GetScreen(m_nextScreen);
        if (screen == m_pNextScreen)
        {
            unsigned int trans_alpha = GetTransitionAlpha();
            g_FE->GetScreenManager()->FadeBackBufferToColour(trans_alpha, BLACK);
        }
    }
}

/*
================
SongSelectScreen::OnEnter

Chooses the duet variant by microphone count and sets up the controls for the current mode.
Finds the preview border, opens the carousel, prepares the preview and starts microphone playback.
================
*/
void SongSelectScreen::OnEnter()
{
    Screen::OnEnter();
    m_blockPadInput = true;
    m_UpdateStartPulse = true;
    MapControllerAnalogue(false);
    m_quickPlayPulse = 0.5f;
    m_pulseDirection = 1;
    m_numGigModeSongPicks = 0;
    m_activePlayer = 0;
    m_justExitedMessageBox = false;
    if (m_screenMode == SCREEN_MODE_DUET || m_screenMode == SCREEN_MODE_SINGLE_MIC_DUET)
    {
        if (Frontend::CountConnectedMics() < 2)
        {
            m_screenMode = SCREEN_MODE_SINGLE_MIC_DUET;
        }
        else
        {
            m_screenMode = SCREEN_MODE_DUET;
        }
    }
    if (m_screenMode == SCREEN_MODE_SOLO || m_screenMode == SCREEN_MODE_CHALLENGE_ONYOUROWN || m_screenMode == SCREEN_MODE_GIG_SINGLE)
    {
        m_partMode = 0; // all three parts available
    }
    else if (m_screenMode == SCREEN_MODE_DUET || m_screenMode == SCREEN_MODE_GIG_MULTI || m_screenMode == SCREEN_MODE_TEAM_DUET)
    {
        m_partMode = 2; // duet parts 1 and 2 only
    }
    else if (m_screenMode == SCREEN_MODE_SINGLE_MIC_DUET || m_screenMode == SCREEN_MODE_VERSUS || m_screenMode == SCREEN_MODE_TEAM_VERSUS)
    {
        m_partMode = 1; // single shared part only
    }
    else
    {
        ASSERT(719, 0);
    }
    m_wideScreenDisplay = IsWidescreenDisplay();
    glScene::NodeGroup *titleNode = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "title");
    ASSERT(730, titleNode);
    glScene::Text *titleText = (glScene::Text *) titleNode;
    int stringID = Language::GetStringId("SONGSELECT_TitleSolo");
    if (m_screenMode == SCREEN_MODE_DUET)
    {
        stringID = Language::GetStringId("SONGSELECT_TitleDuet");
    }
    else if (m_screenMode == SCREEN_MODE_VERSUS)
    {
        stringID = Language::GetStringId("SONGSELECT_TitleVersus");
    }
    else if (m_screenMode == SCREEN_MODE_CHALLENGE_ONYOUROWN)
    {
        stringID = Language::GetStringId("SONGSELECT_TitleOwn");
    }
    else if (m_screenMode == SCREEN_MODE_SINGLE_MIC_DUET)
    {
        stringID = Language::GetStringId("SONGSELECT_TitleSingleMicDuet");
    }
    else if (m_screenMode == SCREEN_MODE_GIG_SINGLE)
    {
        stringID = Language::GetStringId("SONGSELECT_TitleGig");
    }
    else if (m_screenMode == SCREEN_MODE_GIG_MULTI)
    {
        stringID = Language::GetStringId("SONGSELECT_TitleGig");
    }
    else if (m_screenMode == SCREEN_MODE_TEAM_DUET)
    {
        stringID = Language::GetStringId("SONGSELECT_TitleTeamDuet");
    }
    else if (m_screenMode == SCREEN_MODE_TEAM_VERSUS)
    {
        stringID = Language::GetStringId("SONGSELECT_TitleTeamVersus");
    }
    std::string string(Language::GetString(stringID));
    titleText->m_text = string;
    if (m_screenMode == SCREEN_MODE_GIG_MULTI)
    {
        m_setList.SetNumPlayers(2);
    }
    m_HorizontalBarTop = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_HorizontalBar_Top_Selected");
    ASSERT(778, m_HorizontalBarTop);
    m_HorizontalBarBottom = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_HorizontalBar_Bottom_Selected");
    ASSERT(782, m_HorizontalBarBottom);
    m_CarouselHighlight = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_Carousel_Highlight");
    ASSERT(788, m_CarouselHighlight);
    m_RolloutLeftSideHighlightP1 = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_Solo_LeftRolloutBar_Selected_P1");
    ASSERT(794, m_RolloutLeftSideHighlightP1);
    m_RolloutLeftSideHighlightP1->m_visible = false;
    m_RolloutRightSideHighlightP1 = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_Solo_RightRolloutBar_Selected_P1");
    ASSERT(799, m_RolloutRightSideHighlightP1);
    m_RolloutRightSideHighlightP1->m_visible = false;
    m_RolloutLeftSideHighlightP2 = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_Solo_LeftRolloutBar_Selected_P2");
    ASSERT(804, m_RolloutLeftSideHighlightP2);
    m_RolloutLeftSideHighlightP2->m_visible = false;
    m_RolloutRightSideHighlightP2 = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_Solo_RightRolloutBar_Selected_P2");
    ASSERT(809, m_RolloutRightSideHighlightP2);
    m_RolloutRightSideHighlightP2->m_visible = false;
    m_PartSelectButtons[0] = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_Solo_Right_Button_Part1");
    ASSERT(816, m_PartSelectButtons[0]);
    m_PartSelectButtons[1] = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_Solo_Right_Button_Part2");
    ASSERT(820, m_PartSelectButtons[1]);
    m_PartSelectButtons[2] = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_Solo_Right_Button_Part3");
    ASSERT(824, m_PartSelectButtons[2]);
    m_PartSelectButtonHighlight = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_Solo_Right_Button_Selection");
    ASSERT(828, m_PartSelectButtonHighlight);
    m_PartSelectButtonHighlight->m_visible = false;
    std::string p1_part_name("");
    if (IsSinglePlayerGameMode())
    {
        p1_part_name = "SongSelect_Solo_Right_Button_Selection_P1_Solo";
    }
    else
    {
        p1_part_name = "SongSelect_Solo_Right_Button_Selection_P1_Multi";
    }
    m_PartSelectButtonSelectedP1 = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, p1_part_name);
    ASSERT(842, m_PartSelectButtonSelectedP1);
    m_PartSelectButtonSelectedP1->m_visible = false;
    m_PartSelectButtonSelectedP2 = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_Solo_Right_Button_Selection_P2");
    ASSERT(847, m_PartSelectButtonSelectedP2);
    m_PartSelectButtonSelectedP2->m_visible = false;
    m_PartSelectButtonSelectedBoth = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_Solo_Right_Button_Selection_Both");
    ASSERT(852, m_PartSelectButtonSelectedBoth);
    m_PartSelectButtonSelectedBoth->m_visible = false;
    m_PartSelectHighlightP1 = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_Solo_Left_Highlight_P1");
    ASSERT(859, m_PartSelectHighlightP1);
    m_PartSelectHighlightP1->m_visible = false;
    m_PartSelectHighlightP2 = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_Solo_Left_Highlight_P2");
    ASSERT(864, m_PartSelectHighlightP2);
    m_PartSelectHighlightP2->m_visible = false;
    m_DifficultySelectHighlightP1 = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_Solo_Right_Highlight_P1");
    ASSERT(869, m_DifficultySelectHighlightP1);
    m_DifficultySelectHighlightP1->m_visible = false;
    m_DifficultySelectHighlightP2 = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_Solo_Right_Highlight_P2");
    ASSERT(874, m_DifficultySelectHighlightP2);
    m_DifficultySelectHighlightP2->m_visible = false;
    m_PartSelectButtonsText[0] = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_Solo_Right_Button_Part1_Text");
    ASSERT(881, m_PartSelectButtonsText[0]);
    m_PartSelectButtonsText[1] = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_Solo_Right_Button_Part2_Text");
    ASSERT(885, m_PartSelectButtonsText[1]);
    m_PartSelectButtonsText[2] = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_Solo_Right_Button_Part3_Text");
    ASSERT(889, m_PartSelectButtonsText[2]);
    m_DifficultySelectButtons[0] = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_Solo_Left_Button_Easy");
    ASSERT(895, m_DifficultySelectButtons[0]);
    m_DifficultySelectButtons[1] = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_Solo_Left_Button_Medium");
    ASSERT(899, m_DifficultySelectButtons[1]);
    m_DifficultySelectButtons[2] = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_Solo_Left_Button_Hard");
    ASSERT(903, m_DifficultySelectButtons[2]);
    m_DifficultySelectButtonHighlight = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_Solo_Left_Button_Selection");
    ASSERT(907, m_DifficultySelectButtonHighlight);
    m_DifficultySelectButtonHighlight->m_visible = false;
    std::string p1_difficulty_name("");
    if (IsSinglePlayerGameMode())
    {
        p1_difficulty_name = "SongSelect_Solo_Left_Button_Selection_P1_Solo";
    }
    else
    {
        p1_difficulty_name = "SongSelect_Solo_Left_Button_Selection_P1_Multi";
    }
    m_DifficultySelectButtonSelectedP1 = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, p1_difficulty_name);
    ASSERT(921, m_DifficultySelectButtonSelectedP1);
    // BUG: hides m_DifficultySelectButtonHighlight again instead of m_DifficultySelectButtonSelectedP1
    m_DifficultySelectButtonHighlight->m_visible = false;
    m_DifficultySelectButtonSelectedP2 = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_Solo_Left_Button_Selection_P2");
    ASSERT(926, m_DifficultySelectButtonSelectedP2);
    m_DifficultySelectButtonSelectedP2->m_visible = false;
    m_DifficultySelectButtonSelectedBoth = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_Solo_Left_Button_Selection_Both");
    ASSERT(931, m_DifficultySelectButtonSelectedBoth);
    m_DifficultySelectButtonSelectedBoth->m_visible = false;
    m_SingItButtonNormal = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_SingIt_Button_Disabled");
    ASSERT(938, m_SingItButtonNormal);
    m_SingItButtonNormal->m_visible = false;
    m_SingItButtonHighlight = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_SingIt_Button_Enabled");
    ASSERT(944, m_SingItButtonHighlight);
    m_SingItButtonHighlight->m_visible = false;
    m_SingItButtonText = dynamic_cast<glScene::Text *>(glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_SingIt_Button_Disabled_txt"));
    ASSERT(949, m_SingItButtonText);
    m_SingItButtonText->m_visible = false;
    m_SingItGigButtonNormal = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_SingIt_Gig_Button_Disabled");
    // BUG: checks m_SingItButtonNormal again instead of m_SingItGigButtonNormal
    ASSERT(956, m_SingItButtonNormal);
    m_SingItGigButtonNormal->m_visible = false;
    m_SingItGigButtonHighlight = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_SingIt_Gig_Button_Enabled");
    // BUG: checks m_SingItButtonHighlight again instead of m_SingItGigButtonHighlight
    ASSERT(961, m_SingItButtonHighlight);
    m_SingItGigButtonHighlight->m_visible = false;
    m_SingItGigButtonText = dynamic_cast<glScene::Text *>(glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "SongSelect_SingIt_Gig_Button_Disabled_txt"));
    ASSERT(966, m_SingItGigButtonText);
    m_SingItGigButtonText->m_visible = false;
    m_InfoBarOverlay = dynamic_cast<glScene::Text *>(glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "SongSelect_InfoBarOverlay"));
    ASSERT(992, m_InfoBarOverlay);
    m_InfoBarOverlay->m_visible = true;
    m_Mic[0] = dynamic_cast<glScene::Sprite *>(glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "mic1_on"));
    ASSERT(999, m_Mic[0]);
    m_Mic[0]->m_visible = true;
    m_Mic[0]->m_color = 0;
    m_Mic[1] = dynamic_cast<glScene::Sprite *>(glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "mic2_on"));
    ASSERT(1005, m_Mic[1]);
    m_Mic[1]->m_visible = true;
    m_Mic[1]->m_color = 0;
    glScene::Sprite *micOff = dynamic_cast<glScene::Sprite *>(glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "mic2_off"));
    ASSERT(1013, micOff);
    if (IsSingleMicGameMode())
    {
        micOff->m_visible = false;
        m_Mic[1]->m_visible = false;
    }
    if (m_screenMode == SCREEN_MODE_GIG_SINGLE || m_screenMode == SCREEN_MODE_GIG_MULTI)
    {
        m_setList.ClearSongs();
        m_worldHelper.RunGlSceneScript("OnEnter_Gig");
        GameInput *input = g_FE->GetGameInput();
        input->m_gigMode = true;
    }
    else
    {
        glScene::NodeGroup *table = (glScene::NodeGroup *) glScene::CmpListFindByName(
            m_worldHelper.m_world->m_components, "SongSelect_Gigmode_NodeGroup");
        ASSERT(1041, table);
        table->m_visible = false;
        m_worldHelper.RunGlSceneScript("OnEnter_Normal");
        GameInput *input = g_FE->GetGameInput();
        input->m_gigMode = false;
    }
    AdjustDuetModeButtons(true);
    std::list<glScene::World*> wl;
    FrontendAddWorlds(wl, *g_FE);
    const std::string borderName("textures/SS/SS_VidBr.tex");
    glScene::Component *border = glScene::WorldListFindComponent(wl, borderName);
    ASSERT(1061, border);
    glScene::Texture *tex_border = dynamic_cast<glScene::Texture *>(border);
    ASSERT(1063, tex_border);
    m_thumbnailBorderTexture = tex_border->m_textureRef;
    if (!m_longTransition)
    {
        g_FE->FadeToTextureBackground(g_videoFadeInTime);
    }
    m_cards.OnEnter();
    SetMode(Mode_Song_Select_In);
    SetDefaultButtonSelections();
    if (IsGigMode())
    {
        g_FE->PlaySound(kFrontEndSoundScoreTableExpanding);
    }
    SetupThumbVideo();
    unsigned int micPlaybacks = IsSingleMicGameMode() ? 1 : 2;
    Audio::InitMicPlayback2(micPlaybacks);
}

/*
================
SongSelectScreen::AdjustDuetModeButtons

Shows or hides the unused song part buttons for the active part mode and shifts the solo part button vertically when entering or leaving single-part mode
================
*/
void SongSelectScreen::AdjustDuetModeButtons(bool on)
{
    if (m_partMode == 0)
    {
        return;
    }
    float pos0 = m_PartSelectButtons[0]->m_position.GetY();
    float pos1 = m_PartSelectButtons[1]->m_position.GetY();
    float pos2 = m_PartSelectButtons[2]->m_position.GetY();
    if (m_partMode == 1)
    {
        m_PartSelectButtons[1]->m_visible = !on;
        m_PartSelectButtons[2]->m_visible = !on;
        if (on)
        {
            m_buttonShift = pos1 - pos0;
        }
        else
        {
            m_buttonShift *= -1.0f;
        }
        m_PartSelectButtons[0]->m_position.SetY(pos0 + m_buttonShift);
        m_PartSelectButtonsText[0]->m_position.SetY(pos0 + m_buttonShift);
    }
    else
    {
        m_PartSelectButtons[0]->m_visible = !on;
    }
}

/*
================
SongSelectScreen::OnExit

Restores the controls and part buttons, stops microphone playback and closes the carousel.
Hides the background unless returning to the last menu or exiting to the main menu.
Checks the video filename and plays the exit sound in gig mode.
================
*/
void SongSelectScreen::OnExit()
{
    MapControllerAnalogue(true);
    AdjustDuetModeButtons(false);
    Audio::ShutdownMicPlayback2();
    if (m_pNextScreen->GetName() != g_FE->GetLastMenuScreen()->GetName() && !m_exitToMainMenuScreen)
    {
        g_FE->SetDrawBackground(false);
    }
    SongSelectScreen::m_cards.OnExit();
    m_longTransition = false;
    Screen::OnExit();
    SongSelectScreen::PrintVidFilename();
    if (IsGigMode())
    {
        g_FE->PlaySound(kFrontEndSoundMenuTransitionOff);
    }
}

/*
================
SongSelectScreen::OnActive

Activates the screen and clears the long-transition flag once entry finishes
================
*/
void SongSelectScreen::OnActive()
{
    Screen::OnActive();
    m_longTransition = false;
}

/*
================
SongSelectScreen::OnDeactive

Stops the song preview video when leaving the screen, and plays the back-exit script and video background fade when returning to the previous menu
================
*/
void SongSelectScreen::OnDeactive()
{
    Screen::OnDeactive();
    DestroyThumbVideo();
    if (m_screenState == Screen_TransitionOff && m_pNextScreen->GetName() == g_FE->GetLastMenuScreen()->GetName())
    {
        m_worldHelper.RunGlSceneScript("OnExit_Back");
        g_FE->FadeToVideoBackground(g_videoFadeInTime);
    }
}

/*
================
SongSelectScreen::UnloadAssets

Releases the stored thumbnail references and clears the list
================
*/
void SongSelectScreen::UnloadAssets()
{
    for (int num = 0; num < (int) g_videoThumbnails.size(); num++)
    {
        unsigned int tex = g_videoThumbnails[num];
        zoeGlDeleteTextureRef(tex);
    }
    g_videoThumbnails.clear();
}

/*
================
SongSelectScreen::LoadAssets

Loads thumbnails in filename order once and adds cards in song order. Academy songs are counted and skipped.
================
*/
void SongSelectScreen::LoadAssets()
{
    static bool loaded = false;
    if (!loaded)
    {
        std::vector<std::string> filenames;
        std::vector<Data::Song*> &songs = g_contentPack->m_songs;
        GetFilenames(filenames, songs);
        std::sort(filenames.begin(), filenames.end());
        std::vector<unsigned int> textures;
        zoePrintf("Loading thumbnails for %d songs\n", filenames.size());
        zoePrintf("Start load textures on SongSelectScreen\n");
        LoadTextures(textures, filenames);
        zoePrintf("End load textures on SongSelectScreen\n");
        int num = 0;
        for (unsigned int i = 0; i < songs.size(); i++)
        {
            const Data::Song *song = songs[i];
            ASSERT(1250, song);
            if (Data::SongIsAcademy(*song))
            {
                continue;
            }
            std::string filename = ThumbnailFilenameForSong(*song);
            unsigned int index = FindString(filenames, filename);
            ASSERT(1257, index != filenames.size());
            g_videoThumbnails.push_back(textures[index]);
            SongSelectScreen::m_cards.AddItemCard(g_videoThumbnails[num], g_contentPack->m_songs[i]);
            num++;
        }
        zoePrintf("Start %d academy songs\n", g_numAcademySongs);
        g_numAcademySongs = CountAcademySongs(songs);
        zoePrintf("End %d academy songs\n", g_numAcademySongs);
        loaded = true;
    }
}

/*
================
GetFilenames

Collects the thumbnail texture filenames of all non-academy songs into filenames
================
*/
static void GetFilenames(std::vector<std::string> &filenames, const std::vector<Data::Song*> &songs)
{
    std::vector<Data::Song*>::const_iterator it = songs.begin();
    while (it != songs.end())
    {
        const Data::Song *song = *it;
        ASSERT(1282, song);
        ++it;
        bool academy = Data::SongIsAcademy(*song);
        if (!academy)
        {
            std::string filename = ThumbnailFilenameForSong(*song);
            filenames.push_back(filename);
        }
    }
}

/*
================
ThumbnailFilenameForSong

Returns the thumbnail image filename for the given song
================
*/
static const std::string &ThumbnailFilenameForSong(const Data::Song &song)
{
    Data::AudioVisual *av = song.GetAV();
    ASSERT(1300, av);
    const std::string &filename = av->GetThumbFilename();
    return filename;
}

/*
================
LoadTextures

Loads each non-empty filename in order and appends its texture handle, or 0 for an empty name, to textures
================
*/
static void LoadTextures(std::vector<unsigned int> &textures, const std::vector<std::string> &filenames)
{
    std::vector<std::string>::const_iterator it = filenames.begin();
    while (it != filenames.end())
    {
        const std::string &filename = *it;
        ++it;
        unsigned int t = 0;
        if (!filename.empty())
        {
            t = LoadTexture(filename);
        }
        textures.push_back(t);
    }
}

/*
================
FindString

Returns the index of the first string in vec equal to target, or vec.size() if not found
================
*/
static unsigned int FindString(const std::vector<std::string> &vec, const std::string &target)
{
    unsigned int result = vec.size();
    for (unsigned int i = 0; i < vec.size(); i++)
    {
        const std::string &s = vec.at(i);
        if (s == target)
        {
            result = i;
            break;
        }
    }
    return result;
}

/*
================
CountAcademySongs

Returns the number of academy songs in the given song list
================
*/
static unsigned int CountAcademySongs(const std::vector<Data::Song*> &songs)
{
    unsigned int num = 0;
    std::vector<Data::Song*>::const_iterator it = songs.begin();
    while (it != songs.end())
    {
        const Data::Song *s = *it;
        ++it;
        ASSERT(1346, s);
        if (Data::SongIsAcademy(*s))
        {
            num++;
        }
    }
    return num;
}

/*
================
SongSelectScreen::PrintVidFilename

Checks that the selected song has a non-empty video filename, logging an error and asserting if it is missing
================
*/
void SongSelectScreen::PrintVidFilename()
{
    Data::Song *s = SongSelectScreen::GetCurrentSong();
    ASSERT(1361, s);
    Data::AudioVisual *av = s->GetAV();
    ASSERT(1363, av);
    const std::string &filename = av->GetVideoFilename();
    if (filename.empty())
    {
        zoePrintf("\n\nERROR:  Selected song has no video\n");
    }
    ASSERT(1369, ! filename.empty ());
}

/*
================
SongSelectScreen::DrawSongInfo

Draws the selected song's artist name and title along the bottom of the screen
================
*/
void SongSelectScreen::DrawSongInfo()
{
    zoeFont::Font f;
    f.SetSize(36.0f);
    f.SetColor(0xFFE46DFF);
    char buf[128];
    sprintf(buf, "%s", GetCurrentSong()->GetArtist()->GetName().c_str());
    zoeFont::PrintText(0.0f, 735.0f, 0.0f, 843.5f, 53.0f, buf, &f, zoeFont::RIGHT_ALIGN);
    f.SetSize(44.0f);
    f.SetColor(0xFFFFFFFF);
    sprintf(buf, "-  %s", GetCurrentSong()->GetName().c_str());
    zoeFont::PrintText(853.5f, 729.0f, 0.0f, 853.5f, 53.0f, buf, &f, zoeFont::LEFT_ALIGN);
}

/*
================
SongSelectScreen::StartGame

Sets the song and video, then fills in the singing settings or prepares the gig.
Requests the next screen and hides the cursors.
================
*/
void SongSelectScreen::StartGame()
{
    g_FE->PlaySound(kFrontEndSound_SINGIT_START);
    GameInput *input = g_FE->GetGameInput();
    input->m_cheatMode = false;
    input->m_videoFilename = GetCurrentSong()->GetAV()->GetVideoFilename();
    input->m_songId = GetCurrentSong()->GetID();
    if (m_screenMode == SCREEN_MODE_SOLO || m_screenMode == SCREEN_MODE_CHALLENGE_ONYOUROWN)
    {
        input->m_difficultyLevel[0] = GetDifficulty(0);
        input->m_songPlayer[0] = GetSongPartFilename(0);
        input->m_gameMode = GameInput::kSingle;
    }
    else if (m_screenMode == SCREEN_MODE_DUET)
    {
        // BUG: doesn't set m_numPlayers. After a single-mic duet it is still 1 when the players choose a new song and
        // have connected a second microphone, because only the menus before this screen set it to 2.
        input->m_gameMode = GameInput::kDuet;
        input->m_difficultyLevel[0] = GetDifficulty(0);
        input->m_songPlayer[0] = GetSongPartFilename(0);
        input->m_difficultyLevel[1] = GetDifficulty(1);
        input->m_songPlayer[1] = GetSongPartFilename(1);
    }
    else if (m_screenMode == SCREEN_MODE_SINGLE_MIC_DUET)
    {
        input->m_gameMode = GameInput::kSingleMicDuet;
        input->m_numPlayers = 1;
        input->m_difficultyLevel[0] = GetDifficulty(0);
        input->m_songPlayer[0] = GetSongPartFilename(0);
        input->m_difficultyLevel[1] = GetDifficulty(1);
        input->m_songPlayer[1] = GetSongPartFilename(1);
    }
    else if (m_screenMode == SCREEN_MODE_VERSUS)
    {
        input->m_songPlayer[0] = GetSongPartFilename(0);
        input->m_difficultyLevel[0] = GetDifficulty(0);
        input->m_songPlayer[1] = GetSongPartFilename(1);
        input->m_difficultyLevel[1] = GetDifficulty(1);
        input->m_gameMode = GameInput::kVersus;
    }
    else if (m_screenMode == SCREEN_MODE_GIG_SINGLE || m_screenMode == SCREEN_MODE_GIG_MULTI)
    {
        m_nextScreen = m_setList.PrepareGig();
    }
    else if (m_screenMode == SCREEN_MODE_TEAM_VERSUS)
    {
        input->m_songPlayer[0] = GetSongPartFilename(0);
        input->m_difficultyLevel[0] = GetDifficulty(0);
        input->m_songPlayer[1] = GetSongPartFilename(1);
        input->m_difficultyLevel[1] = GetDifficulty(1);
        input->m_gameMode = GameInput::kTeamVersus;
    }
    else if (m_screenMode == SCREEN_MODE_TEAM_DUET)
    {
        input->m_songPlayer[0] = GetSongPartFilename(0);
        input->m_difficultyLevel[0] = GetDifficulty(0);
        input->m_songPlayer[1] = GetSongPartFilename(1);
        input->m_difficultyLevel[1] = GetDifficulty(1);
        input->m_gameMode = GameInput::kTeamDuet;
    }
    input->m_hideOSD = m_screenMode == SCREEN_MODE_CHALLENGE_ONYOUROWN;
    TransitionTo(m_nextScreen);
    g_FE->SetAllCursorsHidden(true);
}

/*
================
SongSelectScreen::GetCurButtonGroup

Returns the active settings drawer button group: 0 for part selection, 1 for difficulty selection, or 0 otherwise
================
*/
int SongSelectScreen::GetCurButtonGroup()
{
    if (m_mode == Mode_Button_Part_Select)
    {
        return 0;
    }
    else if (m_mode == Mode_Button_Diff_Select)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

/*
================
SongSelectScreen::IsSinglePlayerGameMode

Returns whether the screen is running in a single-player mode (Solo, On Your Own, or Solo Gig)
================
*/
bool SongSelectScreen::IsSinglePlayerGameMode()
{
    bool soloGame = false;
    if (m_screenMode == SCREEN_MODE_SOLO || m_screenMode == SCREEN_MODE_CHALLENGE_ONYOUROWN || m_screenMode == SCREEN_MODE_GIG_SINGLE)
    {
        soloGame = true;
    }
    return soloGame;
}

/*
================
SongSelectScreen::IsSingleMicGameMode

Returns whether the current game mode uses only one microphone, including single-mic duet
================
*/
bool SongSelectScreen::IsSingleMicGameMode()
{
    return IsSinglePlayerGameMode() || m_screenMode == SCREEN_MODE_SINGLE_MIC_DUET;
}

/*
================
SongSelectScreen::ExitToMenuScreen

Hides the carousel scroll indicator bars and transitions back to the last menu screen
================
*/
void SongSelectScreen::ExitToMenuScreen()
{
    m_HorizontalBarTop->SetAlphaFloat(0.0f);
    m_HorizontalBarBottom->SetAlphaFloat(0.0f);
    TransitionTo(g_FE->GetLastMenuScreen()->GetName());
}

/*
================
SongSelectScreen::GetCurrentSong

Returns the song associated with the currently selected carousel card
================
*/
Data::Song *SongSelectScreen::GetCurrentSong()
{
    Data::Song *s = static_cast<Data::Song *>(m_cards.GetSelectedItemCardUserData());
    return s;
}

/*
================
SongSelectScreen::UpdateSongSelection

Moves the carousel and handles the drawer, menu exit and gig choices. Back removes the last gig pick when the drawer is closed and the list has songs.
The stick and direction buttons control the scroll indicators.
================
*/
void SongSelectScreen::UpdateSongSelection(zoePad::Pad *pad)
{
    if (m_blockPadInput)
    {
        return;
    }
    SongSelectScreen::m_cards.UpdateInput();
    if (pad == NULL)
    {
        return;
    }
    if (pad->IsPressed(zoePad::Pad::kGo, 0))
    {
        g_FE->PlaySound(kFrontEndSoundMenuSelect);
        FillinSongPartNames();
        m_quickPlayPulse = 0.5f;
        m_pulseDirection = 1;
        m_HorizontalBarTop->SetAlphaFloat(0.0f);
        m_HorizontalBarBottom->SetAlphaFloat(0.0f);
        if (m_mode == Mode_Song_Select_In)
        {
            if (IsGigMode() && m_numGigModeSongPicks >= 5) // SetList::MAX_SONGS
            {
                SetMode(Mode_Gig_Start);
            }
            else
            {
                TriggerTransition(true);
            }
        }
        else
        {
            UpdateGoButtonFlow();
        }
    }
    else if (pad->IsPressed(zoePad::Pad::kBack, 0))
    {
        if (m_mode == Mode_Song_Select_Out)
        {
            TriggerTransition(false);
        }
        else if (m_screenMode == SCREEN_MODE_GIG_SINGLE || m_screenMode == SCREEN_MODE_GIG_MULTI)
        {
            if (m_numGigModeSongPicks == 0)
            {
                g_FE->PlaySound(kFrontEndSoundMenuSelect);
                ExitToMenuScreen();
            }
            else
            {
                RemoveLastGigModeSong();
            }
        }
        else
        {
            g_FE->PlaySound(kFrontEndSoundMenuSelect);
            ExitToMenuScreen();
        }
    }
    else if (pad->IsPressed(zoePad::Pad::kRight, 0))
    {
        g_FE->PlaySound(kFrontEndSound_DRAW_NAVIGATE);
        if (m_mode == Mode_Song_Select_Out)
        {
            SetMode(Mode_Button_Diff_Select);
        }
        else if (m_mode == Mode_Song_Select_In && IsGigMode() && m_numGigModeSongPicks != 0)
        {
            SetMode(Mode_Gig_Start);
        }
    }
    else if (pad->IsPressed(zoePad::Pad::kLeft, 0))
    {
        g_FE->PlaySound(kFrontEndSound_DRAW_NAVIGATE);
        if (m_mode == Mode_Song_Select_Out)
        {
            SetMode(Mode_Button_Part_Select);
        }
        else if (m_mode == Mode_Song_Select_In && IsGigMode() && m_numGigModeSongPicks != 0)
        {
            SetMode(Mode_Gig_Start);
        }
    }
    else
    {
        float analogue_y_axis = pad->GetAxisValue(zoePad::Pad::kLeftStick, zoePad::Pad::kYAxis);
        static const float threshold = 0.5f;
        static const float multiplier = 4.0f;
        if (analogue_y_axis > threshold)
        {
            analogue_y_axis -= threshold;
            analogue_y_axis *= analogue_y_axis;
            analogue_y_axis *= multiplier;
            m_HorizontalBarTop->SetAlphaFloat(0.0f);
            m_HorizontalBarBottom->SetAlphaFloat(analogue_y_axis);
        }
        else if (analogue_y_axis < -threshold)
        {
            analogue_y_axis += threshold;
            analogue_y_axis *= analogue_y_axis;
            analogue_y_axis *= multiplier;
            m_HorizontalBarTop->SetAlphaFloat(fabs(analogue_y_axis));
            m_HorizontalBarBottom->SetAlphaFloat(0.0f);
        }
        else if (pad->IsHeld(zoePad::Pad::kUp))
        {
            m_HorizontalBarTop->SetAlphaFloat(1.0f);
            m_HorizontalBarBottom->SetAlphaFloat(0.0f);
        }
        else if (pad->IsHeld(zoePad::Pad::kDown))
        {
            m_HorizontalBarTop->SetAlphaFloat(0.0f);
            m_HorizontalBarBottom->SetAlphaFloat(1.0f);
        }
        else
        {
            m_HorizontalBarTop->SetAlphaFloat(0.0f);
            m_HorizontalBarBottom->SetAlphaFloat(0.0f);
        }
        if (IsGigMode())
        {
            // Right was already tested above, so this path requires the second read to change.
            if (pad->IsPressed(zoePad::Pad::kRight, 0) && m_numGigModeSongPicks > 0)
            {
                g_FE->PlaySound(kFrontEndSound_DRAW_NAVIGATE);
                SetMode(Mode_Button_SingIt);
            }
        }
    }
}

/*
================
SongSelectScreen::UpdatePlayer1SongSettingsSelect

Handles controller input in the part and difficulty settings drawer, stepping forward on Go, stepping back on Back, or moving the selection
================
*/
void SongSelectScreen::UpdatePlayer1SongSettingsSelect(zoePad::Pad *pad)
{
    if (m_blockPadInput)
    {
        return;
    }
    if (pad->IsPressed(zoePad::Pad::kGo, 0))
    {
        UpdateGoButtonFlow();
        g_FE->PlaySound(kFrontEndSound_DRAW_SELECT);
    }
    else if (pad->IsPressed(zoePad::Pad::kBack, 0))
    {
        g_FE->PlaySound(kFrontEndSoundMenuSelect);
        UpdateBackButtonFlow();
    }
    else
    {
        UpdatePartDiffControls(GetCurButtonGroup());
    }
}

/*
================
SongSelectScreen::DoOpenButtonFlow

Sets the initial settings drawer focus once it finishes rolling open, starting on difficulty select for modes with a shared part and part select otherwise
================
*/
void SongSelectScreen::DoOpenButtonFlow()
{
    if (IsSinglePlayerGameMode())
    {
        SetMode(Mode_Button_Part_Select);
    }
    if (!IsSinglePlayerGameMode())
    {
        if (m_screenMode == SCREEN_MODE_VERSUS || m_screenMode == SCREEN_MODE_TEAM_VERSUS || m_screenMode == SCREEN_MODE_SINGLE_MIC_DUET)
        {
            SetMode(Mode_Button_Diff_Select);
        }
        else
        {
            SetMode(Mode_Button_Part_Select);
        }
    }
}

/*
================
SongSelectScreen::UpdateGoButtonFlow

Advances the settings drawer focus through part select, difficulty select, player two's settings where applicable, and finally the Sing It button
================
*/
void SongSelectScreen::UpdateGoButtonFlow()
{
    if (IsSinglePlayerGameMode())
    {
        if (m_mode == Mode_Song_Select_Out)
        {
            SetMode(Mode_Button_Part_Select);
        }
        else if (m_mode == Mode_Button_Part_Select)
        {
            SetMode(Mode_Button_Diff_Select);
        }
        else if (m_mode == Mode_Button_Diff_Select)
        {
            SetMode(Mode_Button_SingIt);
        }
        SetMode(m_mode);
    }
    if (!IsSinglePlayerGameMode())
    {
        if (m_screenMode == SCREEN_MODE_VERSUS || m_screenMode == SCREEN_MODE_TEAM_VERSUS || m_screenMode == SCREEN_MODE_SINGLE_MIC_DUET)
        {
            if (m_activePlayer == 0)
            {
                if (m_mode == Mode_Song_Select_Out)
                {
                    SetMode(Mode_Button_Diff_Select);
                }
                else if (m_mode == Mode_Button_Part_Select)
                {
                    SetMode(Mode_Button_Diff_Select);
                }
                else if (m_mode == Mode_Button_Diff_Select)
                {
                    if (m_screenMode == SCREEN_MODE_SINGLE_MIC_DUET)
                    {
                        SetMode(Mode_Button_SingIt);
                    }
                    else
                    {
                        ToggleActivePlayer();
                        SetMode(Mode_Button_Diff_Select);
                    }
                }
            }
            else if (m_activePlayer == 1)
            {
                if (m_mode == Mode_Song_Select_Out)
                {
                    SetMode(Mode_Button_Diff_Select);
                }
                else if (m_mode == Mode_Button_Part_Select)
                {
                    SetMode(Mode_Button_Diff_Select);
                }
                else if (m_mode == Mode_Button_Diff_Select)
                {
                    SetMode(Mode_Button_SingIt);
                }
            }
        }
        else
        {
            if (m_activePlayer == 0)
            {
                if (m_mode == Mode_Song_Select_Out)
                {
                    SetMode(Mode_Button_Part_Select);
                }
                else if (m_mode == Mode_Button_Part_Select)
                {
                    SetMode(Mode_Button_Diff_Select);
                }
                else if (m_mode == Mode_Button_Diff_Select)
                {
                    ToggleActivePlayer();
                    SetMode(Mode_Button_Part_Select);
                }
            }
            else if (m_activePlayer == 1)
            {
                if (m_mode == Mode_Song_Select_Out)
                {
                    SetMode(Mode_Button_Part_Select);
                }
                else if (m_mode == Mode_Button_Part_Select)
                {
                    SetMode(Mode_Button_Diff_Select);
                }
                else if (m_mode == Mode_Button_Diff_Select)
                {
                    SetMode(Mode_Button_SingIt);
                }
            }
            SetMode(m_mode);
        }
    }
}

/*
================
SongSelectScreen::UpdateBackButtonFlow

Steps the settings drawer focus backward from Sing It through difficulty, part, player one's settings where applicable, and back to the song carousel
================
*/
void SongSelectScreen::UpdateBackButtonFlow()
{
    if (IsSinglePlayerGameMode())
    {
        if (m_mode == Mode_Button_SingIt)
        {
            SetMode(Mode_Button_Diff_Select);
        }
        else if (m_mode == Mode_Button_Diff_Select)
        {
            SetMode(Mode_Button_Part_Select);
        }
        else
        {
            SetMode(Mode_Song_Select_Out);
        }
    }
    if (!IsSinglePlayerGameMode())
    {
        if (m_screenMode == SCREEN_MODE_VERSUS || m_screenMode == SCREEN_MODE_TEAM_VERSUS || m_screenMode == SCREEN_MODE_SINGLE_MIC_DUET)
        {
            if (m_activePlayer == 0)
            {
                if (m_mode == Mode_Button_SingIt)
                {
                    SetMode(Mode_Button_Diff_Select);
                }
                else if (m_mode == Mode_Button_Diff_Select)
                {
                    SetMode(Mode_Song_Select_Out);
                }
                else
                {
                    SetMode(Mode_Song_Select_Out);
                }
            }
            else if (m_activePlayer == 1)
            {
                if (m_mode == Mode_Button_SingIt)
                {
                    SetMode(Mode_Button_Diff_Select);
                }
                else if (m_mode == Mode_Button_Diff_Select)
                {
                    ToggleActivePlayer();
                    SetMode(Mode_Button_Diff_Select);
                }
                else
                {
                    ToggleActivePlayer();
                    SetMode(Mode_Button_Diff_Select);
                }
            }
        }
        else if (m_activePlayer == 0)
        {
            if (m_mode == Mode_Button_SingIt)
            {
                SetMode(Mode_Button_Diff_Select);
            }
            else if (m_mode == Mode_Button_Diff_Select)
            {
                SetMode(Mode_Button_Part_Select);
            }
            else
            {
                SetMode(Mode_Song_Select_Out);
            }
        }
        else if (m_activePlayer == 1)
        {
            if (m_mode == Mode_Button_SingIt)
            {
                SetMode(Mode_Button_Diff_Select);
            }
            else if (m_mode == Mode_Button_Diff_Select)
            {
                SetMode(Mode_Button_Part_Select);
            }
            else
            {
                ToggleActivePlayer();
                SetMode(Mode_Button_Diff_Select);
            }
        }
    }
}

/*
================
SongSelectScreen::UpdateSingItButton

Go starts the song or adds it to the gig unless the controller points at the TV.
Right selects parts, Left selects difficulty and Back retraces the settings.
================
*/
void SongSelectScreen::UpdateSingItButton(zoePad::Pad *pad)
{
    if (m_blockPadInput)
    {
        return;
    }
    if (pad->IsPressed(zoePad::Pad::kGo, 0))
    {
        if (!pad->IsPointingAtTV())
        {
            if (IsGigMode())
            {
                AddGigModeSong();
                TriggerTransition(false);
            }
            else
            {
                StartGame();
            }
        }
    }
    else if (pad->IsPressed(zoePad::Pad::kRight, 0))
    {
        g_FE->PlaySound(kFrontEndSound_DRAW_NAVIGATE);
        SetMode(Mode_Button_Part_Select);
    }
    else if (pad->IsPressed(zoePad::Pad::kLeft, 0))
    {
        g_FE->PlaySound(kFrontEndSound_DRAW_NAVIGATE);
        SetMode(Mode_Button_Diff_Select);
    }
    else if (pad->IsPressed(zoePad::Pad::kBack, 0))
    {
        g_FE->PlaySound(kFrontEndSoundMenuSelect);
        UpdateBackButtonFlow();
    }
}

/*
================
SongSelectScreen::UpdateGigStart

Back, Left and Right return to the carousel. Go starts the gig unless the controller points at the TV.
================
*/
void SongSelectScreen::UpdateGigStart(zoePad::Pad *pad)
{
    if (m_blockPadInput)
    {
        return;
    }
    if (pad->IsPressed(zoePad::Pad::kBack, 0) || pad->IsPressed(zoePad::Pad::kRight, 0) || pad->IsPressed(zoePad::Pad::kLeft, 0))
    {
        g_FE->PlaySound(kFrontEndSound_DRAW_NAVIGATE);
        SetMode(Mode_Song_Select_In);
    }
    else if (pad->IsPressed(zoePad::Pad::kGo, 0))
    {
        if (!pad->IsPointingAtTV())
        {
            StartGame();
        }
    }
}

/*
================
SongSelectScreen::parsePartName

Returns a localised label if the name contains "Cast", "Part 1" or "Part 2", in that order. Otherwise returns the original name.
================
*/
std::string SongSelectScreen::parsePartName(std::string s_pt)
{
    std::string s_return;
    std::string temp_string;
    std::string s_HSM_cast;
    std::string s_cast;
    unsigned int pos_found = s_pt.find("Cast", 0);
    bool found = pos_found != std::string::npos;
    if (found)
    {
        s_return = Language::GetString(322);
        return s_return;
    }
    else
    {
        pos_found = s_pt.find("Part 1", 0);
        found = pos_found != std::string::npos;
        if (found)
        {
            s_return = Language::GetString(195);
            return s_return;
        }
        else
        {
            pos_found = s_pt.find("Part 2", 0);
            found = pos_found != std::string::npos;
            if (found)
            {
                s_return = Language::GetString(196);
                return s_return;
            }
            else
            {
                return s_pt;
            }
        }
    }
}

/*
================
SongSelectScreen::FillinSongPartNames

Populates the three part selection button labels from the selected song's parts, clearing labels for parts disabled by the active part mode
================
*/
void SongSelectScreen::FillinSongPartNames()
{
    glScene::Text *button01 = (glScene::Text *) m_PartSelectButtonsText[0];
    glScene::Text *button02 = (glScene::Text *) m_PartSelectButtonsText[1];
    glScene::Text *button03 = (glScene::Text *) m_PartSelectButtonsText[2];
    button01->m_text = parsePartName(GetCurrentSong()->GetSongPartData(Data::SONG_PART_SOLO)->GetName());
    button02->m_text = parsePartName(GetCurrentSong()->GetSongPartData(Data::SONG_PART_1)->GetName());
    button03->m_text = parsePartName(GetCurrentSong()->GetSongPartData(Data::SONG_PART_2)->GetName());
    if (m_partMode == 0)
    {
        return;
    }
    if (m_partMode == 2)
    {
        button01->m_text = "";
    }
    else
    {
        button02->m_text = "";
        button03->m_text = "";
    }
}

/*
================
SongSelectScreen::GetNumSongs

Subtracts the cached academy count from the number of songs in the content pack
================
*/
int SongSelectScreen::GetNumSongs()
{
    int num = g_contentPack->m_songs.size();
    num -= g_numAcademySongs;
    return num;
}

/*
================
SongSelectScreen::GetSongPartFilename

Returns the song data filename for the given player's currently selected part
================
*/
std::string SongSelectScreen::GetSongPartFilename(int playerNum)
{
    std::string filename;
    if (m_selectedButton[0][playerNum] == Data::SONG_PART_SOLO)
    {
        filename = GetCurrentSong()->GetSongPartData(Data::SONG_PART_SOLO)->GetFilename();
    }
    else if (m_selectedButton[0][playerNum] == Data::SONG_PART_1)
    {
        filename = GetCurrentSong()->GetSongPartData(Data::SONG_PART_1)->GetFilename();
    }
    else if (m_selectedButton[0][playerNum] == Data::SONG_PART_2)
    {
        filename = GetCurrentSong()->GetSongPartData(Data::SONG_PART_2)->GetFilename();
    }
    else
    {
        zoePrintf("Invalid song part!");
        ASSERT(2237, false);
    }
    return filename;
}

/*
================
SongSelectScreen::GetDifficulty

Returns the difficulty level corresponding to the given player's currently selected difficulty button
================
*/
GameInput::DifficultyLevel SongSelectScreen::GetDifficulty(int playerNum)
{
    GameInput::DifficultyLevel difficultyLevel = GameInput::kEasy;
    switch (m_selectedButton[1][playerNum])
    {
    case GameInput::kEasy:
        difficultyLevel = GameInput::kEasy;
        break;
    case GameInput::kMedium:
        difficultyLevel = GameInput::kMedium;
        break;
    case GameInput::kHard:
        difficultyLevel = GameInput::kHard;
        break;
    default:
        zoePrintf("Invalid difficulty!");
        ASSERT(2262, false);
    }
    return difficultyLevel;
}

/*
================
SongSelectScreen::MapControllerAnalogue

Enables or disables mapping player one's left analogue stick to digital direction inputs
================
*/
void SongSelectScreen::MapControllerAnalogue(bool analogueAsDigital)
{
    zoePad::Pad *pad = g_FE->GetController(0);
    zoePad::Pad::DigitalPadId padDig = analogueAsDigital ? zoePad::Pad::kDirectionPad : zoePad::Pad::kNoPad;
    pad->MapStickAsDigital(zoePad::Pad::kLeftStick, padDig);
}

/*
================
SongSelectScreen::UpdatePartDiffControls

Handles directional and scroll-wheel input in the part or difficulty list, moving the active player's selection or shifting focus to the carousel or Sing It
================
*/
void SongSelectScreen::UpdatePartDiffControls(int buttonGroup)
{
    if (m_blockPadInput)
    {
        return;
    }
    int playerNum = m_activePlayer;
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        if (pad->IsPressed(zoePad::Pad::kRight, 0))
        {
            g_FE->PlaySound(kFrontEndSound_DRAW_NAVIGATE);
            if (IsPartMode(m_mode))
            {
                SetMode(Mode_Song_Select_Out);
            }
            else
            {
                SetMode(Mode_Button_SingIt);
            }
        }
        else if (pad->IsPressed(zoePad::Pad::kLeft, 0))
        {
            g_FE->PlaySound(kFrontEndSound_DRAW_NAVIGATE);
            if (IsDiffMode(m_mode))
            {
                SetMode(Mode_Song_Select_Out);
            }
            else
            {
                SetMode(Mode_Button_SingIt);
            }
        }
        else if (pad->IsPressed(zoePad::Pad::kUp, 0) || pad->GetWheelDelta() > 0)
        {
            g_FE->PlaySound(kFrontEndSound_DRAW_NAVIGATE);
            MoveSelectedButtonUp(buttonGroup, playerNum);
        }
        else if (pad->IsPressed(zoePad::Pad::kDown, 0) || pad->GetWheelDelta() < 0)
        {
            g_FE->PlaySound(kFrontEndSound_DRAW_NAVIGATE);
            MoveSelectedButtonDown(buttonGroup, playerNum);
        }
    }
}

/*
================
SongSelectScreen::UpdateMicrophoneDisplay

Updates the alpha of both microphone indicator sprites from their live playback loudness
================
*/
void SongSelectScreen::UpdateMicrophoneDisplay(float elapsed)
{
    for (unsigned int i = 0; i < 2; i++)
    {
        float val = Audio::GetMicPlayback2Loudness(i);
        val *= 3.0f;
        zoeMath::Clamp(val, 0.0f, 1.0f);
        unsigned int a = val * 255.0f;
        unsigned int c = 0xFFFFFF00;
        c |= a;
        m_Mic[i]->m_color = c;
    }
}

/*
================
SongSelectScreen::UpdatePointerControls

Returns whether pad input is blocked. The pointer itself has no effect here.
================
*/
bool SongSelectScreen::UpdatePointerControls(zoePad::Pad *pad)
{
    if (m_blockPadInput)
    {
        return true;
    }
    return false;
}

/*
================
SongSelectScreen::GetMinimumButton

Skips the solo button when the two singers must choose separate parts. Other lists start at zero.
================
*/
int SongSelectScreen::GetMinimumButton(int buttonGroup)
{
    if (buttonGroup == 0 && m_partMode == 2)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

/*
================
SongSelectScreen::GetMaximumButton

Returns the exclusive upper bound of selectable button indices for the given settings drawer group (0 for parts, 1 for difficulty)
================
*/
int SongSelectScreen::GetMaximumButton(int buttonGroup)
{
    if (buttonGroup == 0 && m_partMode == 1)
    {
        return 1;
    }
    else
    {
        return GROUP_NUM_BUTTONS;
    }
}

/*
================
SongSelectScreen::MoveSelectedButtonUp

Moves the given player's selection up one entry in the part or difficulty list, wrapping from the top to the bottom, and repositions the selection marker
================
*/
void SongSelectScreen::MoveSelectedButtonUp(int buttonGroup, int playerNum)
{
    if (m_selectedButton[buttonGroup][playerNum] > GetMinimumButton(buttonGroup))
    {
        m_selectedButton[buttonGroup][playerNum]--;
    }
    else if (m_selectedButton[buttonGroup][playerNum] == GetMinimumButton(buttonGroup))
    {
        m_selectedButton[buttonGroup][playerNum] = GetMaximumButton(buttonGroup) - 1;
    }
    else
    {
        ASSERT(2694, 0);
    }
    glScene::NodeGroup *selectedButton = GetSelectedButton(-1);
    selectedButton->m_position.SetY(-75.0f + m_selectedButton[buttonGroup][playerNum] * 75.0f);
    DisplayCorrectP2SelectionButton(playerNum);
}

/*
================
SongSelectScreen::MoveSelectedButtonDown

Moves the given player's selection down one entry in the part or difficulty list, wrapping from the bottom to the top, and repositions the selection marker
================
*/
void SongSelectScreen::MoveSelectedButtonDown(int buttonGroup, int playerNum)
{
    if (m_selectedButton[buttonGroup][playerNum] < GetMaximumButton(buttonGroup) - 1)
    {
        m_selectedButton[buttonGroup][playerNum]++;
    }
    else if (m_selectedButton[buttonGroup][playerNum] == GetMaximumButton(buttonGroup) - 1)
    {
        m_selectedButton[buttonGroup][playerNum] = GetMinimumButton(buttonGroup);
    }
    else
    {
        ASSERT(2724, 0);
    }
    glScene::NodeGroup *selectedButton = GetSelectedButton(-1);
    selectedButton->m_position.SetY(-75.0f + m_selectedButton[buttonGroup][playerNum] * 75.0f);
    DisplayCorrectP2SelectionButton(playerNum);
}

/*
================
SongSelectScreen::SetDefaultButtonSelections

Resets both players' song part selections for the active part mode and sets difficulty to Medium, then positions the selection markers
================
*/
void SongSelectScreen::SetDefaultButtonSelections()
{
    if (m_partMode == 0)
    {
        m_selectedButton[0][0] = Data::SONG_PART_SOLO;
        m_selectedButton[0][1] = Data::SONG_PART_SOLO;
        m_selectedButton[1][0] = GameInput::kMedium;
        m_selectedButton[1][1] = GameInput::kMedium;
    }
    else if (m_partMode == 2)
    {
        m_selectedButton[0][0] = Data::SONG_PART_1;
        m_selectedButton[0][1] = Data::SONG_PART_2;
        m_selectedButton[1][0] = GameInput::kMedium;
        m_selectedButton[1][1] = GameInput::kMedium;
    }
    else
    {
        m_selectedButton[0][0] = Data::SONG_PART_SOLO;
        m_selectedButton[0][1] = Data::SONG_PART_SOLO;
        m_selectedButton[1][0] = GameInput::kMedium;
        m_selectedButton[1][1] = GameInput::kMedium;
    }
    SetButtonPositions();
}

/*
================
SongSelectScreen::SetButtonPositions

Places each marker on its player's selection. The shared markers follow player two.
================
*/
void SongSelectScreen::SetButtonPositions()
{
    m_PartSelectButtonSelectedP1->m_position = m_PartSelectButtons[m_selectedButton[0][0]]->m_position;
    m_PartSelectButtonSelectedP2->m_position = m_PartSelectButtons[m_selectedButton[0][1]]->m_position;
    m_PartSelectButtonSelectedBoth->m_position = m_PartSelectButtons[m_selectedButton[0][1]]->m_position;
    m_DifficultySelectButtonSelectedP1->m_position = m_DifficultySelectButtons[m_selectedButton[1][0]]->m_position;
    m_DifficultySelectButtonSelectedP2->m_position = m_DifficultySelectButtons[m_selectedButton[1][1]]->m_position;
    m_DifficultySelectButtonSelectedBoth->m_position = m_DifficultySelectButtons[m_selectedButton[1][1]]->m_position;
}

/*
================
SongSelectScreen::UpdateSelectedButtonPos

Plays the drawer selection sound, moves the active selection marker to match the player's chosen button, and refreshes the player two marker state
================
*/
void SongSelectScreen::UpdateSelectedButtonPos(int buttonGroup, int playerNum)
{
    g_FE->PlaySound(kFrontEndSound_DRAW_SELECT);
    glScene::NodeGroup *selectedButton = GetSelectedButton(buttonGroup);
    selectedButton->m_position.SetY(-75.0f + m_selectedButton[buttonGroup][playerNum] * 75.0f);
    DisplayCorrectP2SelectionButton(playerNum);
}

/*
================
SongSelectScreen::UpdateHighlightButtonPos

Positions the part or difficulty hover highlight to match the highlighted button index for the given group
================
*/
void SongSelectScreen::UpdateHighlightButtonPos(int buttonGroup)
{
    if (buttonGroup == 0)
    {
        m_PartSelectButtonHighlight->m_position.SetY(-75.0f + m_highlightdButton[buttonGroup] * 75.0f);
    }
    else if (buttonGroup == 1)
    {
        m_DifficultySelectButtonHighlight->m_position.SetY(-75.0f + m_highlightdButton[buttonGroup] * 75.0f);
    }
}

/*
================
SongSelectScreen::DisplayCorrectP2SelectionButton

Keeps duet parts distinct and single-mic duet difficulties synced between players, toggles the P1, P2, and shared markers, and updates their positions
================
*/
void SongSelectScreen::DisplayCorrectP2SelectionButton(int activePlayerNum)
{
    if (m_partMode == 2)
    {
        if (m_selectedButton[0][0] == m_selectedButton[0][1])
        {
            int activePart = m_selectedButton[0][activePlayerNum];
            ASSERT(2836, activePlayerNum < 2);
            ASSERT(2837, activePart==Data::SONG_PART_1 || activePart==Data::SONG_PART_2);
            m_selectedButton[0][activePlayerNum == 0 ? 1 : 0] = activePart == Data::SONG_PART_1 ? Data::SONG_PART_2 : Data::SONG_PART_1;
        }
    }
    if (m_screenMode == SCREEN_MODE_SINGLE_MIC_DUET)
    {
        m_selectedButton[1][activePlayerNum == 0 ? 1 : 0] = m_selectedButton[1][activePlayerNum];
    }
    if (!IsSinglePlayerGameMode())
    {
        bool same = m_selectedButton[0][0] == m_selectedButton[0][1];
        m_PartSelectButtonSelectedBoth->m_visible = same;
        m_PartSelectButtonSelectedP1->m_visible = !same;
        m_PartSelectButtonSelectedP2->m_visible = !same;
        same = m_selectedButton[1][0] == m_selectedButton[1][1];
        m_DifficultySelectButtonSelectedBoth->m_visible = same;
        m_DifficultySelectButtonSelectedP1->m_visible = !same;
        m_DifficultySelectButtonSelectedP2->m_visible = !same;
        SetButtonPositions();
    }
}

/*
================
SongSelectScreen::GetSelectedButton

Returns the active player's marker. Only player two gets the shared marker for equal choices.
A positive group overrides the current one.
================
*/
glScene::NodeGroup *SongSelectScreen::GetSelectedButton(int forceButtonGroup)
{
    int currentButtonGroup = GetCurButtonGroup();
    if (forceButtonGroup > 0)
    {
        currentButtonGroup = forceButtonGroup;
        ASSERT(2880, currentButtonGroup>0 && currentButtonGroup < NUM_BUTTON_GROUPS);
    }
    glScene::NodeGroup *selectedButton = NULL;
    if (currentButtonGroup == 0)
    {
        if (m_activePlayer == 0)
        {
            selectedButton = m_PartSelectButtonSelectedP1;
        }
        else if (m_activePlayer == 1)
        {
            if (m_selectedButton[0][0] == m_selectedButton[0][1])
            {
                selectedButton = m_PartSelectButtonSelectedBoth;
            }
            else
            {
                selectedButton = m_PartSelectButtonSelectedP2;
            }
        }
    }
    else if (currentButtonGroup == 1)
    {
        if (m_activePlayer == 0)
        {
            selectedButton = m_DifficultySelectButtonSelectedP1;
        }
        else if (m_activePlayer == 1)
        {
            if (m_selectedButton[1][0] == m_selectedButton[1][1])
            {
                selectedButton = m_DifficultySelectButtonSelectedBoth;
            }
            else
            {
                selectedButton = m_DifficultySelectButtonSelectedP2;
            }
        }
    }
    return selectedButton;
}

/*
================
UpdatePulse

Oscillates pulseVal between 0 and 0.5 by change each step, reversing pulseDir at each bound
================
*/
void UpdatePulse(float &pulseVal, int &pulseDir, float change)
{
    if (pulseDir == 0)
    {
        pulseVal += change;
        if (pulseVal >= 0.5f)
        {
            pulseVal = 0.5f;
            pulseDir = 1;
        }
    }
    else
    {
        pulseVal -= change;
        if (pulseVal <= 0.0f)
        {
            pulseVal = 0.0f;
            pulseDir = 0;
        }
    }
}

/*
================
SongSelectScreen::FadeHighlightButton

Pulses the carousel, button or settings highlights. When start pulsing is off, the Sing It and gig start highlights use a fixed alpha of 100.
================
*/
void SongSelectScreen::FadeHighlightButton(const float elapsed)
{
    UpdatePulse(m_quickPlayPulse, m_pulseDirection, elapsed);
    unsigned int a = m_quickPlayPulse * 2.0f * 255.0f;
    unsigned int c = 0xFFFFFF00;
    c |= a;
    if (m_mode == Mode_Button_SingIt)
    {
        if (!m_UpdateStartPulse)
        {
            m_quickPlayPulse = 0.0f;
            m_pulseDirection = 1;
            c = 0xFFFFFF64;
        }
        m_SingItButtonHighlight->m_color = c;
    }
    else if (m_mode == Mode_Gig_Start)
    {
        if (!m_UpdateStartPulse)
        {
            m_quickPlayPulse = 0.0f;
            m_pulseDirection = 1;
            c = 0xFFFFFF64;
        }
        m_SingItGigButtonHighlight->m_color = c;
    }
    else if (m_mode == Mode_Song_Select_In || m_mode == Mode_Song_Select_Out)
    {
        m_CarouselHighlight->m_color = c;
    }
    else if (GetCurButtonGroup() == 1)
    {
        m_DifficultySelectButtonHighlight->m_color = c;
        if (m_activePlayer == 0)
        {
            m_DifficultySelectHighlightP1->m_color = c;
        }
        else
        {
            m_DifficultySelectHighlightP2->m_color = c;
        }
    }
    else if (GetCurButtonGroup() == 0)
    {
        m_PartSelectButtonHighlight->m_color = c;
        if (m_activePlayer == 0)
        {
            m_PartSelectHighlightP1->m_color = c;
        }
        else
        {
            m_PartSelectHighlightP2->m_color = c;
        }
    }
}

/*
================
SongSelectScreen::SelectCarousel

Hides the other focus highlights and shows the song carousel highlight
================
*/
void SongSelectScreen::SelectCarousel()
{
    HideOptionalButtons();
    m_CarouselHighlight->m_visible = true;
}

/*
================
SongSelectScreen::HideOptionalButtons

Hides all button, carousel, and rollout focus highlight overlays on the song select screen
================
*/
void SongSelectScreen::HideOptionalButtons()
{
    m_SingItButtonHighlight->m_visible = false;
    m_SingItGigButtonHighlight->m_visible = false;
    m_PartSelectButtonHighlight->m_visible = false;
    m_PartSelectHighlightP1->m_visible = false;
    m_PartSelectHighlightP2->m_visible = false;
    m_DifficultySelectButtonHighlight->m_visible = false;
    m_DifficultySelectHighlightP1->m_visible = false;
    m_DifficultySelectHighlightP2->m_visible = false;
    m_CarouselHighlight->m_visible = false;
    m_RolloutLeftSideHighlightP1->m_visible = false;
    m_RolloutRightSideHighlightP1->m_visible = false;
    m_RolloutLeftSideHighlightP2->m_visible = false;
    m_RolloutRightSideHighlightP2->m_visible = false;
}

/*
================
SongSelectScreen::SelectButtonGroup

Shows the active player's rollout and column highlight for part (0) or difficulty (1) selection.
Updates the info bar prompt for that choice and resets the highlight pulse.
================
*/
void SongSelectScreen::SelectButtonGroup(int buttonGroup)
{
    HideOptionalButtons();
    char buffer[256] = "";
    strcat(buffer, Language::GetString(296));
    strcat(buffer, " ");
    if (buttonGroup == 0)
    {
        if (m_activePlayer == 0)
        {
            m_RolloutLeftSideHighlightP1->m_visible = true;
            m_PartSelectHighlightP1->m_visible = true;
            m_PartSelectHighlightP1->m_color = 0xFFFFFF00;
            strcat(buffer, Language::GetString(73));
        }
        else
        {
            m_RolloutLeftSideHighlightP2->m_visible = true;
            m_PartSelectHighlightP2->m_visible = true;
            m_PartSelectHighlightP2->m_color = 0xFFFFFF00;
            strcat(buffer, Language::GetString(74));
        }
    }
    else if (buttonGroup == 1)
    {
        if (m_activePlayer == 0)
        {
            m_RolloutRightSideHighlightP1->m_visible = true;
            m_DifficultySelectHighlightP1->m_visible = true;
            m_DifficultySelectHighlightP1->m_color = 0xFFFFFF00;
            strcat(buffer, Language::GetString(75));
        }
        else
        {
            m_RolloutRightSideHighlightP2->m_visible = true;
            m_DifficultySelectHighlightP2->m_visible = true;
            m_DifficultySelectHighlightP2->m_color = 0xFFFFFF00;
            strcat(buffer, Language::GetString(76));
        }
    }
    strcat(buffer, "  ");
    strcat(buffer, Language::GetString(295));
    strcat(buffer, " ");
    m_InfoBarOverlay->m_text = buffer;
    m_quickPlayPulse = 0.0f;
    m_pulseDirection = 1;
}

/*
================
SongSelectScreen::SelectSingItButton

Shows the Sing It button highlight and resets its pulse animation
================
*/
void SongSelectScreen::SelectSingItButton()
{
    m_SingItButtonHighlight->m_visible = true;
    m_quickPlayPulse = 0.0f;
    m_pulseDirection = 1;
}

/*
================
SongSelectScreen::AddGigModeSong

Appends the selected song and both players' part and difficulty choices to the gig setlist, up to five songs.
Updates the next gig slot label, runs its reveal animation, plays the add sound, shows the start button, and refreshes the info bar.
================
*/
void SongSelectScreen::AddGigModeSong()
{
    if (m_numGigModeSongPicks >= 5) // SetList::MAX_SONGS
    {
        return;
    }
    m_numGigModeSongPicks++;
    if (m_numGigModeSongPicks == 1)
    {
        m_SingItButtonNormal->m_visible = true;
        m_SingItButtonText->m_visible = false;
    }
    char textName[128];
    sprintf(textName, "SongSelect_Gig_Button0%d_txt", m_numGigModeSongPicks);
    glScene::Text *button_text = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, textName);
    ASSERT(3162, button_text);
    button_text->m_text = GetCurrentSong()->GetName();
    char scriptName[128];
    sprintf(scriptName, "ShowGigButton%d", m_numGigModeSongPicks);
    m_worldHelper.RunGlSceneScript(scriptName);
    m_setList.AddSong(GetCurrentSong()->GetID());
    GameInput &gameInput = m_setList.GetSongInfo(m_setList.GetSongCount() - 1);
    gameInput.m_difficultyLevel[0] = GetDifficulty(0);
    gameInput.m_songPlayer[0] = GetSongPartFilename(0);
    gameInput.m_difficultyLevel[1] = GetDifficulty(1);
    gameInput.m_songPlayer[1] = GetSongPartFilename(1);
    g_FE->PlaySound(kFrontEndSound_GIG_ADD);
    m_SingItButtonNormal->m_visible = true;
    m_SingItButtonText->m_visible = true;
    SetInfoText();
}

/*
================
SongSelectScreen::RemoveLastGigModeSong

Removes the last picked song from the gig setlist, hides its slot with an animation, and plays the remove sound.
Hides the start button and returns to carousel mode when no gig songs remain, then refreshes the info bar.
================
*/
void SongSelectScreen::RemoveLastGigModeSong()
{
    char scriptName[128];
    sprintf(scriptName, "HideGigButton%d", m_numGigModeSongPicks);
    m_worldHelper.RunGlSceneScript(scriptName);
    m_numGigModeSongPicks--;
    m_setList.RemoveSong(m_setList.GetSongCount() - 1);
    g_FE->PlaySound(kFrontEndSound_GIG_REMOVE);
    if (m_numGigModeSongPicks == 0)
    {
        m_SingItButtonNormal->m_visible = false;
        m_SingItButtonText->m_visible = false;
        SetMode(Mode_Song_Select_In);
    }
    SetInfoText();
}

/*
================
SongSelectScreen::MsgBoxCallbackMaybeExit

Returns to the last menu for result 1. Otherwise the next unblocked input update skips the controller.
================
*/
void SongSelectScreen::MsgBoxCallbackMaybeExit(void *pParam, int result)
{
    if (result == 1)
    {
        static_cast<SongSelectScreen *>(pParam)->ExitToMenuScreen();
    }
    else
    {
        static_cast<SongSelectScreen *>(pParam)->m_justExitedMessageBox = true;
    }
}

/*
================
SongSelectScreen::SetupThumbVideo

Resets the song preview video to its idle state and clears the carousel hold timer and worker-thread flags
================
*/
void SongSelectScreen::SetupThumbVideo()
{
    m_cardVideoState = 3; // idle
    m_carouselNotMovingForSec = 0.0f;
    zthread_mutex_lock(&g_videoMutex);
    g_cardVideo = NULL;
    zthread_mutex_unlock(&g_videoMutex);
    zthread_mutex_lock(&g_loadedVideoMutex);
    g_loadedVideo = false;
    zthread_mutex_unlock(&g_loadedVideoMutex);
    zthread_mutex_lock(&g_closedVideoMutex);
    g_closedVideo = false;
    zthread_mutex_unlock(&g_closedVideoMutex);
}

/*
================
SongSelectScreen::DestroyThumbVideo

Waits for a worker that still loads or closes the preview, removes what is open and marks the preview idle
================
*/
void SongSelectScreen::DestroyThumbVideo()
{
    if (m_cardVideoState == 0) // loading
    {
        zthread_join(&m_loadVideoThread, NULL);
        zthread_destroy(&m_loadVideoThread);
        zthread_mutex_lock(&g_videoMutex);
        g_videoSystem->RemoveVideo(g_cardVideo);
        g_cardVideo = NULL;
        zthread_mutex_unlock(&g_videoMutex);
    }
    else if (m_cardVideoState == 1) // closing
    {
        zthread_join(&m_closeVideoThread, NULL);
        zthread_destroy(&m_closeVideoThread);
    }
    else if (m_cardVideoState == 2) // playing
    {
        g_videoSystem->RemoveVideo(g_cardVideo);
        g_cardVideo = NULL;
    }
    m_cardVideoState = 3; // idle
}

/*
================
SongSelectScreen::StartThumbVideo

Stores the selected song's video filename and launches the background thread to open the preview video
================
*/
void SongSelectScreen::StartThumbVideo()
{
    Data::Song *song = SongSelectScreen::GetCurrentSong();
    ASSERT(3307, song);
    Data::AudioVisual *av = song->GetAV();
    ASSERT(3309, av);
    const std::string &filename = av->GetVideoFilename();
    ASSERT(3311, filename.length() < 10000);
    zthread_mutex_lock(&g_videoMutex);
    g_cardVideoFilename = filename;
    zthread_mutex_unlock(&g_videoMutex);
    zthread_create(&SongSelectScreen::m_loadVideoThread, &SongSelectScreen::m_loadVideoThreadAttr, LoadVideoThreadFunc, NULL);
    m_cardVideoState = 0; // loading
}

/*
================
SongSelectScreen::StopThumbVideo

Launches the background thread to close the current song preview video
================
*/
void SongSelectScreen::StopThumbVideo()
{
    zthread_create(&SongSelectScreen::m_closeVideoThread, &SongSelectScreen::m_closeVideoThreadAttr, CloseVideoThreadFunc, NULL);
    m_cardVideoState = 1; // closing
}

/*
================
SongSelectScreen::UpdateThumbVideo

After more than half a second at rest, starts loading or plays the loaded preview. Movement closes a playing video,
or a loading one if it is ready before the carousel stops. The fade timer advances on every update.
================
*/
void SongSelectScreen::UpdateThumbVideo(const float elapsed)
{
    if (!SongSelectScreen::m_cards.IsCarouselMoving())
    {
        m_carouselNotMovingForSec += elapsed;
        const float VIDEO_THUMBNAIL_HOLD = 0.5f;
        if (m_carouselNotMovingForSec > VIDEO_THUMBNAIL_HOLD)
        {
            if (m_cardVideoState == 0) // loading
            {
                // BUG: a preview that was still loading while the carousel moved is played on the card now selected.
                // Nothing compares g_cardVideoFilename with the current song.
                bool loaded = false;
                zthread_mutex_lock(&g_loadedVideoMutex);
                loaded = g_loadedVideo;
                zthread_mutex_unlock(&g_loadedVideoMutex);
                if (loaded)
                {
                    zthread_join(&m_loadVideoThread, NULL);
                    zthread_destroy(&m_loadVideoThread);
                    zthread_mutex_lock(&g_loadedVideoMutex);
                    g_loadedVideo = false;
                    zthread_mutex_unlock(&g_loadedVideoMutex);
                    zthread_mutex_lock(&g_videoMutex);
                    g_cardVideo->Play();
                    zthread_mutex_unlock(&g_videoMutex);
                    m_cardVideoState = 2; // playing
                    m_cardTextureToVideoFade = 0.0f;
                }
            }
            else if (m_cardVideoState == 1) // closing
            {
                bool closed = false;
                zthread_mutex_lock(&g_closedVideoMutex);
                closed = g_closedVideo;
                zthread_mutex_unlock(&g_closedVideoMutex);
                if (closed)
                {
                    zthread_join(&m_closeVideoThread, NULL);
                    zthread_destroy(&m_closeVideoThread);
                    zthread_mutex_lock(&g_closedVideoMutex);
                    g_closedVideo = false;
                    zthread_mutex_unlock(&g_closedVideoMutex);
                    StartThumbVideo();
                }
            }
            else if (m_cardVideoState == 3) // idle
            {
                StartThumbVideo();
            }
        }
    }
    else
    {
        m_carouselNotMovingForSec = 0.0f;
        if (m_cardVideoState == 2) // playing
        {
            StopThumbVideo();
        }
        else if (m_cardVideoState == 0) // loading
        {
            bool loaded = false;
            zthread_mutex_lock(&g_loadedVideoMutex);
            loaded = g_loadedVideo;
            zthread_mutex_unlock(&g_loadedVideoMutex);
            if (loaded)
            {
                zthread_join(&m_loadVideoThread, NULL);
                zthread_destroy(&m_loadVideoThread);
                zthread_mutex_lock(&g_loadedVideoMutex);
                g_loadedVideo = false;
                zthread_mutex_unlock(&g_loadedVideoMutex);
                StopThumbVideo();
            }
        }
        else if (m_cardVideoState == 1) // closing
        {
            bool closed = false;
            zthread_mutex_lock(&g_closedVideoMutex);
            closed = g_closedVideo;
            zthread_mutex_unlock(&g_closedVideoMutex);
            if (closed)
            {
                zthread_join(&m_closeVideoThread, NULL);
                zthread_destroy(&m_closeVideoThread);
                zthread_mutex_lock(&g_closedVideoMutex);
                g_closedVideo = false;
                zthread_mutex_unlock(&g_closedVideoMutex);
                m_cardVideoState = 3; // idle
            }
        }
    }
    m_cardTextureToVideoFade += elapsed;
}

/*
================
SongSelectScreen::RenderThumbVideo

Draws the playing song preview video in the centre card frame, its border sprite, and the fading song thumbnail overlay
================
*/
void SongSelectScreen::RenderThumbVideo()
{
    if (m_cardVideoState == 2) // playing
    {
        zthread_mutex_lock(&g_videoMutex);
        g_cardVideo->Render(627.0f, 296.0f, 458.0f, 273.0f);
        zthread_mutex_unlock(&g_videoMutex);
        float width = zoeGlDisplayWidth() * 0.94f;
        float height = zoeGlDisplayHeight() * 0.65f;
        float x = zoeGlDisplayWidth() * 0.03f;
        float y = zoeGlDisplayHeight() * 0.125f;
        zoeGlSetViewport(x, y, width, height);
        zoeGlMatrixMode(2);
        zoeGlPushMatrix();
        zoeGlLoadIdentity();
        zoeGlUpdateMatrix();
        if (m_wideScreenDisplay)
        {
            float aspect = 1.7777777f;
            PushPerspectiveMatrix(45.0f, aspect, 0.1f, 100.0f);
        }
        else
        {
            float aspect = 1.3333333f;
            PushPerspectiveMatrix(45.0f, aspect, 0.1f, 100.0f);
        }
        zoeGlSetMipMapping(1);
        zoeGlMatrixMode(3);
        zoeGlPushMatrix();
        zoeGlLoadIdentity();
        zoeGlTranslate(0.0f, 0.0f, -8.9f);
        zoeGlRotateX(0.0f);
        zoeGlRotateY(180.0f);
        zoeGlRotateZ(180.0f);
        zoeGlUpdateMatrix();
        zoeGlColor(0xFFFFFFFF);
        zoeGlSetTexture(m_thumbnailBorderTexture);
        zoeGlDrawSpriteC(0.0f, 0.0f, 0.0f, 3.92f, 3.42f);
        if (m_cardTextureToVideoFade < 1.0f)
        {
            unsigned int color = 0xFFFFFF00;
            float fAlpha = m_cardTextureToVideoFade * 255.0f;
            fAlpha = 255.0f - fAlpha;
            unsigned int color_alpha = fAlpha;
            color |= color_alpha;
            zoeGlColor(color);
            zoeGlSetTexture(SongSelectScreen::m_cards.GetSelectedItemCardTexture());
            zoeGlDrawSpriteC(0.0f, 0.0f, 0.0f, 3.92f, 3.42f);
            zoeGlColor(0xFFFFFFFF);
        }
        zoeGlPopMatrix();
        zoeGlUpdateMatrix();
        zoeGlSetMipMapping(0);
        PopProjectionMatrix();
        zoeGlMatrixMode(2);
        zoeGlPopMatrix();
        zoeGlUpdateMatrix();
        zoeGlSetViewport(0, 0, zoeGlDisplayWidth(), zoeGlDisplayHeight());
    }
}

/*
================
SongSelectScreen::CreateThreads

Initialises the preview thread attributes and mutexes on the first call
================
*/
void SongSelectScreen::CreateThreads()
{
    static bool setupThreads = false;
    if (!setupThreads)
    {
        setupThreads = true;
        sprintf(SongSelectScreen::m_loadVideoThreadAttr.name, "load_video_thread");
        SongSelectScreen::m_loadVideoThreadAttr.hardwareThreadNum = 0;
        SongSelectScreen::m_loadVideoThreadAttr.priority = 16;
        zthread_attr_init(&SongSelectScreen::m_loadVideoThreadAttr);
        // BUG: overwrites m_loadVideoThreadAttr fields instead of setting m_closeVideoThreadAttr before initializing it
        sprintf(SongSelectScreen::m_loadVideoThreadAttr.name, "close_video_thread");
        SongSelectScreen::m_loadVideoThreadAttr.hardwareThreadNum = 0;
        SongSelectScreen::m_loadVideoThreadAttr.priority = 16;
        zthread_attr_init(&SongSelectScreen::m_closeVideoThreadAttr);
        sprintf(g_videoMutexAttr.name, "video_mutex");
        zthread_mutexattr_init(&g_videoMutexAttr);
        zthread_mutex_init(&g_videoMutex, &g_videoMutexAttr);
        sprintf(g_loadedVideoMutexAttr.name, "video_loading_mutex");
        zthread_mutexattr_init(&g_loadedVideoMutexAttr);
        zthread_mutex_init(&g_loadedVideoMutex, &g_loadedVideoMutexAttr);
        sprintf(g_closedVideoMutexAttr.name, "video_closed_mutex");
        zthread_mutexattr_init(&g_closedVideoMutexAttr);
        zthread_mutex_init(&g_closedVideoMutex, &g_closedVideoMutexAttr);
    }
}

/*
================
SongSelectScreen::CleanupThreads

Destroys the preview mutexes and thread attributes on the first call
================
*/
void SongSelectScreen::CleanupThreads()
{
    static bool destroyedThreads = false;
    if (!destroyedThreads)
    {
        destroyedThreads = true;
        zthread_mutexattr_destroy(&g_videoMutexAttr);
        zthread_mutex_destroy(&g_videoMutex);
        zthread_mutexattr_destroy(&g_loadedVideoMutexAttr);
        zthread_mutex_destroy(&g_loadedVideoMutex);
        zthread_mutexattr_destroy(&g_closedVideoMutexAttr);
        zthread_mutex_destroy(&g_closedVideoMutex);
        zthread_attr_destroy(&SongSelectScreen::m_loadVideoThreadAttr);
        zthread_attr_destroy(&SongSelectScreen::m_closeVideoThreadAttr);
    }
}
}
