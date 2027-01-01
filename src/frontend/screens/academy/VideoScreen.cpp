// VideoScreen.cpp -- plays full-screen academy videos with optional title, info bar, and pause menu

#include "game.h"
#include "zoeMath.h"

static unsigned int RED = Frontend::RED_MASK | Frontend::ALPHA_MASK;
static std::string local_PauseName2("Pause");

namespace Frontend
{
/*
================
VideoScreen::VideoScreen

Creates a video screen for the given video path and sets up its two-item pause menu
================
*/
VideoScreen::VideoScreen(const std::string &name, const std::string &videoFilename, const bool isLocalised, const bool bypassWiiTrackChanges)
    : m_isLocalised(isLocalised),
      m_bypassWiiTrackChanges(bypassWiiTrackChanges),
      m_video(NULL),
      m_videoTime(0.0f),
      m_letterboxTop(0),
      m_letterboxBottom(0),
      m_title(0),
      m_subtitle(0),
      m_renderInfobar(false),
      m_pauseMenu(local_PauseName2),
      m_earlyExit(false),
      m_gamePaused(false),
      m_pauseQuitScreen(""),
      m_entered(false)
{
    m_name = name;
    m_transitionOnTime = 0.3f;
    m_transitionOffTime = 0.3f;
    m_videoFilename = videoFilename;
    for (int num = 0; num < 2; num++)
    {
        m_pauseMenu.AddItem(new glSceneButtonMenuItem);
    }
    m_pauseMenu.SetSelectedItemNum(0);
}

/*
================
VideoScreen::~VideoScreen
================
*/
VideoScreen::~VideoScreen()
{
}

/*
================
VideoScreen::SetupAcademyRendering

Configures the academy title and subtitle string IDs and whether the bottom info bar is shown. The subtitle is never drawn.
================
*/
void VideoScreen::SetupAcademyRendering(const int titleID, const int subtitleID, const bool shouldRenderInfoBar)
{
    m_title = titleID;
    m_subtitle = subtitleID;
    m_renderInfobar = shouldRenderInfoBar;
}

/*
================
VideoScreen::SetNextScreen
================
*/
void VideoScreen::SetNextScreen(const std::string &nextScreen)
{
    m_nextScreen = nextScreen;
}

/*
================
VideoScreen::SetPauseQuitScreen
================
*/
void VideoScreen::SetPauseQuitScreen(const std::string &screenName)
{
    m_pauseQuitScreen = screenName;
}

/*
================
VideoScreen::UpdateInput

Reads controller 0 while the pause menu is hidden so Start pauses playback and Go skips the video
================
*/
void VideoScreen::UpdateInput()
{
    zoePad::Pad *pad = g_FE->GetController(0);
    if (m_pauseMenuState == 3 && pad != NULL)
    {
        if (pad->IsPressed(zoePad::Pad::kStart, 0))
        {
            if (!m_gamePaused)
            {
                PauseGame();
            }
            pad->ClearPressedFlag(zoePad::Pad::kStart);
        }
        if (pad->IsPressed(zoePad::Pad::kGo, 0))
        {
            ExitScreen();
        }
    }
}

/*
================
VideoScreen::Update

Advances the screen timer, triggers delayed video loading after 0.06 seconds, and updates the pause menu when active
================
*/
void VideoScreen::Update(const float elapsed)
{
    m_videoTime += elapsed;
    if (m_screenState != Screen_TransitionOff)
    {
        if (m_video == NULL && m_videoTime > 0.06f)
        {
            LoadVideo();
        }
    }
    if (m_pauseMenuState == 2)
    {
        m_pauseMenu.Update(elapsed);
    }
    Screen::Update(elapsed);
}

/*
================
VideoScreen::UpdateActive

Requires a loaded video while unpaused and exits when it finishes. While paused, updates the menu unless already quitting.
================
*/
void VideoScreen::UpdateActive(const float elapsed)
{
    Screen::UpdateActive(elapsed);
    if (!m_gamePaused)
    {
        if (m_video->IsFinishedPlaying())
        {
            ExitScreen();
        }
    }
    else if (!m_earlyExit)
    {
        UpdatePauseMenu();
    }
}

/*
================
VideoScreen::Draw

Draws the video frame, 4:3 letterbox bars, optional academy title and info bar, pause menu, and screen transition fade
================
*/
void VideoScreen::Draw()
{
    if (m_video != NULL)
    {
        if (IsWidescreenDisplay())
        {
            m_video->Render(0.0f, 0.0f, g_kGameWidth, g_kGameHeight);
        }
        else
        {
            m_video->Render(213.5f, 120.0f, 1280.0f, 720.0f);
        }
    }
    if (!IsWidescreenDisplay())
    {
        zoeGlColor(0xFFFFFFFF);
        zoeGlSetTexture(m_letterboxTop);
        zoeGlDrawNonRotatableSpriteTL(0.0f, 134.0f, 0.0f, g_kGameWidth, -134.0f);
        zoeGlSetTexture(m_letterboxBottom);
        zoeGlDrawNonRotatableSpriteTL(0.0f, 826.0f, 0.0f, g_kGameWidth, 134.0f);
    }
    if (m_title != 0)
    {
        RenderTitles();
    }
    if (m_renderInfobar)
    {
        RenderInfoBar();
    }
    if (m_gamePaused)
    {
        RenderPauseMenu();
    }
    Screen::Draw();
    if (m_screenState == Screen_TransitionOn || m_screenState == Screen_TransitionOff)
    {
        unsigned int alpha = GetTransitionAlpha();
        g_FE->GetScreenManager()->FadeBackBufferToColour(alpha, BLACK);
    }
}

/*
================
VideoScreen::OnEnter

Enters in-game mode, loads the overlays and hides the cursors. Sets up the hidden pause menu and clears the timer, pause and early-exit flags.
================
*/
void VideoScreen::OnEnter()
{
    GameSkin skin;
    skin.LoadSkin(g_contentPack->m_selectedGameSkinID);
    g_FE->SetInGame(true);
    // BUG: nothing frees these six textures. OnExit does not call UnloadAssets, as the game screen does, so each visit loads them again.
    m_letterboxTop = LoadTexture(skin.GetLetterboxTop().c_str());
    m_letterboxBottom = LoadTexture(skin.GetLetterboxBottom().c_str());
    m_infoBar_SA01 = LoadTexture("frontend/skins/shared/textures/SA/common/IFB_SA01.tex");
    m_infoBar_SA02 = LoadTexture("frontend/skins/shared/textures/SA/common/IFB_SA02.tex");
    m_infoBar_SAUB = LoadTexture("frontend/skins/shared/textures/SA/common/IFB_SAUB.tex");
    m_infoBar_SAWB = LoadTexture("frontend/skins/shared/textures/SA/common/IFB_SAWB.tex");
    g_FE->SetAllCursorsHidden(true);
    m_videoTime = 0.0f;
    m_worldHelper.m_scriptName = "scripts/vidpause.lua";
    Screen::OnEnter();
    m_pauseMenu.SetWorld(m_worldHelper.m_world);
    m_pauseMenu.OnEnter(false);
    m_pauseMenu.SetSelectedItemNum(0);
    m_pauseMenuState = 3;
    m_gamePaused = false;
    m_earlyExit = false;
    m_entered = true;
}

/*
================
VideoScreen::OnExit

Clears the entered flag, runs base screen teardown, restores cursors, and leaves in-game mode
================
*/
void VideoScreen::OnExit()
{
    m_entered = false;
    Screen::OnExit();
    g_FE->SetAllCursorsHidden(false);
    g_FE->SetInGame(false);
}

/*
================
VideoScreen::OnActive
================
*/
void VideoScreen::OnActive()
{
    Screen::OnActive();
}

/*
================
VideoScreen::LoadVideo

Builds the video path with an optional language code, opens the streaming video with audio, and starts playback
================
*/
void VideoScreen::LoadVideo()
{
    std::string localisedFilename(m_videoFilename);
    if (m_isLocalised)
    {
        localisedFilename += "/";
        localisedFilename += Language::GetLanguageCode();
    }
    localisedFilename += ".vid";
    ASSERT(312, !m_video);
    m_video = g_videoSystem->CreateVideo(localisedFilename, VIDEO_USE_SOUND | VIDEO_STREAM_FROM_DISK);
    ASSERT(331, m_video);
    m_video->Play();
}

/*
================
VideoScreen::OnDeactive

Unloads the active video and runs base screen deactivation
================
*/
void VideoScreen::OnDeactive()
{
    CleanupVideo();
    Screen::OnDeactive();
}

/*
================
VideoScreen::UnloadAssets

Deletes the letterbox and academy info bar texture references
================
*/
void VideoScreen::UnloadAssets()
{
    zoeGlDeleteTextureRef(m_letterboxTop);
    zoeGlDeleteTextureRef(m_letterboxBottom);
    zoeGlDeleteTextureRef(m_infoBar_SA01);
    zoeGlDeleteTextureRef(m_infoBar_SA02);
    zoeGlDeleteTextureRef(m_infoBar_SAUB);
    zoeGlDeleteTextureRef(m_infoBar_SAWB);
}

/*
================
VideoScreen::LoadAssets
================
*/
void VideoScreen::LoadAssets()
{
}

/*
================
VideoScreen::RenderTitles

Looks for the first font in the skin and centers the translated title near the top
================
*/
void VideoScreen::RenderTitles() const
{
    glScene::World *skinWorld = g_FE->GetSkinWorld();
    std::list<glScene::Component *> &sceneList = skinWorld->m_components;
    std::list<glScene::Component *>::iterator cmpIt;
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

    // BUG: The selected typeface is ignored, so the title uses the default font even when the skin supplies one.
    zoeFont::Font titleFont;
    titleFont.SetSize(75.0f);
    titleFont.SetColor(0xFFFFFFFF);
    zoeFont::PrintText(0.0f, 30.0f, 0.0f, g_kGameWidth, 100.0f, Language::GetString(m_title), &titleFont, zoeFont::CENTER_X_ALIGN);
    // guess: drew the subtitle and was switched off. Its contents are lost.
    if (false)
    {
        zoeFont::Font f; // our name
    }
}

/*
================
VideoScreen::RenderInfoBar

Draws the academy info bar along the bottom of the screen with the right-aligned prompt text
================
*/
void VideoScreen::RenderInfoBar() const
{
    zoeGlSetTexture(m_infoBar_SAUB);
    zoeGlDrawNonRotatableSpriteTL(0.0f, 829.0f, 0.0f, g_kGameWidth, 128.0f);
    zoeGlSetTexture(m_infoBar_SA01);
    zoeGlDrawNonRotatableSpriteTL(1049.0f, 795.0f, 0.0f, 658.0f, 175.0f);
    zoeGlSetTexture(m_infoBar_SA02);
    zoeGlDrawNonRotatableSpriteTL(0.0f, 795.0f, 0.0f, 1049.0f, 175.0f);
    zoeGlSetTexture(m_infoBar_SAWB);
    zoeGlDrawNonRotatableSpriteTL(0.0f, 795.0f, 0.0f, g_kGameWidth, 80.0f);
    std::string infoBarText(Language::GetString(96));
    zoeFont::Font f;
    f.SetSize(36.0f);
    f.SetColor(0x000000FF);
    zoeFont::PrintText(596.0f, 816.0f, 0.0f, 600.0f, 100.0f, infoBarText.c_str(), &f, zoeFont::RIGHT_ALIGN);
}

/*
================
VideoScreen::ExitScreen

Unloads the active video and transitions to the next screen
================
*/
void VideoScreen::ExitScreen()
{
    CleanupVideo();
    TransitionTo(m_nextScreen);
}

/*
================
VideoScreen::CleanupVideo

Removes the active video from the video system if one is loaded
================
*/
void VideoScreen::CleanupVideo()
{
    if (m_video != NULL)
    {
        g_videoSystem->RemoveVideo(m_video);
        m_video = NULL;
    }
}

/*
================
VideoScreen::PauseGame

When entering pause in game, mutes microphones, pauses videos if one is loaded, plays a sound and shows the cursors.
The pause menu stays hidden in attract mode.
================
*/
void VideoScreen::PauseGame()
{
    if (g_FE->IsInGame())
    {
        if (!m_gamePaused)
        {
            Audio::MuteMics();
            if (m_video != NULL)
            {
                g_videoSystem->NestedPauseAllVideos();
            }
            m_gamePaused = true;
            PlaySound(kFrontEndSoundScoreTableExpanding);
            ShowPauseMenu();
            g_FE->SetAllCursorsHidden(false);
        }
    }
}

/*
================
VideoScreen::ShowPauseMenu

Starts the pause menu show animation and enters the showing state unless attract mode is active
================
*/
void VideoScreen::ShowPauseMenu()
{
    if (g_FE->GetGameIO()->m_in.m_attractMode)
    {
        return;
    }
    m_worldHelper.RunGlSceneScript("Show_Pause");
    m_pauseMenuState = 0; // showing
}

/*
================
VideoScreen::HidePauseMenu

Plays the pause menu close sound, starts the hide animation, and deactivates the pause menu unless attract mode is active
================
*/
void VideoScreen::HidePauseMenu()
{
    if (g_FE->GetGameIO()->m_in.m_attractMode)
    {
        return;
    }
    PlaySound(kFrontEndSoundScoreTableShrinking);
    m_worldHelper.RunGlSceneScript("Hide_Pause");
    m_pauseMenuState = 1; // hiding
    m_pauseMenu.OnDeactive();
}

/*
================
VideoScreen::UpdatePauseMenu

Outside attract mode, waits for the show or hide script to finish. Back sets the resume choice and closes the menu.
Go closes the menu or asks about quitting. Playback resumes when hiding finishes.
================
*/
void VideoScreen::UpdatePauseMenu()
{
    if (g_FE->GetGameIO()->m_in.m_attractMode)
    {
        return;
    }
    if (m_pauseMenuState == 0)
    {
        if (m_worldHelper.m_world->CommandExists("Show_Pause"))
        {
            if (!m_worldHelper.m_world->IsCommandRunning("Show_Pause"))
            {
                m_pauseMenuState = 2; // active
                m_pauseMenu.OnActive();
            }
        }
    }
    else if (m_pauseMenuState == 1)
    {
        if (m_worldHelper.m_world->CommandExists("Hide_Pause"))
        {
            if (!m_worldHelper.m_world->IsCommandRunning("Hide_Pause"))
            {
                // always zero: operator new clears the screen's memory and only Back sets the field, to zero
                if (m_pauseMenuSelectedButton == 0)
                {
                    ResumeGame();
                }
                m_pauseMenu.SetSelectedButtonVisible(false);
                m_pauseMenuState = 3; // hidden
            }
        }
    }
    else if (m_pauseMenuState == 2)
    {
        zoePad::Pad *pad = g_FE->GetController(0);
        if (pad != NULL)
        {
            if (pad->IsPressed(zoePad::Pad::kBack, 0))
            {
                PlaySound(kFrontEndSoundMenuSelect);
                m_pauseMenuSelectedButton = 0;
                HidePauseMenu();
            }
            else if (pad->IsPressed(zoePad::Pad::kGo, 0))
            {
                PlaySound(kFrontEndSoundMenuSelect);
                int selectedButtonNum = m_pauseMenu.GetSelectedItemNum();
                if (selectedButtonNum != 0)
                {
                    if (selectedButtonNum == 1)
                    {
                        g_FE->PlaySound(kFrontEndSound_Basic_Score);
                        g_FE->GetMessageBox()->Activate(Language::GetString(180), 174, 179, VideoScreen::QuitMsgBoxCallback, this);
                    }
                }
                else
                {
                    HidePauseMenu();
                }
                pad->ClearPressedFlag(zoePad::Pad::kGo);
            }
        }
    }
}

/*
================
VideoScreen::RenderPauseMenu

Renders the pause menu scene with opaque white tint and blend mode 1, restoring the previous colour and blend mode, unless attract mode is active
================
*/
void VideoScreen::RenderPauseMenu()
{
    if (g_FE->GetGameIO()->m_in.m_attractMode)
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
}

/*
================
VideoScreen::QuitMsgBoxCallback

Handles the quit confirmation message box choice.
When confirmed (result 1), resumes videos and transitions out over one second to the pause quit screen.
Otherwise hides the pause menu, which resumes playback, and clears the Go button press.
================
*/
void VideoScreen::QuitMsgBoxCallback(void *pParam, int result)
{
    VideoScreen *gameScreen = (VideoScreen *) pParam;
    if (result == 1)
    {
        gameScreen->m_transitionOffTime = 1.0f;
        gameScreen->m_earlyExit = true;
        // BUG: the microphones stay muted. UnMuteMics is never called, and the next pause fails the assertion in MuteMics.
        g_videoSystem->NestedResumeAllVideos();
        gameScreen->TransitionTo(gameScreen->m_pauseQuitScreen);
    }
    else
    {
        gameScreen->HidePauseMenu();
        zoePad::Pad *pad = g_FE->GetController(0);
        if (pad != NULL)
        {
            pad->ClearPressedFlag(zoePad::Pad::kGo);
        }
    }
}

/*
================
VideoScreen::PlaySound

Looks up the given front-end sound event and plays it through the sound interface if found
================
*/
void VideoScreen::PlaySound(int kSoundIn)
{
    Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent((FrontEndSounds) kSoundIn);
    if (pEvent != NULL)
    {
        StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
    }
}

/*
================
VideoScreen::ResumeGame

When leaving pause in game, unmutes microphones, resumes videos if one is loaded and hides the cursors
================
*/
void VideoScreen::ResumeGame()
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
        }
    }
}
}
