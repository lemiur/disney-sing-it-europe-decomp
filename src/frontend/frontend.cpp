// frontend.cpp -- the game's front end: screens, skins, cursors, background, menu sounds and microphones

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
Frontend *g_FE = NULL;
}

namespace Frontend
{
static void GetSoundBankFilename(std::string &filename, const Data::FrontendSkin &skin);

/*
================
Frontend::Frontend

Starts with no loaded skin, pads or cursors. Selects the texture background and leaves drawing disabled.
================
*/
Frontend::Frontend()
    : m_frontendSkinLoaded(NULL),
    m_frontendSkin(NULL),
    m_inGame(false),
    m_pausedFrontend(false),
    m_waterMarkerFrontend(0),
    m_waterMarkerGame(0),
    m_playingMusicFile(""),
    m_pSoundEventResource(NULL),
    m_drawBackground(false),
    m_useTextureBackground(true),
    m_bkgTexturesBaseFilename(""),
    m_bkgVideoFilename(""),
    m_bkgVideo(NULL),
    m_backgroundFadeInTime(0.0f),
    m_backgroundLastFadeInTime(0.0f),
    m_skinWorld(NULL),
    m_sharedWorld(NULL),
    m_pMessageBox(NULL),
    m_padRemoved(NULL)
{
    for (int i = 0; i < MAX_PLAYERS; i++)
    {
        m_pPads[i] = NULL;
        m_cursor[i] = NULL;
        m_cursorActiveTexture[i] = 0;
        m_cursorDisabledTexture[i] = 0;
    }
    zoePrintf("Frontend Instantiated\n");
}

/*
================
Frontend::~Frontend
================
*/
Frontend::~Frontend()
{
}

/*
================
Frontend::Init

Registers screens and loads their assets, then creates the message box and controller disconnect screen
================
*/
void Frontend::Init()
{
    zoePrintf("Screens\n");
    HeapReport();
    m_screens.Init();
    SetupScreens();
    m_screens.LoadAssets();
    m_pMessageBox = new MessageBox;
    m_padRemoved = new PadRemovedScreen("PadRemoved");
    zoePrintf("Frontend::Init ends\n");
    HeapReport();
}

/*
================
Frontend::LoadScreenAssets
================
*/
void Frontend::LoadScreenAssets()
{
    m_screens.LoadAssets();
}

/*
================
Frontend::LoadSharedSkin

Creates the shared scene world and loads the assets common to all front-end skins
================
*/
void Frontend::LoadSharedSkin()
{
    m_sharedWorld = new glScene::World;
    Data::LoadFrontendSkinWorld("frontend/skins/shared", *m_sharedWorld);
}

/*
================
Frontend::Destroy

Destroys the message box and pad-removed overlay, unloads the active skin and removes all screens
================
*/
void Frontend::Destroy()
{
    zoePrintf("Destroy MessageBox...\n");
    if (m_pMessageBox != NULL)
    {
        delete m_pMessageBox;
        m_pMessageBox = NULL;
    }
    zoePrintf("Destroy pad removed screen...\n");
    if (m_padRemoved != NULL)
    {
        delete m_padRemoved;
        m_padRemoved = NULL;
    }
    zoePrintf("UnLoad Skin...\n");
    UnLoadSkin();
    zoePrintf("Destroy Screens...\n");
    DestroyScreens();
}

/*
================
Frontend::Update

Updates cursors with a loaded skin. While the active screen is a message box, every button but Home is masked if it has no options.
The separate message box and pad removal screen control pausing. Only an unpaused frame advances the screens and attract timer.
================
*/
void Frontend::Update()
{
    float dt = GetPrevFrameTime();
    if (m_frontendSkinLoaded != NULL)
    {
        ReloadScriptsOnButtonHold(*this);
        UpdateCursors();
    }
    if (m_screens.GetActiveScreen() != NULL)
    {
        MessageBox *msgBox = dynamic_cast<MessageBox *>(m_screens.GetActiveScreen());
        if (msgBox != NULL)
        {
            if (msgBox->GetNumOptions() <= 0)
            {
                zoePad::PadManager::MaskAllPads(~zoePad::Pad::kHome);
            }
            else
            {
                zoePad::PadManager::MaskAllPads(0);
            }
        }
    }
    bool active = UpdateHomeMenu();
    if (!active)
    {
        if (m_pMessageBox->IsActive())
        {
            m_pMessageBox->UpdateInput();
            Audio::GetNewMicFactory().Update(0.0f);
        }
        m_padRemoved->CheckForPadRemoval(GetPrevFrameTime());
        if ((m_padRemoved->IsActive() || m_pMessageBox->IsActive()) && !m_pausedFrontend)
        {
            Pause();
        }
        else if (!m_padRemoved->IsActive() && !m_pMessageBox->IsActive() && m_pausedFrontend)
        {
            Resume();
        }
    }
    if (!m_pausedFrontend)
    {
        m_screens.Update(dt);
        m_AttractMode->UpdateStartup(dt);
    }
}

/*
================
Frontend::Draw

Draws screens and overlays in order. With a skin loaded, draws the background first and the primary cursor last if allowed.
================
*/
void Frontend::Draw()
{
    if (m_frontendSkinLoaded != NULL)
    {
        DrawBackground();
    }
    m_screens.Draw();
    m_pMessageBox->Draw();
    DrawPadRemovedScreen();
    bool showCursor = DrawHomeMenu();
    if (m_frontendSkinLoaded != NULL)
    {
        if (showCursor)
        {
            DrawCursors();
        }
    }
}

/*
================
Frontend::Pause

Pauses video and sound and notifies the screen manager of device loss once per pause
================
*/
void Frontend::Pause()
{
    if (!m_pausedFrontend)
    {
        g_videoSystem->NestedPauseAllVideos();
        StaticSingleton<Audio::SoundInterface>::Instance().PauseSound();
        m_screens.OnLostDevice();
        m_pausedFrontend = true;
    }
}

/*
================
Frontend::Resume

Resumes video and sound and notifies the screen manager of device restoration after a pause
================
*/
void Frontend::Resume()
{
    if (m_pausedFrontend)
    {
        g_videoSystem->NestedResumeAllVideos();
        StaticSingleton<Audio::SoundInterface>::Instance().ResumeSound();
        m_screens.OnRestoreDevice();
        m_pausedFrontend = false;
    }
}

/*
================
Frontend::SetSkin

Selects the front-end skin matching id for the next LoadSkin call
================
*/
void Frontend::SetSkin(const std::string &id)
{
    Data::FrontendSkin *fs = g_contentPack->GetFESkin(id);
    m_frontendSkin = fs;
}

/*
================
Frontend::GetSkinID

Returns the requested skin ID, falling back to the selection in the content pack
================
*/
const std::string &Frontend::GetSkinID()
{
    if (m_frontendSkin != NULL)
    {
        return m_frontendSkin->GetID();
    }
    else
    {
        return g_contentPack->m_selectedFrontendSkinID;
    }
}

/*
================
Frontend::LoadSkin

Loads the selected front-end skin world, cursors and default backgrounds, replacing any previously loaded skin.
On the first skin load it also loads and creates the front-end sound events.
================
*/
void Frontend::LoadSkin()
{
    if (m_frontendSkinLoaded != NULL)
    {
        if (m_frontendSkin == m_frontendSkinLoaded)
        {
            return;
        }
        UnLoadSkin();
    }
    const bool lsEnabled = LoadingScreen::GetInstance()->IsEnabled();
    if (!lsEnabled)
    {
        LoadingScreen::GetInstance()->Enable();
    }
    zoePrintf("Before Skin Loading:\n");
    HeapReport();
    ASSERT(446, !m_frontendSkinLoaded);
    m_waterMarkerFrontend = PlaceAssetMemoryWaterMark();
    ASSERT(454, m_frontendSkin);
    ASSERT(455, !m_skinWorld);
    zoePrintf("Before loading world\n");
    HeapReport();
    m_skinWorld = new glScene::World;
    Data::LoadFrontendSkinWorld(*m_frontendSkin, *m_skinWorld);
    zoePrintf("After loading world\n");
    HeapReport();
    LoadCursors();
    RevertDefaultBackgroundTextures();
    RevertDefaultBackgroundVideo();
    static int bFirstLoading = 0;
    if (++bFirstLoading == 1)
    {
        LoadSoundEvents();
        CreateSoundEvents();
    }
    if (!lsEnabled)
    {
        LoadingScreen::GetInstance()->Disable();
    }
    SetDrawBackground(true);
    PadRemovedScreen::ResetGracePeriod();
    m_frontendSkinLoaded = m_frontendSkin;
    zoePrintf("After Skin Loading:\n");
    HeapReport();
}

/*
================
Frontend::LoadCursors

Finds the active and disabled textures for each player and creates hidden cursors sized for the display.
================
*/
void Frontend::LoadCursors()
{
    for (int i = 0; i < MAX_PLAYERS; i++)
    {
        char active[256];
        sprintf(active, "textures/cursors/cursor%d%s.tex", i + 1, "a");
        char disabled[256];
        sprintf(disabled, "textures/cursors/cursor%d%s.tex", i + 1, "d");
        zoePrintf("Active '%s' disabled '%s'\n", active, disabled);
        std::list<glScene::World*> wl;
        wl.push_back(g_FE->GetSkinWorld());
        wl.push_back(g_FE->GetSharedWorld());
        glScene::Component *cmp_active = glScene::WorldListFindComponent(wl, active);
        ASSERT(525, cmp_active);
        glScene::Texture *tex_active = dynamic_cast<glScene::Texture *>(cmp_active);
        ASSERT(527, tex_active);
        m_cursorActiveTexture[i] = tex_active->m_textureRef;
        glScene::Component *cmp_disabled = glScene::WorldListFindComponent(wl, disabled);
        ASSERT(531, cmp_disabled);
        glScene::Texture *tex_disabled = dynamic_cast<glScene::Texture *>(cmp_disabled);
        ASSERT(533, tex_disabled);
        m_cursorDisabledTexture[i] = tex_disabled->m_textureRef;
        m_cursor[i] = new Cursor(new TextureRenderer(m_cursorActiveTexture[i]), new TextureRenderer(m_cursorDisabledTexture[i]), 60.0f, 67.0f);
        if (IsWidescreenDisplay())
        {
            m_cursor[i]->SetScreenDimensions(g_kGameWidth, g_kGameHeight);
        }
        else
        {
            m_cursor[i]->SetScreenDimensions(1280.0f, g_kGameHeight);
            m_cursor[i]->SetScreenZeroOffset(g_kCutOffX);
        }
        m_cursor[i]->SetPadNumber(i);
        m_cursor[i]->Disable();
        m_cursor[i]->Hide();
        m_cursor[i]->SetAutoPadMove(false);
    }
}

/*
================
Frontend::UnLoadSkin

Removes the loaded skin world and cursors and restores the asset watermark, keeping the sound bank.
Clears the background texture handles only if the first is set.
================
*/
void Frontend::UnLoadSkin()
{
    if (m_frontendSkinLoaded != NULL)
    {
        zoePrintf("Before Unloading:\n");
        HeapReport();
        SetDrawBackground(false);
        for (int i = 0; i < MAX_PLAYERS; i++)
        {
            zoePrintf("deleting cursor %d\n", i);
            Cursor *c = m_cursor[i];
            m_cursor[i] = NULL;
            AssertIntact(c);
            delete c;
            c = NULL;
            zoePrintf("done\n");
        }
        if (m_backgroundTextures[0] != 0)
        {
            for (int num = 0; num < NUM_BACKGROUND_TILES; num++)
            {
                m_backgroundTextures[num] = 0;
            }
        }
        zoePrintf("Not unloading sounds as we're PS2\n");
        zoePrintf("Just before deleting m_world\n");
        HeapReport();
        AssertIntact(m_skinWorld);
        delete m_skinWorld;
        m_skinWorld = NULL;
        zoePrintf("After deleting world\n");
        HeapReport();
        RestoreAssetMemoryWaterMark(m_waterMarkerFrontend);
        m_frontendSkinLoaded = NULL;
        zoePrintf("After unloading\n");
        HeapReport();
    }
}

/*
================
Frontend::PrepareGame

Marks the asset memory position before gameplay and loads the selected in-game skin
================
*/
void Frontend::PrepareGame()
{
    m_waterMarkerGame = PlaceAssetMemoryWaterMark();
    m_gameSkin.LoadSkin(g_contentPack->m_selectedGameSkinID);
}

/*
================
Frontend::UnloadGame

Frees gameplay assets by restoring the game asset memory watermark
================
*/
void Frontend::UnloadGame()
{
    RestoreAssetMemoryWaterMark(m_waterMarkerGame);
}

/*
================
Frontend::UpdateHomeMenu

Always reports an inactive home menu in this build
================
*/
bool Frontend::UpdateHomeMenu()
{
    bool active = false;
    return active;
}

/*
================
Frontend::DrawHomeMenu

Draws nothing and allows the cursor to be shown
================
*/
bool Frontend::DrawHomeMenu()
{
    bool showCursor = true;
    return showCursor;
}

/*
================
Frontend::DrawPadRemovedScreen
================
*/
void Frontend::DrawPadRemovedScreen()
{
    m_padRemoved->Draw();
}

/*
================
Frontend::GetSoundEvent

Returns the playback event for a front-end sound effect index
================
*/
Audio::PlaybackEvent *Frontend::GetSoundEvent(FrontEndSounds eventIndex) const
{
    ASSERT(749, ( eventIndex > kFrontEndSoundInvalid ) && ( eventIndex < kFrontEndSoundMenuMax ));
    return m_pSoundEvents[eventIndex];
}

/*
================
Frontend::PlaySound

Plays a front-end sound effect if its playback event has been created
================
*/
void Frontend::PlaySound(FrontEndSounds which)
{
    Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent(which);
    if (pEvent != NULL)
    {
        StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
    }
}

/*
================
Frontend::LoadSoundEvents

Opens the menu sound bank and checks that the sound interface loaded it.
================
*/
void Frontend::LoadSoundEvents()
{
    std::string filename;
    GetSoundBankFilename(filename, *m_frontendSkin);
    zoePrintf("Passing filename '%s' to zoeSound\n", filename.c_str());
    m_pSoundEventResource = new ZoeSound::SoundEventResource(filename.c_str(), -1);
    bool resourceLoaded = StaticSingleton<Audio::SoundInterface>::Instance().LoadBank(m_pSoundEventResource);
    ASSERT(772, resourceLoaded);
    zoePrintf("Done loading sounds\n");
}

/*
================
GetSoundBankFilename

Resolves the sound bank name for a front-end skin into filename.
Extracts the skin folder name and then overrides it with "SingIt" for the shared sound bank.
================
*/
static void GetSoundBankFilename(std::string &filename, const Data::FrontendSkin &skin)
{
    char pFeBankName[256];
    const char *pSkinName = skin.GetRoot().c_str();
    const char *baseName = strrchr(pSkinName, '/');
    if (baseName != NULL)
    {
        sprintf(pFeBankName, "%s", ++baseName);
    }
    else
    {
        sprintf(pFeBankName, "%s", pSkinName);
    }
    sprintf(pFeBankName, "SingIt");
    filename = pFeBankName;
    zoePrintf("%s\n", filename.c_str());
}

/*
================
Frontend::UnloadSoundEvents

Unloads the front-end sound bank and destroys its sound event resource
================
*/
void Frontend::UnloadSoundEvents()
{
    StaticSingleton<Audio::SoundInterface>::Instance().UnloadBank(m_pSoundEventResource);
    delete m_pSoundEventResource;
    m_pSoundEventResource = NULL;
}

/*
================
Frontend::CreateSoundEvents

Creates a playback event for every front-end menu sound from the loaded sound bank
================
*/
void Frontend::CreateSoundEvents()
{
    for (int soundEventIndex = 0; soundEventIndex < kFrontEndSoundMenuMax; soundEventIndex++)
    {
        m_pSoundEvents[soundEventIndex] = StaticSingleton<Audio::SoundInterface>::Instance().CreateSoundEvent(
            m_pSoundEventResource, g_pFrontEndMenuSounds[soundEventIndex]);
    }
}

/*
================
Frontend::DestroySoundEvents

Destroys all created front-end menu sound playback events
================
*/
void Frontend::DestroySoundEvents()
{
    for (int soundEventIndex = 0; soundEventIndex < kFrontEndSoundMenuMax; soundEventIndex++)
    {
        if (m_pSoundEvents[soundEventIndex] != NULL)
        {
            StaticSingleton<Audio::SoundInterface>::Instance().DestroySoundEvent(m_pSoundEvents[soundEventIndex]);
        }
    }
}

/*
================
Frontend::UpdateCursors

Updates the primary player's cursor if one is loaded
================
*/
void Frontend::UpdateCursors()
{
    if (m_cursor[0] != NULL)
    {
        m_cursor[0]->Update();
    }
}

/*
================
Frontend::DrawCursors

Draws the primary player's cursor if one is loaded
================
*/
void Frontend::DrawCursors()
{
    if (m_cursor[0] != NULL)
    {
        m_cursor[0]->Render();
    }
}

/*
================
Frontend::DrawBackground

Draws the front-end's tiled texture or video background, crossfading both visuals and video volume while a fade is active
================
*/
void Frontend::DrawBackground()
{
    if (m_drawBackground)
    {
        if (m_backgroundFadeInTime > 0.0f)
        {
            if (m_bkgVideo != NULL)
            {
                float volume = 0.0f;
                if (m_useTextureBackground)
                {
                    volume = m_backgroundFadeInTime / m_backgroundLastFadeInTime;
                }
                else
                {
                    volume = 1.0f - m_backgroundFadeInTime / m_backgroundLastFadeInTime;
                }
                m_bkgVideo->SetVolume(volume);
                m_bkgVideo->Render(0.0f, 0.0f, g_kGameWidth, g_kGameHeight);
            }
            unsigned int color = 0xFFFFFF00;
            float falpha = m_backgroundFadeInTime / m_backgroundLastFadeInTime;
            if (m_useTextureBackground)
            {
                falpha = 1.0f - falpha;
            }
            unsigned int alpha = falpha * 255.0f;
            color |= alpha;
            zoeGlColor(color);
            const int NUM_BACKGROUND_TILES_X = 4;
            const int NUM_BACKGROUND_TILES_Y = 4;
            const float width = g_kGameWidth / NUM_BACKGROUND_TILES_X;
            const float height = g_kGameHeight / NUM_BACKGROUND_TILES_Y;
            float x = 0.0f;
            float y = 0.0f;
            int tile_num = 0;
            for (int tile_y = 0; tile_y < NUM_BACKGROUND_TILES_Y; tile_y++)
            {
                for (int tile_x = 0; tile_x < NUM_BACKGROUND_TILES_X; tile_x++)
                {
                    zoeGlSetTexture(m_backgroundTextures[tile_num]);
                    zoeGlDrawNonRotatableSpriteTL(x, y, 0.0f, width, height);
                    x += width;
                    tile_num++;
                }
                y += height;
                x = 0.0f;
            }
            m_backgroundFadeInTime -= GetPrevFrameTime();
        }
        else
        {
            if (m_useTextureBackground)
            {
                StopVideoBackground();
                zoeGlColor(0xFFFFFFFF);
                const int NUM_BACKGROUND_TILES_X = 4;
                const int NUM_BACKGROUND_TILES_Y = 4;
                const float width = g_kGameWidth / NUM_BACKGROUND_TILES_X;
                const float height = g_kGameHeight / NUM_BACKGROUND_TILES_Y;
                float x = 0.0f;
                float y = 0.0f;
                int tile_num = 0;
                for (int tile_y = 0; tile_y < NUM_BACKGROUND_TILES_Y; tile_y++)
                {
                    for (int tile_x = 0; tile_x < NUM_BACKGROUND_TILES_X; tile_x++)
                    {
                        zoeGlSetTexture(m_backgroundTextures[tile_num]);
                        zoeGlDrawNonRotatableSpriteTL(x, y, 0.0f, width, height);
                        x += width;
                        tile_num++;
                    }
                    y += height;
                    x = 0.0f;
                }
            }
            else if (m_bkgVideo != NULL)
            {
                m_bkgVideo->Render(0.0f, 0.0f, g_kGameWidth, g_kGameHeight);
            }
        }
        zoeGlColor(0xFFFFFFFF);
    }
}

/*
================
Frontend::StartVideoBackground

Creates and starts playing the looping background video if it is not already running
================
*/
void Frontend::StartVideoBackground()
{
    if (m_bkgVideo == NULL)
    {
        m_bkgVideo = g_videoSystem->CreateVideo(m_bkgVideoFilename, VIDEO_USE_SOUND | VIDEO_STREAM_FROM_DISK | VIDEO_LOOPING);
        m_bkgVideo->Play();
    }
}

/*
================
Frontend::StopVideoBackground

Stops and removes the active background video if one is playing
================
*/
void Frontend::StopVideoBackground()
{
    if (m_bkgVideo != NULL)
    {
        m_bkgVideo->Stop();
        g_videoSystem->RemoveVideo(m_bkgVideo);
        m_bkgVideo = NULL;
    }
}

/*
================
Frontend::GetAllCursorsHidden

Returns true if the primary cursor is absent or hidden. Other cursors are ignored.
================
*/
bool Frontend::GetAllCursorsHidden() const
{
    bool hidden = true;
    if (m_cursor[0] != NULL)
    {
        hidden = m_cursor[0]->IsHidden();
    }
    return hidden;
}

/*
================
Frontend::SetAllCursorsHidden

Shows or hides all loaded player cursors and toggles whether the primary cursor is active
================
*/
void Frontend::SetAllCursorsHidden(const bool hidden)
{
    for (int i = 0; i < MAX_PLAYERS; i++)
    {
        if (m_cursor[i] != NULL)
        {
            if (i == 0)
            {
                m_cursor[i]->SetActive(!hidden);
            }
            m_cursor[i]->SetHidden(hidden);
        }
    }
}

/*
================
Frontend::SetDrawBackground

Enables or disables drawing the front-end background, starting or stopping the background video when in video mode
================
*/
void Frontend::SetDrawBackground(bool draw)
{
    if (m_drawBackground != draw)
    {
        if (!m_useTextureBackground)
        {
            if (draw)
            {
                StartVideoBackground();
            }
            else
            {
                StopVideoBackground();
            }
        }
    }
    m_drawBackground = draw;
}

/*
================
Frontend::SetBackground

Switches between the tiled texture background and the video background, starting or stopping playback as needed
================
*/
void Frontend::SetBackground(bool useTextureBackground)
{
    if (useTextureBackground != m_useTextureBackground)
    {
        if (m_drawBackground && !useTextureBackground)
        {
            StartVideoBackground();
        }
        else
        {
            StopVideoBackground();
        }
    }
    m_useTextureBackground = useTextureBackground;
}

/*
================
Frontend::SetBackgroundTextures

Looks up numbered background tiles in the skin and shared worlds using the supplied filename prefix.
================
*/
void Frontend::SetBackgroundTextures(const std::string &base_filename)
{
    if (m_backgroundTextures[0] != 0)
    {
        for (int num = 0; num < NUM_BACKGROUND_TILES; num++)
        {
            m_backgroundTextures[num] = 0;
        }
    }
    m_bkgTexturesBaseFilename = base_filename;
    std::list<glScene::World*> wl;
    wl.push_back(g_FE->GetSkinWorld());
    wl.push_back(g_FE->GetSharedWorld());
    for (int num = 0; num < NUM_BACKGROUND_TILES; num++)
    {
        char tex_filename[1024];
        sprintf(tex_filename, "%s%d.tex", m_bkgTexturesBaseFilename.c_str(), num + 1);
        glScene::Component *cmp = glScene::WorldListFindComponent(wl, tex_filename);
        ASSERT(1102, cmp);
        glScene::Texture *tex = dynamic_cast<glScene::Texture *>(cmp);
        ASSERT(1104, tex);
        m_backgroundTextures[num] = tex->m_textureRef;
    }
}

/*
================
Frontend::RevertDefaultBackgroundTextures

Looks up the default menu tiles in the skin and shared worlds.
================
*/
void Frontend::RevertDefaultBackgroundTextures()
{
    if (m_backgroundTextures[0] != 0)
    {
        for (int num = 0; num < NUM_BACKGROUND_TILES; num++)
        {
            m_backgroundTextures[num] = 0;
        }
    }
    m_bkgTexturesBaseFilename = "textures/menus/bk";
    std::list<glScene::World*> wl;
    wl.push_back(g_FE->GetSkinWorld());
    wl.push_back(g_FE->GetSharedWorld());
    for (int num = 0; num < NUM_BACKGROUND_TILES; num++)
    {
        char tex_filename[256];
        sprintf(tex_filename, "%s%d.tex", m_bkgTexturesBaseFilename.c_str(), num + 1);
        glScene::Component *cmp = glScene::WorldListFindComponent(wl, tex_filename);
        ASSERT(1137, cmp);
        glScene::Texture *tex = dynamic_cast<glScene::Texture *>(cmp);
        ASSERT(1139, tex);
        m_backgroundTextures[num] = tex->m_textureRef;
    }
}

/*
================
Frontend::SetBackgroundVideo

Changes the background video file and restarts playback if the video background is currently showing
================
*/
void Frontend::SetBackgroundVideo(const std::string &filename)
{
    if (m_bkgVideoFilename != filename)
    {
        m_bkgVideoFilename = filename;
        if (m_drawBackground)
        {
            if (!m_useTextureBackground)
            {
                StopVideoBackground();
                StartVideoBackground();
            }
        }
    }
}

/*
================
Frontend::RevertDefaultBackgroundVideo

Selects the requested skin's menu video. Restarts playback only if the filename changes while video mode is visible.
================
*/
void Frontend::RevertDefaultBackgroundVideo()
{
    char videoName[256];
    sprintf(videoName, "%s/menu.vid", GetSkin()->GetRoot().c_str());
    std::string filename(videoName);
    if (m_bkgVideoFilename != filename)
    {
        m_bkgVideoFilename = filename;
        if (m_drawBackground)
        {
            if (!m_useTextureBackground)
            {
                StopVideoBackground();
                StartVideoBackground();
            }
        }
    }
}

/*
================
Frontend::FadeToTextureBackground

When the video background is enabled and visible, mutes it and sets the fade timer for the texture background
================
*/
void Frontend::FadeToTextureBackground(float time)
{
    if (!m_useTextureBackground && m_drawBackground)
    {
        if (m_bkgVideo != NULL)
        {
            m_bkgVideo->SetVolume(0.0f);
        }
        m_useTextureBackground = true;
        m_backgroundLastFadeInTime = time;
        m_backgroundFadeInTime = time;
    }
}

/*
================
Frontend::FadeToVideoBackground

When the texture background is visible, starts and mutes the video and sets the fade timer
================
*/
void Frontend::FadeToVideoBackground(float time)
{
    if (m_useTextureBackground && m_drawBackground)
    {
        StartVideoBackground();
        if (m_bkgVideo != NULL)
        {
            m_bkgVideo->SetVolume(0.0f);
        }
        m_useTextureBackground = false;
        m_backgroundLastFadeInTime = time;
        m_backgroundFadeInTime = time;
    }
}

/*
================
Frontend::GetController

Returns the controller from the pad manager for index -1, ignoring playerId
================
*/
zoePad::Pad *Frontend::GetController(int playerId)
{
    return zoePad::PadManager::GetPad(-1);
}

/*
================
Frontend::SetController

Assigns a controller pad to a player slot; playerId must be between 0 and MAX_PLAYERS - 1
================
*/
void Frontend::SetController(int playerId, zoePad::Pad *pad)
{
    ASSERT(1252, playerId >= 0 && playerId < (int)MAX_PLAYERS);
    m_pPads[playerId] = pad;
}

/*
================
Frontend::SetBackgroundMusic

Records the requested background music filename if it differs from the current one; does not start audio playback itself
================
*/
void Frontend::SetBackgroundMusic(const std::string &filename)
{
    if (m_playingMusicFile != filename)
    {
        m_playingMusicFile = filename;
    }
}

/*
================
Frontend::StartAttractmode
================
*/
void Frontend::StartAttractmode()
{
    m_AttractMode->Start();
}

/*
================
Frontend::StopBackgroundMusic

Clears the recorded background music filename without stopping audio playback itself
================
*/
void Frontend::StopBackgroundMusic()
{
    m_playingMusicFile = "";
}

/*
================
Frontend::SetupScreens

Registers the screen groups and requests LanguageSelect as the first screen
================
*/
void Frontend::SetupScreens()
{
    SetupIntroScreens();
    SetupMainScreens();
    SetupSinglePlayerScreens();
    SetupMultiplayerScreens();
    SetupOptionsScreens();
    SetupPersonaliseScreens();
    SetupProfileScreens();
    SetupGameScreens();
    SetupAcademyScreens();
    m_screens.GoToScreen("LanguageSelect");
}

/*
================
Frontend::SetupIntroScreens

Creates and registers the startup sequence screens: Disney and Zoe Mode logos, memory card check and PS2 microphone detection
================
*/
void Frontend::SetupIntroScreens()
{
    m_screens.AddScreen(new DisneyLogoScreen("DisneyLogo"));
    m_screens.AddScreen(new ZoeModeLogoScreen("ZoeModeLogo"));
    m_screens.AddScreen(new MemoryCardScreen("MemoryCard"));
    m_screens.AddScreen(new MicrophoneDetectionPS2Screen("MicrophoneDetection"));
}

/*
================
Frontend::SetupMainScreens

Creates and registers the title screen, top-level menu screens and attract mode along with its demo replay screen
================
*/
void Frontend::SetupMainScreens()
{
    m_screens.AddScreen(new TitleScreen("TitleScreen"));
    m_screens.AddScreen(new MainMenuScreen("MainMenu"));
    m_screens.AddScreen(new QuickPlayScreen("QuickPlay"));
    m_screens.AddScreen(new SinglePlayerScreen("SinglePlayer"));
    m_screens.AddScreen(new MultiplayerScreen("Multiplayer"));
    m_screens.AddScreen(new PersonaliseScreen("Personalise"));
    m_screens.AddScreen(new OptionsScreen("Options"));
    Screen *replayScreen = new SingItGameScreen("AttractModeReplay");
    m_AttractMode = new AttractModeScreen("AttractMode", replayScreen);
    m_screens.AddScreen(replayScreen);
    m_screens.AddScreen(m_AttractMode);
}

/*
================
Frontend::SetupSinglePlayerScreens

Creates and registers the single-player screens for the academy intro, challenge mode, performance predictor and song selection.
Configures the academy intro video to proceed or quit to the academy menu.
================
*/
void Frontend::SetupSinglePlayerScreens()
{
    m_screens.AddScreen(new AcademyIntroScreen("AcademyIntro"));
    VideoScreen *academyIntro = new VideoScreen("AcademyIntroVideo", "songs/Academy/AC_MAIN/INTRO_1", true, true);
    academyIntro->SetNextScreen("AcademyMenu");
    academyIntro->SetPauseQuitScreen("AcademyMenu");
    m_screens.AddScreen(academyIntro);
    m_screens.AddScreen(new ChallengeModeScreen("ChallengeMode"));
    m_screens.AddScreen(new PerformancePredictorScreen("PerformancePredictor"));
    m_screens.AddScreen(new SongSelectScreen("GigModeSingle", SCREEN_MODE_GIG_SINGLE));
    m_screens.AddScreen(new SongSelectScreen("SongSelectSolo", SCREEN_MODE_SOLO));
    m_screens.AddScreen(new SongSelectScreen("SongSelectChallengeOnYourOwn", SCREEN_MODE_CHALLENGE_ONYOUROWN));
}

/*
================
Frontend::SetupMultiplayerScreens

Creates and registers the multiplayer screens for gig mode, duet, versus and team play, including team round setup and score breakdowns.
Configures the team-play logic screen to proceed to the team duet song selection screen.
================
*/
void Frontend::SetupMultiplayerScreens()
{
    m_screens.AddScreen(new SongSelectScreen("GigModeMulti", SCREEN_MODE_GIG_MULTI));
    m_screens.AddScreen(new SongSelectScreen("SongSelectDuet", SCREEN_MODE_DUET));
    m_screens.AddScreen(new SongSelectScreen("SongSelectVersus", SCREEN_MODE_VERSUS));
    m_screens.AddScreen(new TeamPlayScreen("TeamPlay"));
    m_screens.AddScreen(new TeamRoundScreen("TeamRound"));
    m_screens.AddScreen(new FinalScoreBreakdown("TeamScoreBreakDown"));
    m_screens.AddScreen(new SongSelectScreen("TeamSongSelectDuet", SCREEN_MODE_TEAM_DUET));
    m_screens.AddScreen(new SongSelectScreen("TeamSongSelectVersus", SCREEN_MODE_TEAM_VERSUS));
    m_screens.AddScreen(new TeamNameBreakDown("TeamName"));
    m_screens.AddScreen(new TeamResultBreakDown("TeamRunTot"));
    m_screens.AddScreen(new TeamWinBreakDown("TeamWin"));
    TeamPlayGameAction *setup = new TeamPlayGameAction;
    PerformActionScreen *doSetup = new PerformActionScreen("TeamPlayLogic", setup);
    doSetup->SetNextScreen("TeamSongSelectDuet");
    m_screens.AddScreen(doSetup);
}

/*
================
Frontend::SetupOptionsScreens

Creates and registers the options screens for screen position, widescreen, language selection, microphone volume and credits
================
*/
void Frontend::SetupOptionsScreens()
{
    m_screens.AddScreen(new ScreenPositionScreen("ScreenPosition"));
    m_screens.AddScreen(new WidescreenScreen("Widescreen"));
    m_screens.AddScreen(new LanguageSelectScreen("LanguageSelect"));
    m_screens.AddScreen(new MicrophoneVolumeScreen("MicrophoneVolume"));
    m_screens.AddScreen(new CreditsScreen("Credits"));
}

/*
================
Frontend::SetupPersonaliseScreens

Creates and registers the personalise screens for high scores, profiles, skin selection, score tables and barrel selection.
Configures the high scores screen to proceed to the main menu.
================
*/
void Frontend::SetupPersonaliseScreens()
{
    HighScores *highScoreScreen = new HighScores("HighScores");
    highScoreScreen->SetNextScreen("MainMenu");
    m_screens.AddScreen(highScoreScreen);
    m_screens.AddScreen(new ProfileScreen("Profile"));
    m_screens.AddScreen(new SkinSelectScreen("Skin"));
    m_screens.AddScreen(new ScoreTablesScreen("ScoreTables"));
    m_screens.AddScreen(new BarrelSelectScreen("BarrelSelect"));
}

/*
================
Frontend::SetupProfileScreens

Registers the profile load and save screen
================
*/
void Frontend::SetupProfileScreens()
{
    m_screens.AddScreen(new LoadSaveDeleteScreen("LoadSaveDelete"));
}

/*
================
Frontend::SetupGameScreens

Registers gameplay, retry, score breakdown and song completion screens. Success leads to FinalScoreBreakdown and quitting from pause leads to MainMenu.
================
*/
void Frontend::SetupGameScreens()
{
    SingItGameScreen *gameScreen = new SingItGameScreen("SingItGame");
    RetryGameScreen *retryGameScreen = new RetryGameScreen("RetryGame");
    gameScreen->SetSuccessScreen("FinalScoreBreakdown");
    gameScreen->SetPauseQuitScreen("MainMenu");
    m_screens.AddScreen(gameScreen);
    m_screens.AddScreen(retryGameScreen);
    m_screens.AddScreen(new FinalScoreBreakdown("FinalScoreBreakdown"));
    m_screens.AddScreen(new GigModeScoreBreakdown("GigModeScoreBreakdown"));
    m_screens.AddScreen(new SongCompletedScreen("SongCompletedScreen"));
}

/*
================
SetLessonSet1Done

Marks academy lesson set 1 as completed in the active profile
================
*/
void SetLessonSet1Done()
{
    Profile_Space::getProfile()->SetLessonSetDone(0);
}

/*
================
SetLessonSet2Done

Marks academy lesson set 2 as completed in the active profile
================
*/
void SetLessonSet2Done()
{
    Profile_Space::getProfile()->SetLessonSetDone(1);
}

/*
================
SetLessonSet3Done

Marks academy lesson set 3 as completed in the active profile
================
*/
void SetLessonSet3Done()
{
    Profile_Space::getProfile()->SetLessonSetDone(2);
}

/*
================
SetLessonSet4Done

Marks academy lesson set 4 as completed in the active profile
================
*/
void SetLessonSet4Done()
{
    Profile_Space::getProfile()->SetLessonSetDone(3);
}

/*
================
SetLessonSet5Done

Marks academy lesson set 5 as completed in the active profile
================
*/
void SetLessonSet5Done()
{
    Profile_Space::getProfile()->SetLessonSetDone(4);
}

/*
================
Frontend::SetupAcademyScreens

Registers the academy menu, warmup and four lessons. The pass threshold defaults to zero if the settings omit successScore.
Passes the song pair and completion callback for each lesson to SetupLesson.
================
*/
void Frontend::SetupAcademyScreens()
{
    m_screens.AddScreen(new AcademyMenuScreen("AcademyMenu"));
    unsigned int passThreshold = 0;
    LuaWrapper lua;
    LoadLua(&lua, "academy/settings.lua");
    lua.PushGlobalTable("settings");
    if (lua.FieldExists("successScore"))
    {
        passThreshold = lua.GetNumberField("successScore");
    }
    lua.Pop();
    SetupWarmupLesson(passThreshold);
    SetupLesson("Pitch", "songs/Academy/AC_PITCH/", 91, "1002", "1003", passThreshold,
        Academy::AcademyUnlockAction::PITCH, Academy::AcademyUnlockAction::ACCURACY, SetLessonSet2Done);
    SetupLesson("Accuracy", "songs/Academy/AC_ACRCY/", 92, "1004", "1005", passThreshold,
        Academy::AcademyUnlockAction::ACCURACY, Academy::AcademyUnlockAction::BREATHING, SetLessonSet3Done);
    SetupLesson("Breathing", "songs/Academy/AC_BRTH/", 93, "1006", "1007", passThreshold,
        Academy::AcademyUnlockAction::BREATHING, Academy::AcademyUnlockAction::HARMONY, SetLessonSet4Done);
    SetupLesson("Harmony", "songs/Academy/AC_HARM/", 94, "1008", "1009", passThreshold,
        Academy::AcademyUnlockAction::HARMONY, Academy::AcademyUnlockAction::NONE, SetLessonSet5Done);
}

/*
================
Frontend::SetupWarmupLesson

Links four warmup exercises to the Pitch unlock action and the outro leading to the academy menu.
Attaches the lesson set 1 completion callback to the fourth exercise's loss screen.
================
*/
void Frontend::SetupWarmupLesson(const unsigned int passThreshold)
{
    std::string nextScreen("UnlockPitch");
    nextScreen = SetupExercise("WarmUpEx4", 86, 90, "1014", "songs/Academy/AC_WU/EX4_INTR",
        "songs/Academy/AC_WU/EX4_GO", "songs/Academy/AC_WU/EX4_WIN", "songs/Academy/AC_WU/EX4_LOSE",
        passThreshold, nextScreen);
    nextScreen = SetupExercise("WarmUpEx3", 86, 89, "1013", "songs/Academy/AC_WU/EX3_INTR",
        "songs/Academy/AC_WU/EX3_GO", "songs/Academy/AC_WU/EX3_WIN", "songs/Academy/AC_WU/EX3_LOSE",
        passThreshold, nextScreen);
    nextScreen = SetupExercise("WarmUpEx2", 86, 88, "1012", "songs/Academy/AC_WU/EX2_INTR",
        "songs/Academy/AC_WU/EX2_GO", "songs/Academy/AC_WU/EX2_WIN", "songs/Academy/AC_WU/EX2_LOSE",
        passThreshold, nextScreen);
    nextScreen = SetupExercise("WarmUpEx1", 86, 87, "1011", "songs/Academy/AC_WU/INTRO",
        "songs/Academy/AC_WU/EX1_GO", "songs/Academy/AC_WU/EX1_WIN", "songs/Academy/AC_WU/EX1_LOSE",
        passThreshold, nextScreen);
    Academy::AcademyUnlockAction *unlock;
    unlock = new Academy::AcademyUnlockAction(
        Academy::AcademyUnlockAction::WARMUP, Academy::AcademyUnlockAction::PITCH);
    PerformActionScreen *doUnlock;
    doUnlock = new PerformActionScreen("UnlockPitch", unlock);
    doUnlock->SetNextScreen("WarmUpOutro");
    VideoScreen *outro = new VideoScreen("WarmUpOutro", "songs/Academy/AC_WU/OUTRO", true, false);
    outro->SetupAcademyRendering(86, 0, false);
    outro->SetNextScreen("AcademyMenu");
    outro->SetPauseQuitScreen("AcademyMenu");
    m_screens.AddScreen(outro);
    m_screens.AddScreen(doUnlock);
    // BUG: only failing the first scored attempt shows this screen. A player who passes it never gets lesson set 1 marked as done.
    Screen *exercise = g_FE->GetScreenManager()->GetScreen("WarmUpEx4Lose");
    exercise->m_ExitCallback = SetLessonSet1Done;
}

/*
================
Frontend::SetupExercise

Links the intro and practice run to two scored attempts. Either first result leads to the second attempt, then both results lead to nextScreen.
Returns the intro screen name.
================
*/
std::string Frontend::SetupExercise(const std::string &exerciseName, const int exerciseTitleID,
    const int exerciseSubtitleID, const std::string &songID, const std::string &introVid,
    const std::string &youGoVid, const std::string &winVid, const std::string &loseVid,
    const unsigned int passThreshold, const std::string &nextScreen)
{
    std::string introScreenName = exerciseName + "Intro";
    std::string part1cheat = exerciseName + "Part1Cheat";
    std::string part1proper1 = exerciseName + "Part1Proper1";
    std::string part1proper2 = exerciseName + "Part1Proper2";
    std::string youGoName = exerciseName + "YouGo";
    std::string winScreenName = exerciseName + "Win";
    std::string loseScreenName = exerciseName + "Lose";
    std::string lose2ScreenName = exerciseName + "Lose2";
    VideoScreen *intro = new VideoScreen(introScreenName, introVid, true, false);
    intro->SetupAcademyRendering(exerciseTitleID, exerciseSubtitleID, true);
    intro->SetNextScreen(part1cheat + "Setup");
    intro->SetPauseQuitScreen("AcademyMenu");
    CreateGameScreen(part1cheat, songID, exerciseTitleID, exerciseSubtitleID, 0, youGoName, youGoName, true);
    VideoScreen *youGo = new VideoScreen(youGoName, youGoVid, true, false);
    youGo->SetupAcademyRendering(exerciseTitleID, exerciseSubtitleID, true);
    youGo->SetNextScreen(part1proper1 + "Setup");
    youGo->SetPauseQuitScreen("AcademyMenu");
    CreateGameScreen(part1proper1, songID, exerciseTitleID, exerciseSubtitleID, passThreshold, winScreenName, loseScreenName, false);
    VideoScreen *exercisewin = new VideoScreen(winScreenName, winVid, true, false);
    exercisewin->SetupAcademyRendering(exerciseTitleID, exerciseSubtitleID, true);
    exercisewin->SetNextScreen(part1proper2 + "Setup");
    exercisewin->SetPauseQuitScreen("AcademyMenu");
    VideoScreen *exerciselose = new VideoScreen(loseScreenName, loseVid, true, false);
    exerciselose->SetupAcademyRendering(exerciseTitleID, exerciseSubtitleID, true);
    exerciselose->SetNextScreen(part1proper2 + "Setup");
    exerciselose->SetPauseQuitScreen("AcademyMenu");
    CreateGameScreen(part1proper2, songID, exerciseTitleID, exerciseSubtitleID, passThreshold, nextScreen, nextScreen, false);
    m_screens.AddScreen(intro);
    m_screens.AddScreen(youGo);
    m_screens.AddScreen(exerciselose);
    m_screens.AddScreen(exercisewin);
    return introScreenName;
}

/*
================
Frontend::SetupLesson

Creates and registers the screens for a two-part academy lesson, linking its intro, practice runs, scored attempts, outcome videos and unlock action.
A second failure shows the same video as a success and the lesson goes on.
Attaches a_ExitCallback to the second part's lose screen and returns the name of the lesson's intro screen.
================
*/
std::string Frontend::SetupLesson(const std::string &lessonName, const std::string &lessonDir,
    const int exerciseTitleID, const std::string &songID1, const std::string &songID2,
    const unsigned int passThreshold, const Academy::AcademyUnlockAction::E_Lesson thisLesson,
    const Academy::AcademyUnlockAction::E_Lesson nextLesson, void (*a_ExitCallback)())
{
    std::string introScreenName = lessonName + "Intro";
    std::string setupScreenName = lessonName + "Setup";
    std::string gameScreenName = lessonName + "Ingame";
    std::string winScreenName = lessonName + "Win";
    std::string loseScreenName = lessonName + "Lose";
    std::string failScreenName = lessonName + "Fail";
    std::string win2ScreenName = lessonName + "Win2";
    std::string lose2ScreenName = lessonName + "Lose2";
    std::string fail2ScreenName = lessonName + "Fail2";
    std::string unlockScreenName = lessonName + "UnlockNext";
    std::string part1cheat = lessonName + "Part1Cheat";
    std::string part1proper1 = lessonName + "Part1ProperAttempt1";
    std::string part1proper2 = lessonName + "Part1ProperAttempt2";
    std::string part2cheat = lessonName + "Part2Cheat";
    std::string part2proper1 = lessonName + "Part2ProperAttempt1";
    std::string part2proper2 = lessonName + "Part2ProperAttempt2";
    std::string youGo1Name = lessonName + "YouGo1";
    std::string youGo2Name = lessonName + "YouGo2";
    std::string introVid = lessonDir + "INTRO";
    std::string youGo1Vid = lessonDir + "GO_1";
    std::string youGo2Vid = lessonDir + "GO_2";
    std::string winVid = lessonDir + "WIN";
    std::string outroVid = lessonDir + "OUTRO";
    std::string loseVid = lessonDir + "LOSE";
    VideoScreen *intro = new VideoScreen(introScreenName, introVid, true, false);
    intro->SetupAcademyRendering(exerciseTitleID, 0, true);
    intro->SetNextScreen(part1cheat + "Setup");
    intro->SetPauseQuitScreen("AcademyMenu");
    CreateGameScreen(part1cheat, songID1, exerciseTitleID, 87, 0, youGo1Name, youGo1Name, true);
    VideoScreen *youGo1 = new VideoScreen(youGo1Name, youGo1Vid, true, false);
    youGo1->SetupAcademyRendering(exerciseTitleID, 87, true);
    youGo1->SetNextScreen(part1proper1 + "Setup");
    youGo1->SetPauseQuitScreen("AcademyMenu");
    CreateGameScreen(part1proper1, songID1, exerciseTitleID, 87, passThreshold, winScreenName, loseScreenName, false);
    VideoScreen *exercisewin = new VideoScreen(winScreenName, winVid, true, false);
    exercisewin->SetupAcademyRendering(exerciseTitleID, 0, true);
    exercisewin->SetNextScreen(part2cheat + "Setup");
    exercisewin->SetPauseQuitScreen("AcademyMenu");
    VideoScreen *exerciselose = new VideoScreen(loseScreenName, loseVid, true, false);
    exerciselose->SetupAcademyRendering(exerciseTitleID, 87, true);
    exerciselose->SetNextScreen(part1proper2 + "Setup");
    exerciselose->SetPauseQuitScreen("AcademyMenu");
    CreateGameScreen(part1proper2, songID1, exerciseTitleID, 87, passThreshold, winScreenName, failScreenName, false);
    VideoScreen *exercisefail = new VideoScreen(failScreenName, winVid, true, false);
    exercisefail->SetupAcademyRendering(exerciseTitleID, 0, true);
    exercisefail->SetNextScreen(part2cheat + "Setup");
    exercisefail->SetPauseQuitScreen("AcademyMenu");
    CreateGameScreen(part2cheat, songID2, exerciseTitleID, 88, 0, youGo2Name, youGo2Name, true);
    VideoScreen *youGo2 = new VideoScreen(youGo2Name, youGo2Vid, true, false);
    youGo2->SetupAcademyRendering(exerciseTitleID, 88, true);
    youGo2->SetNextScreen(part2proper1 + "Setup");
    youGo2->SetPauseQuitScreen("AcademyMenu");
    CreateGameScreen(part2proper1, songID2, exerciseTitleID, 88, passThreshold, win2ScreenName, lose2ScreenName, false);
    VideoScreen *exercisewin2 = new VideoScreen(win2ScreenName, outroVid, true, false);
    exercisewin2->SetupAcademyRendering(exerciseTitleID, 0, true);
    exercisewin2->SetNextScreen(unlockScreenName);
    exercisewin2->SetPauseQuitScreen("AcademyMenu");
    VideoScreen *exerciselose2 = new VideoScreen(lose2ScreenName, loseVid, true, false);
    exerciselose2->SetupAcademyRendering(exerciseTitleID, 88, true);
    exerciselose2->SetNextScreen(part2proper2 + "Setup");
    exerciselose2->SetPauseQuitScreen("AcademyMenu");
    // BUG: only failing the first scored attempt at part 2 shows this screen. A player who passes it never gets the lesson set marked as done.
    exerciselose2->m_ExitCallback = a_ExitCallback;
    CreateGameScreen(part2proper2, songID2, exerciseTitleID, 88, passThreshold, win2ScreenName, fail2ScreenName, false);
    VideoScreen *exercisefail2 = new VideoScreen(fail2ScreenName, outroVid, true, false);
    exercisefail2->SetupAcademyRendering(exerciseTitleID, 0, true);
    exercisefail2->SetNextScreen(unlockScreenName);
    exercisefail2->SetPauseQuitScreen("AcademyMenu");
    // BUG: Always requests Accuracy, ignoring nextLesson even when the caller specifies NONE.
    Academy::AcademyUnlockAction *unlock = new Academy::AcademyUnlockAction(thisLesson, Academy::AcademyUnlockAction::ACCURACY);
    PerformActionScreen *doUnlock = new PerformActionScreen(unlockScreenName, unlock);
    doUnlock->SetNextScreen("AcademyMenu");
    m_screens.AddScreen(intro);
    m_screens.AddScreen(youGo1);
    m_screens.AddScreen(exerciselose);
    m_screens.AddScreen(exercisefail);
    m_screens.AddScreen(exercisewin);
    m_screens.AddScreen(youGo2);
    m_screens.AddScreen(exerciselose2);
    m_screens.AddScreen(exercisefail2);
    m_screens.AddScreen(exercisewin2);
    m_screens.AddScreen(doUnlock);
    return introScreenName;
}

/*
================
Frontend::CreateGameScreen

Creates and registers the setup action and gameplay screens for an academy exercise song.
Configures the exercise title, subtitle, passing threshold, cheat mode and outcome screen transitions.
================
*/
void Frontend::CreateGameScreen(const std::string &name, const std::string &songID,
    const int titleID, const int subtitleID, const unsigned int passThreshold,
    const std::string &winScreen, const std::string &loseScreen, const bool cheat)
{
    std::string setupScreenName = name + "Setup";
    std::string gameScreenName = name + "Ingame";
    Data::Song *song = NULL;
    GameIO io;
    io.m_in.m_gameMode = GameInput::kAcademy;
    io.m_in.m_numPlayers = 1;
    io.m_in.m_cheatMode = cheat;
    io.m_in.m_songId = songID;
    song = g_contentPack->GetSong(io.m_in.m_songId);
    io.m_in.m_videoFilename = song->GetAV()->GetVideoFilename();
    io.m_in.m_songPlayer[0] = g_contentPack->GetSongData(io.m_in.m_songId)->GetFilename();
    io.m_in.m_exerciseTitle = titleID;
    io.m_in.m_exerciseSubtitle = subtitleID;
    Academy::SetupGameAction *setup;
    PerformActionScreen *doSetup;
    setup = new Academy::SetupGameAction(io);
    doSetup = new PerformActionScreen(setupScreenName, setup);
    doSetup->SetNextScreen(gameScreenName);
    SingItGameScreen *exercise = new SingItGameScreen(gameScreenName);
    exercise->SetPassThreshold(passThreshold);
    exercise->SetSuccessScreen(winScreen);
    exercise->SetFailureScreen(loseScreen);
    exercise->SetPauseQuitScreen("AcademyMenu");
    m_screens.AddScreen(doSetup);
    m_screens.AddScreen(exercise);
}

/*
================
Frontend::DestroyScreens
================
*/
void Frontend::DestroyScreens()
{
    m_screens.RemoveAllScreens();
}

/*
================
Frontend::EnablePadRemovedScreen
================
*/
void Frontend::EnablePadRemovedScreen(bool enable)
{
    m_padRemoved->SetEnabled(enable);
}

/*
================
Frontend::CountConnectedMics

Returns the number of microphones currently connected to the system
================
*/
unsigned int Frontend::CountConnectedMics()
{
    unsigned int connected = 0;
    Audio::NewMicFactory &factory = Audio::GetNewMicFactory();
    unsigned int num = factory.GetNum();
    for (unsigned int i = 0; i < num; i++)
    {
        Audio::NewMic &mic = factory.GetMic(i);
        if (mic.IsConnected())
        {
            connected++;
        }
    }
    return connected;
}

/*
================
Frontend::GetMic

Returns the microphone at index which if it is connected, or NULL otherwise
================
*/
Audio::NewMic *Frontend::GetMic(unsigned int which)
{
    Audio::NewMicFactory &factory = Audio::GetNewMicFactory();
    unsigned int num = factory.GetNum();
    unsigned int count = 0;
    for (unsigned int i = 0; i < num; i++)
    {
        Audio::NewMic &mic = factory.GetMic(i);
        if (mic.IsConnected())
        {
            if (count == which)
            {
                return &mic;
            }
        }
        // Disconnected slots count toward which as well.
        count++;
    }
    return NULL;
}

/*
================
Frontend::GetAverageMicrophoneValue

Returns the average absolute sample level of microphone which, clamped to the range 0 to 1.
Returns 0 if the microphone index is out of range, disconnected or has no samples.
================
*/
float Frontend::GetAverageMicrophoneValue(unsigned int which)
{
    Audio::NewMicFactory &factory = Audio::GetNewMicFactory();
    unsigned int numMic = factory.GetNum();
    float total = 0.0f;
    if (numMic > which)
    {
        Audio::NewMic &mic = factory.GetMic(which);
        if (mic.IsConnected())
        {
            unsigned int numVal = mic.NumValues();
            if (numVal != 0)
            {
                const float *values = mic.GetValues();
                for (unsigned int i = 0; i < numVal; i++)
                {
                    total += zoeMath::Abs<float>(values[i]);
                }
                total /= numVal;
            }
        }
    }
    zoeMath::Clamp<float>(total, 0.0f, 1.0f);
    return total;
}

/*
================
Frontend::EnableAttractMode

Enables or disables attract mode on the front end
================
*/
void Frontend::EnableAttractMode(bool enable)
{
    if (enable)
    {
        m_AttractMode->Enable();
    }
    else
    {
        m_AttractMode->Disable();
    }
}

/*
================
FrontendAddWorlds

Appends the front end's active skin world and shared world to the given scene list
================
*/
void FrontendAddWorlds(std::list<glScene::World*> &l, Frontend &f)
{
    l.push_back(f.GetSkinWorld());
    l.push_back(f.GetSharedWorld());
}
}
