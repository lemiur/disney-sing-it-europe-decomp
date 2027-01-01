// LanguageSelect.cpp -- the language selection screen that picks the game language from a flag carousel

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
static bool g_LdrawCursor = true;
}

namespace Frontend
{
/*
================
LanguageSelectScreen::LanguageSelectScreen

Sets the screen name, transition times and scene script
================
*/
LanguageSelectScreen::LanguageSelectScreen(const std::string &name)
{
    m_name = name;
    m_transitionOnTime = 0.4f;
    m_transitionOffTime = 0.4f;
    m_worldHelper.m_scriptName = "scripts/language.lua";
}

/*
================
LanguageSelectScreen::~LanguageSelectScreen
================
*/
LanguageSelectScreen::~LanguageSelectScreen()
{
}

/*
================
LanguageSelectScreen::UpdateInput

Go applies the language, fills in the credits and requests the logo screen. Otherwise the stick and pad control the highlight bars.
The carousel gets input in either case when a controller is present.
================
*/
void LanguageSelectScreen::UpdateInput()
{
    zoePad::Pad *pad = g_FE->GetController(0);
    bool ignoreWiimote = false;
    if (pad == NULL)
    {
        return;
    }
    if (pad->IsPressed(zoePad::Pad::kGo, 0))
    {
        int lang = (int) m_flags.GetSelectedItemCardUserData();
        Language::E_Language lang_e = (Language::E_Language) lang;
        Language::SetLanguage(lang_e);
        CreditsScreen *credits = (CreditsScreen *) g_FE->GetScreenManager()->GetScreen("Credits");
        credits->FillinCredits();
        TransitionTo("ZoeModeLogo");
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
            UpdateCursorPointer(pad);
        }
    }
    m_flags.UpdateInput();
}

/*
================
LanguageSelectScreen::UpdateActive

Updates the base screen and the flag carousel
================
*/
void LanguageSelectScreen::UpdateActive(const float elapsed)
{
    Screen::UpdateActive(elapsed);
    m_flags.Update(elapsed);
}

/*
================
LanguageSelectScreen::Draw

Renders the flag carousel faded by the screen transition, then draws the screen scene
================
*/
void LanguageSelectScreen::Draw()
{
    float alpha = 1.0f;
    if (m_screenState == Screen_TransitionOn || m_screenState == Screen_TransitionOff)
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
    m_flags.Render(alpha);
    Screen::Draw();
}

/*
================
LanguageSelectScreen::OnEnter

Unmaps the left stick from the directional pad, enters the carousel and finds the highlight bars
================
*/
void LanguageSelectScreen::OnEnter()
{
    Screen::OnEnter();
    zoePrintf("entering Language Select Screen\n");
    MapControllerAnalogue(false);
    m_flags.OnEnter();
    m_HorizontalBarTop = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "LanguageSelect_HorizontalBar_Top_Selected");
    ASSERT(196, m_HorizontalBarTop);
    m_HorizontalBarBottom = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "LanguageSelect_HorizontalBar_Bottom_Selected");
    ASSERT(200, m_HorizontalBarBottom);
}

/*
================
LanguageSelectScreen::OnExit

Restores digital mapping on the left stick and exits the flag carousel
================
*/
void LanguageSelectScreen::OnExit()
{
    Screen::OnExit();
    MapControllerAnalogue(true);
    m_flags.OnExit();
}

/*
================
LanguageSelectScreen::OnActive
================
*/
void LanguageSelectScreen::OnActive()
{
    Screen::OnActive();
}

/*
================
LanguageSelectScreen::OnDeactive
================
*/
void LanguageSelectScreen::OnDeactive()
{
    Screen::OnDeactive();
}

/*
================
LanguageSelectScreen::UnloadAssets

On the first call, attempts to delete one texture reference per language
================
*/
void LanguageSelectScreen::UnloadAssets()
{
    static bool bDestroyed = false;
    if (!bDestroyed)
    {
        bDestroyed = true;
        // BUG: m_language_flags has only 3 elements, so indices 3..11 read past the array
        // The loop should stop at the number of stored textures.
        for (int num = 0; num < Language::NUMBER_OF_LANGUAGES; num++)
        {
            unsigned int tex = m_language_flags[num];
            zoeGlDeleteTextureRef(tex);
        }
    }
}

/*
================
LanguageSelectScreen::LoadAssets

Loads the six European language flag textures once and adds them to the flag carousel
================
*/
void LanguageSelectScreen::LoadAssets()
{
    static bool bLoaded = false;
    if (!bLoaded)
    {
        bLoaded = true;
        const std::string prefix("frontend/common/textures/flags/");
        // BUG: m_language_flags has only 3 elements, so indices 3..5 overwrite
        // m_HorizontalBarTop, m_HorizontalBarBottom and the word immediately after them.
        // Each loaded flag needs its own slot.
        m_language_flags[Language::LANGUAGE_DUTCH] = LoadTexture(prefix + "dutch.tex");
        m_language_flags[Language::LANGUAGE_ENGLISH] = LoadTexture(prefix + "english.tex");
        m_language_flags[Language::LANGUAGE_FRENCH] = LoadTexture(prefix + "french.tex");
        m_language_flags[Language::LANGUAGE_GERMAN] = LoadTexture(prefix + "german.tex");
        m_language_flags[Language::LANGUAGE_ITALIAN] = LoadTexture(prefix + "italian.tex");
        m_language_flags[Language::LANGUAGE_SPANISH] = LoadTexture(prefix + "spanish.tex");
        m_flags.AddItemCard(m_language_flags[Language::LANGUAGE_ENGLISH], (void *) Language::LANGUAGE_ENGLISH);
        m_flags.AddItemCard(m_language_flags[Language::LANGUAGE_FRENCH], (void *) Language::LANGUAGE_FRENCH);
        m_flags.AddItemCard(m_language_flags[Language::LANGUAGE_SPANISH], (void *) Language::LANGUAGE_SPANISH);
        m_flags.AddItemCard(m_language_flags[Language::LANGUAGE_ITALIAN], (void *) Language::LANGUAGE_ITALIAN);
        m_flags.AddItemCard(m_language_flags[Language::LANGUAGE_GERMAN], (void *) Language::LANGUAGE_GERMAN);
        m_flags.AddItemCard(m_language_flags[Language::LANGUAGE_DUTCH], (void *) Language::LANGUAGE_DUTCH);
    }
}

/*
================
LanguageSelectScreen::MapControllerAnalogue

Maps or unmaps controller 0's left analogue stick as the directional pad
================
*/
void LanguageSelectScreen::MapControllerAnalogue(bool analogueAsDigital)
{
    zoePad::Pad *pad = g_FE->GetController(0);
    zoePad::Pad::DigitalPadId padDig = analogueAsDigital ? zoePad::Pad::kDirectionPad : zoePad::Pad::kNoPad;
    pad->MapStickAsDigital(zoePad::Pad::kLeftStick, padDig);
}

/*
================
LanguageSelectScreen::LoadCursor

Loads the cursor texture, creates the pointer cursor sized for the display aspect ratio and enables it for controller 0
================
*/
void LanguageSelectScreen::LoadCursor()
{
    m_cursorTexture = LoadTexture("frontend/common/textures/sysbox/cursor.tex");
    m_cursor = new Cursor(new TextureRenderer(m_cursorTexture), new TextureRenderer(m_cursorTexture), 60.0f, 67.0f);
    if (IsWidescreenDisplay())
    {
        m_cursor->SetScreenDimensions(g_kGameWidth, g_kGameHeight);
    }
    else
    {
        m_cursor->SetScreenDimensions(g_kGameWidth - g_kCutOffX * 2.0f, g_kGameHeight);
        m_cursor->SetScreenZeroOffset(g_kCutOffX);
    }
    m_cursor->SetPadNumber(0);
    m_cursor->Enable();
    m_cursor->Show();
    m_cursor->SetAutoPadMove(false);
}

/*
================
LanguageSelectScreen::UnloadCursor

Destroys the cursor and releases its texture
================
*/
void LanguageSelectScreen::UnloadCursor()
{
    if (m_cursor != NULL)
    {
        delete m_cursor;
        m_cursor = NULL;
    }
    zoeGlDeleteTextureRef(m_cursorTexture);
}

/*
================
LanguageSelectScreen::UpdateCursor

Updates the pointer cursor if one has been created
================
*/
void LanguageSelectScreen::UpdateCursor()
{
    if (m_cursor != NULL)
    {
        m_cursor->Update();
    }
}

/*
================
LanguageSelectScreen::DrawCursor

Draws the pointer cursor when cursor drawing is enabled and the cursor exists
================
*/
void LanguageSelectScreen::DrawCursor()
{
    if (!g_LdrawCursor)
    {
        return;
    }
    if (m_cursor != NULL)
    {
        m_cursor->Render();
    }
}

/*
================
LanguageSelectScreen::UpdateCursorPointer
================
*/
void LanguageSelectScreen::UpdateCursorPointer(zoePad::Pad *pad)
{
}
}
