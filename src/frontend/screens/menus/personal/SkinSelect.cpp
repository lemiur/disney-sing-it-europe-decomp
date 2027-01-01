// SkinSelect.cpp -- skin selection screen for browsing and switching the front-end theme

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
static const char *TITLE_NAME = "Skin Name";
static const int COUNTER_VALUE = 10;
static const float FADE_OUT_TIME = 2.0f;
static const float FADE_IN_TIME = 2.0f;
static const float CHANGE_TIME = 0.5f;
enum { MAX_SKINS = 12 };
}

static unsigned int RED = Frontend::RED_MASK | Frontend::ALPHA_MASK;

namespace Frontend
{
static void UpdateIndex(unsigned int &indexInOut, const std::vector<Data::FrontendSkin> &skins, zoePad::Pad &pad);
static void SetTitle(glScene::World &world, const Data::FrontendSkin &skin);

/*
================
SkinSelectScreen::SkinSelectScreen

Initialises the skin selection screen in the normal state with its scene script and zero transition times
================
*/
SkinSelectScreen::SkinSelectScreen(const std::string &name)
    : m_state(NORMAL), m_stateTimer(0.0f)
{
    m_name = name;
    m_transitionOnTime = 0.0f;
    m_transitionOffTime = 0.0f;
    m_worldHelper.m_scriptName = "scripts/themes.lua";
    m_index = 0;
}

/*
================
SkinSelectScreen::~SkinSelectScreen
================
*/
SkinSelectScreen::~SkinSelectScreen()
{
}

/*
================
SkinSelectScreen::UpdateInput

Dispatches input and state updates to the handler for the current skin transition state
================
*/
void SkinSelectScreen::UpdateInput()
{
    switch (m_state)
    {
    case NORMAL:
        UpdateNormal();
        break;
    case FADE_OUT:
        UpdateFadeOut();
        break;
    case CHANGE:
        UpdateChange();
        break;
    case FADE_IN:
        UpdateFadeIn();
        break;
    default:
        break;
    }
}

/*
================
SkinSelectScreen::UpdateNormal

Handles skin browsing, highlight positioning, selecting a new skin to fade into, and returning to the previous screen
================
*/
void SkinSelectScreen::UpdateNormal()
{
    const std::vector<Data::FrontendSkin> &skins = g_contentPack->m_feSkins;
    zoePad::Pad *pad = g_FE->GetController(0);
    ASSERT(117, pad);
    unsigned int oldIndex = m_index;
    bool handledInput = UpdatePointer(m_index, *pad);
    if (!handledInput)
    {
        UpdateIndex(m_index, skins, *pad);
    }
    if (oldIndex != m_index)
    {
        SetCurrentBanner(m_index);
    }
    m_hilit->m_position = m_buttons[m_index]->m_position;
    ASSERT(133, g_contentPack);
    const Data::FrontendSkin &currentChoice = g_contentPack->m_feSkins[m_index];
    ASSERT(135, m_worldHelper.m_world);
    bool go = pad->IsPressed(zoePad::Pad::kGo, 0);
    bool back = pad->IsPressed(zoePad::Pad::kBack, 0);
    const bool enabled = true;
    if (go)
    {
        if (currentChoice.GetID() != g_FE->GetSkin()->GetID())
        {
            g_FE->PlaySound(kFrontEndSoundMenuSelect);
            ChangeState(FADE_OUT);
            g_FE->FadeToTextureBackground(1.0f);
            m_worldHelper.RunGlSceneScript("OnExit");
            g_FE->PlaySound(kFrontEndSoundScoreTableShrinking);
        }
        else
        {
            g_FE->PlaySound(kFrontEndSoundNo_Select);
        }
    }
    else if (back)
    {
        g_FE->PlaySound(kFrontEndSoundNo_Select);
        TransitionBack();
    }
}

/*
================
UpdateIndex

Left and Right move one slot. Up subtracts five from indices of at least five and Down adds five below that threshold.
Clamps the result to the skin list.
================
*/
static void UpdateIndex(unsigned int &indexInOut, const std::vector<Data::FrontendSkin> &skins, zoePad::Pad &pad)
{
    int index = indexInOut;
    if (pad.IsPressed(zoePad::Pad::kRight, 0))
    {
        index++;
        g_FE->PlaySound(kFrontEndSoundMenuNavigate);
    }
    else if (pad.IsPressed(zoePad::Pad::kLeft, 0))
    {
        index--;
        g_FE->PlaySound(kFrontEndSoundMenuNavigate);
    }
    if (pad.IsPressed(zoePad::Pad::kUp, 0))
    {
        if (index >= 5)
        {
            index -= 5;
            g_FE->PlaySound(kFrontEndSoundMenuNavigate);
        }
    }
    else if (pad.IsPressed(zoePad::Pad::kDown, 0) && index < 5)
    {
        index += 5;
        g_FE->PlaySound(kFrontEndSoundMenuNavigate);
    }
    ASSERT(202, skins.size());
    zoeMath::Clamp<int>(index, 0, skins.size() - 1);
    indexInOut = index;
}

/*
================
SkinSelectScreen::UpdatePointer

Checks whether the controller is pointing at the screen; pointer selection is inactive here, so it always returns false
================
*/
bool SkinSelectScreen::UpdatePointer(unsigned int &indexInOut, zoePad::Pad &pad)
{
    bool handledInput = false;
    if (!pad.IsPointingAtTV())
    {
        return handledInput;
    }
    return handledInput;
}

/*
================
SkinSelectScreen::UpdateFadeOut

Counts down the fade-out timer and unloads the current scene and skin before switching to the change state
================
*/
void SkinSelectScreen::UpdateFadeOut()
{
    float remain = FADE_OUT_TIME - m_stateTimer;
    zoePrintf("Change in %f\n", remain);
    bool finished = remain <= 0.0f;
    if (finished)
    {
        ASSERT(315, g_FE);
        Frontend &f = *g_FE;
        zoePrintf("Unloading...\n");
        m_screenAdjuster.Detach();
        m_worldHelper.OnExit();
        f.UnLoadSkin();
        ChangeState(CHANGE);
    }
}

/*
================
SkinSelectScreen::UpdateChange

Waits for the switch delay, applies and loads the chosen skin, re-enters the screen, and begins fading back in
================
*/
void SkinSelectScreen::UpdateChange()
{
    float remain = CHANGE_TIME - m_stateTimer;
    zoePrintf("Load new in %f\n", remain);
    bool switchThisFrame = remain <= 0.0f;
    if (switchThisFrame)
    {
        zoePrintf("Unloaded.  Setting new\n");
        Data::FrontendSkin &newSkin = g_contentPack->m_feSkins[m_index];
        g_FE->SetSkin(newSkin.GetID());
        zoePrintf("Loading new\n");
        ASSERT(346, g_FE);
        Frontend &f = *g_FE;
        f.LoadSkin();
        g_FE->SetAllCursorsHidden(false);
        OnEnter();
        zoePrintf("New frontend skin loaded\n");
        ChangeState(FADE_IN);
        g_FE->FadeToVideoBackground(3.0f);
    }
}

/*
================
SkinSelectScreen::UpdateFadeIn

Counts down the fade-in timer and returns the screen to the normal state once finished
================
*/
void SkinSelectScreen::UpdateFadeIn()
{
    float remain = FADE_IN_TIME - m_stateTimer;
    zoePrintf("Fade in: %f\n", remain);
    bool finished = remain <= 0.0f;
    if (finished)
    {
        ChangeState(NORMAL);
    }
}

/*
================
SkinSelectScreen::ChangeState

Switches to a new skin-transition state and resets the state timer when the state changes
================
*/
void SkinSelectScreen::ChangeState(SkinSelectScreen::State newState)
{
    if (newState != m_state)
    {
        m_state = newState;
        m_stateTimer = 0.0f;
    }
}

/*
================
SkinSelectScreen::UpdateActive

Updates the base screen and advances the skin-transition state timer
================
*/
void SkinSelectScreen::UpdateActive(const float elapsed)
{
    Screen::UpdateActive(elapsed);
    m_stateTimer += elapsed;
}

/*
================
SkinSelectScreen::Draw

Draws the scene except during the skin swap, and overlays a black fade during fade-out and fade-in
================
*/
void SkinSelectScreen::Draw()
{
    if (m_state != CHANGE)
    {
        Screen::Draw();
    }
    if (m_state == FADE_OUT)
    {
        float remain = FADE_OUT_TIME - m_stateTimer;
        float fA = remain * 255.0f / FADE_OUT_TIME;
        zoeMath::Clamp<float>(fA, 0.0f, 255.0f);
        g_FE->GetScreenManager()->FadeBackBufferToColour(255 - (unsigned int) fA, BLACK);
    }
    else if (m_state == FADE_IN)
    {
        float remain = FADE_IN_TIME - m_stateTimer;
        float fA = remain * 255.0f / FADE_IN_TIME;
        zoeMath::Clamp<float>(fA, 0.0f, 255.0f);
        g_FE->GetScreenManager()->FadeBackBufferToColour((unsigned int) fA, BLACK);
    }
}

/*
================
SkinSelectScreen::OnEnter

Fills ten button slots in two rows, hiding unused slots. Places the highlight and shows the banner for the active skin.
================
*/
void SkinSelectScreen::OnEnter()
{
    Screen::OnEnter();
    g_FE->PlaySound(kFrontEndSoundScoreTableExpanding);
    DiscoverCurrentIndex(m_index);
    const std::vector<Data::FrontendSkin> &skins = g_contentPack->m_feSkins;
    char buffer[256];
    glScene::Component *cmp;
    for (int i = 0; i < 5; i++)
    {
        for (int j = 0; j < 2; j++)
        {
            sprintf(buffer, "themeButton_%d%d", i + 1, j + 1);
            int index = i + j * 5;
            glScene::Component *cmp = glScene::CmpListFindByName(m_worldHelper.m_world->m_components, buffer);
            ASSERT(453, cmp);
            m_buttons[index] = dynamic_cast<glScene::Sprite *>(cmp);
            ASSERT(456, m_buttons[index]);
            if (index < (int) skins.size())
            {
                m_buttons[index]->m_texture = &m_skinThumbnails[index];
            }
            else
            {
                m_buttons[index]->m_visible = false;
            }
        }
    }
    sprintf(buffer, "themeButton_hl");
    m_hilit = dynamic_cast<glScene::Node *>(glScene::CmpListFindByName(m_worldHelper.m_world->m_components, buffer));
    ASSERT(471, m_hilit);
    m_hilit->m_position = m_buttons[m_index]->m_position;
    m_hilit->m_visible = true;
    SetCurrentBanner(m_index);
}

/*
================
SkinSelectScreen::SetCurrentBanner

Updates the preview banner texture and localised title text to match the highlighted skin
================
*/
void SkinSelectScreen::SetCurrentBanner(unsigned int to)
{
    char buffer[256];
    glScene::Component *cmp = glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "themeBanner");
    ASSERT(487, cmp);
    glScene::Sprite *banner = dynamic_cast<glScene::Sprite *>(cmp);
    ASSERT(489, banner);
    banner->m_texture = &m_skinBanner[to];
    cmp = glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "themeSkinName");
    ASSERT(494, cmp);
    glScene::Text *txt = dynamic_cast<glScene::Text *>(cmp);
    ASSERT(496, txt);
    const std::vector<Data::FrontendSkin> &skins = g_contentPack->m_feSkins;
    char str[128];
    sprintf(str, "SKIN_%s", skins[to].GetName().c_str());
    int stringID = Language::GetStringId(str);
    std::string string(Language::GetString(stringID));
    txt->m_text = string;
}

/*
================
DiscoverCurrentIndex

Finds the active front-end skin in the content pack and writes its index to index
================
*/
void DiscoverCurrentIndex(unsigned int &index)
{
    zoePrintf("Setting index to current skin\n");
    const std::vector<Data::FrontendSkin> &skins = g_contentPack->m_feSkins;
    const Data::FrontendSkin *current = g_FE->GetSkin();
    ASSERT(512, current);
    zoePrintf("Current skin is '%s' at %p\n", current->GetID().c_str(), current);
    bool found = false;
    const unsigned int num = skins.size();
    for (unsigned int i = 0; i < num; i++)
    {
        const Data::FrontendSkin *skin = &skins[i];
        ASSERT(522, skin);
        zoePrintf("Considering %s at %d\n", skin->GetID().c_str(), i);
        if (skin == current)
        {
            zoePrintf("gotcha\n");
            found = true;
            index = i;
            break;
        }
    }
    ASSERT(535, found);
}

/*
================
SetTitle

Sets the scene's skin title text component to the given skin's identifier
================
*/
static void SetTitle(glScene::World &world, const Data::FrontendSkin &skin)
{
    glScene::Component *cmp = glScene::CmpListFindByName(world.m_components, TITLE_NAME);
    ASSERT(544, cmp);
    glScene::Text *text = dynamic_cast<glScene::Text *>(cmp);
    ASSERT(546, text);
    const std::string &skinName = skin.GetID();
    text->m_text = skinName;
}

/*
================
SkinSelectScreen::OnExit
================
*/
void SkinSelectScreen::OnExit()
{
    Screen::OnExit();
}

/*
================
SkinSelectScreen::OnActive
================
*/
void SkinSelectScreen::OnActive()
{
    Screen::OnActive();
}

/*
================
SkinSelectScreen::OnDeactive

Deactivates the screen and saves the active skin to the player profile if it changed
================
*/
void SkinSelectScreen::OnDeactive()
{
    Screen::OnDeactive();
    std::string str_id(g_FE->GetSkin()->GetID());
    int current_id = atoi(str_id.c_str());
    int profile_id = 0;
    Profile_Space::getProfile()->GetSkin(profile_id);
    if (current_id != profile_id)
    {
        Profile_Space::getProfile()->SetSkin(current_id);
        AutoSave::Save();
    }
}

/*
================
SkinSelectScreen::UnloadAssets

Deletes the loaded thumbnail and banner textures for all front-end skins and clears their handles
================
*/
void SkinSelectScreen::UnloadAssets()
{
    const std::vector<Data::FrontendSkin> &skins = g_contentPack->m_feSkins;
    for (unsigned int num = 0; num < skins.size(); num++)
    {
        zoeGlDeleteTextureRef(m_skinThumbnails[num].m_textureRef);
        zoeGlDeleteTextureRef(m_skinBanner[num].m_textureRef);
        m_skinThumbnails[num].m_textureRef = 0;
        m_skinBanner[num].m_textureRef = 0;
    }
}

/*
================
SkinSelectScreen::LoadAssets

Loads the thumbnail and banner textures for every front-end skin in the content pack
================
*/
void SkinSelectScreen::LoadAssets()
{
    const std::vector<Data::FrontendSkin> &skins = g_contentPack->m_feSkins;
    ASSERT(622, MAX_SKINS >= skins.size());
    for (unsigned int i = 0; i < skins.size(); i++)
    {
        unsigned int tex = LoadTexture(skins[i].GetIcon().c_str());
        m_skinThumbnails[i].m_textureRef = tex;
        tex = LoadTexture(skins[i].GetBanner().c_str());
        m_skinBanner[i].m_textureRef = tex;
    }
}

/*
================
SkinSelectScreen::GetNumSkins

Returns the number of front-end skins available in the content pack
================
*/
unsigned int SkinSelectScreen::GetNumSkins()
{
    const std::vector<Data::FrontendSkin> &skins = g_contentPack->m_feSkins;
    return skins.size();
}
}
