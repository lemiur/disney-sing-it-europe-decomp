// ScoreNameMessageBox.cpp -- modal overlay box for entering a player's name for a score

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
enum
{
    kCreaProf_Name,
    kCreaProf_Exit
};

/*
================
ScoreNameMessageBox::ScoreNameMessageBox

Prepares the score-name prompt with instant transitions, its scene script, a name-entry helper, and the overlay texture
================
*/
ScoreNameMessageBox::ScoreNameMessageBox()
{
    m_transitionOnTime = 0.0f;
    m_transitionOffTime = 0.0f;
    m_worldHelper.m_scriptName = "scripts/scorname.lua";
    m_textEntry = new ScoreNameEntry;
    m_bIsDone = true;
    m_overlay = LoadTexture("frontend/common/textures/sysbox/overlay.tex");
}

/*
================
ScoreNameMessageBox::~ScoreNameMessageBox

Releases the overlay texture and destroys the name-entry helper
================
*/
ScoreNameMessageBox::~ScoreNameMessageBox()
{
    zoeGlDeleteTextureRef(m_overlay);
    delete m_textEntry;
}

/*
================
ScoreNameMessageBox::UpdateInput

Forwards controller input to the name-entry widget while editing, or handles moving between
and activating the name and exit buttons. Moves focus to the exit button once name entry completes.
================
*/
void ScoreNameMessageBox::UpdateInput()
{
    zoePad::Pad *pad = g_FE->GetController(0);

    if (m_textEntry->GetEnabled())
    {
        m_textEntry->UpdateInput();
    }
    else if (pad != NULL)
    {
        if (pad->IsHeld(zoePad::Pad::kGo))
        {
            Press(m_selectedIndex);
        }

        if (pad->IsPressed(zoePad::Pad::kBack, 0))
        {
            Highlight(kCreaProf_Exit);
        }
        else if (pad->IsPressed(zoePad::Pad::kGo, 0))
        {
            Press(m_selectedIndex);

            switch (m_selectedIndex)
            {
            case kCreaProf_Name:
                m_textEntry->Enable();
                break;
            case kCreaProf_Exit:
                SetPrimed(false);
                strncpy(mp_TargetString, (const char *) m_textEntry->GetName(), 16);
                mp_TargetString[15] = '\0'; // The entry takes 16 characters. The last one is lost here.
                break;
            default:
                ASSERT(134, 0);
                break;
            }
        }
        else if (pad->IsPressed(zoePad::Pad::kLeft, 0))
        {
            switch (m_selectedIndex)
            {
            case kCreaProf_Name:
                Highlight(kCreaProf_Exit);
                break;
            case kCreaProf_Exit:
                Highlight(kCreaProf_Name);
                break;
            default:
                ASSERT(149, 0);
                break;
            }
        }
        else if (pad->IsPressed(zoePad::Pad::kRight, 0))
        {
            switch (m_selectedIndex)
            {
            case kCreaProf_Name:
                Highlight(kCreaProf_Exit);
                break;
            case kCreaProf_Exit:
                Highlight(kCreaProf_Name);
                break;
            default:
                ASSERT(164, 0);
                break;
            }
        }
        else if (pad->IsPressed(zoePad::Pad::kUp, 0))
        {
            switch (m_selectedIndex)
            {
            case kCreaProf_Name:
                Highlight(kCreaProf_Name);
                break;
            case kCreaProf_Exit:
                Highlight(kCreaProf_Name);
                break;
            default:
                ASSERT(179, 0);
                break;
            }
        }
        else if (pad->IsPressed(zoePad::Pad::kDown, 0))
        {
            switch (m_selectedIndex)
            {
            case kCreaProf_Name:
                Highlight(kCreaProf_Exit);
                break;
            case kCreaProf_Exit:
                Highlight(kCreaProf_Exit);
                break;
            default:
                ASSERT(194, 0);
                break;
            }
        }
        else
        {
            PointerCollisionCheck();
        }
    }

    if (m_textEntry->GetInputFinished() == true)
    {
        Highlight(kCreaProf_Exit);
        m_textEntry->SetInputFinished(false);
    }
}

/*
================
ScoreNameMessageBox::PointerCollisionCheck
================
*/
void ScoreNameMessageBox::PointerCollisionCheck()
{
}

/*
================
ScoreNameMessageBox::UpdateActive

Updates the screen scene, the name-entry widget, and the button highlight pulse
================
*/
void ScoreNameMessageBox::UpdateActive(const float elapsed)
{
    Screen::UpdateActive(elapsed);
    m_textEntry->UpdateActive(elapsed);
    PulsateHighlight(elapsed);
}

/*
================
ScoreNameMessageBox::OnEnter

Binds the title text, name-entry arrows, and button sprites from the scene and seeds the
name field from the target buffer. Starts with the name button highlighted.
================
*/
void ScoreNameMessageBox::OnEnter()
{
    Screen::OnEnter();
    ASSERT(301, m_worldHelper.m_world);

    glScene::Text *titleText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "title");
    ASSERT(307, titleText);
    titleText->m_text = m_Title;

    glScene::Text *nameText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "creaprof_textEntry_name_text");
    ASSERT(315, nameText);
    m_textEntry->SetNameText(nameText);

    glScene::Sprite *upSpriteSelected = (glScene::Sprite *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "creaprof_textEntry_arrowUp_selected_sprite");
    ASSERT(322, upSpriteSelected);
    m_textEntry->SetSprite(0, 0, upSpriteSelected);

    glScene::Sprite *downSpriteSelected = (glScene::Sprite *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "creaprof_textEntry_arrowDown_selected_sprite");
    ASSERT(329, downSpriteSelected);
    m_textEntry->SetSprite(1, 0, downSpriteSelected);

    glScene::Sprite *upSpriteDeselected = (glScene::Sprite *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "creaprof_textEntry_arrowUp_deselected_sprite");
    ASSERT(336, upSpriteDeselected);
    m_textEntry->SetSprite(0, 1, upSpriteDeselected);

    glScene::Sprite *downSpriteDeselected = (glScene::Sprite *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "creaprof_textEntry_arrowDown_deselected_sprite");
    ASSERT(343, downSpriteDeselected);
    m_textEntry->SetSprite(1, 1, downSpriteDeselected);

    m_pressed[kCreaProf_Name] = m_selected[kCreaProf_Name] = (glScene::Sprite *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "creaprof_textEntry_bck_selected_sprite");
    ASSERT(352, m_pressed[kCreaProf_Name]);

    m_deselected[kCreaProf_Name] = (glScene::Sprite *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "creaprof_textEntry_bck_deselected_sprite");
    ASSERT(357, m_deselected[kCreaProf_Name]);

    m_selected[kCreaProf_Exit] = (glScene::Sprite *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "creaprof_exit_selected_sprite");
    ASSERT(363, m_selected[kCreaProf_Exit]);

    m_deselected[kCreaProf_Exit] = (glScene::Sprite *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "creaprof_exit_deselected_sprite");
    ASSERT(368, m_deselected[kCreaProf_Exit]);

    m_pressed[kCreaProf_Exit] = (glScene::Sprite *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "creaprof_exit_pressed_sprite");
    ASSERT(373, m_pressed[kCreaProf_Exit]);

    Highlight(kCreaProf_Name);
    m_textEntry->SetName((unsigned char *) mp_TargetString);
}

/*
================
ScoreNameMessageBox::Draw

Draws the overlay and titled screen, then restores the matrix, blend mode and colour
================
*/
void ScoreNameMessageBox::Draw()
{
    glScene::Text *titleText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "title");
    ASSERT(393, titleText);
    titleText->m_text = m_Title;
    unsigned int col = zoeGlGetColor();
    int prevBlendMode = zoeGetBlendmode();
    zoeGlColor(0xFFFFFFFF);
    zoeSetBlendmode(1);
    int mode = zoeGlGetMatrixMode();
    zoeGlMatrixMode(3);
    zoeGlPushMatrix();
    zoeGlLoadIdentity();
    zoeGlUpdateMatrix();
    zoeGlSetTexture(m_overlay);
    zoeGlDrawNonRotatableSpriteTL(0.0f, 0.0f, 0.0f, g_kGameWidth, g_kGameHeight);
    Screen::Draw();
    zoeGlPopMatrix();
    zoeGlMatrixMode(mode);
    zoeGlUpdateMatrix();
    zoeSetBlendmode(prevBlendMode);
    zoeGlColor(col);
}

/*
================
ScoreNameMessageBox::OnExit
================
*/
void ScoreNameMessageBox::OnExit()
{
    Screen::OnExit();
}

/*
================
ScoreNameMessageBox::OnActive
================
*/
void ScoreNameMessageBox::OnActive()
{
    Screen::OnActive();
}

/*
================
ScoreNameMessageBox::OnDeactive
================
*/
void ScoreNameMessageBox::OnDeactive()
{
    Screen::OnDeactive();
}

/*
================
ScoreNameMessageBox::UnloadAssets
================
*/
void ScoreNameMessageBox::UnloadAssets()
{
}

/*
================
ScoreNameMessageBox::LoadAssets
================
*/
void ScoreNameMessageBox::LoadAssets()
{
}

/*
================
ScoreNameMessageBox::Press

Hides the pressed and selected sprites before showing the requested pressed sprite
================
*/
void ScoreNameMessageBox::Press(int button)
{
    ResetAll();
    m_pressed[button]->m_color = 0xFFFFFFFF;
}

/*
================
ScoreNameMessageBox::Highlight

Selects the button and hides the pressed and selected sprites until the next update
================
*/
void ScoreNameMessageBox::Highlight(int button)
{
    m_selectedIndex = button;
    ResetAll();
}

/*
================
ScoreNameMessageBox::ResetAll

Hides the pressed and selected sprites for both buttons by setting their alpha to zero
================
*/
void ScoreNameMessageBox::ResetAll()
{
    for (int i = 0; i < 2; i++)
    {
        m_pressed[i]->m_color = 0xFFFFFF00;
        m_selected[i]->m_color = 0xFFFFFF00;
    }
}

/*
================
ScoreNameMessageBox::PulsateHighlight

Pulses the alpha of the selected button's highlight sprite between transparent and opaque.
Hides the highlight sprite while a separate pressed sprite is shown.
================
*/
void ScoreNameMessageBox::PulsateHighlight(const float elapsed)
{
    static bool bIncreasing = false;
    static float alpha = 0.0f;

    if (bIncreasing)
    {
        alpha += elapsed * 2.0f;
        if (alpha > 1.0f)
        {
            alpha = 1.0f;
            bIncreasing = false;
        }
    }
    else
    {
        alpha -= elapsed * 2.0f;
        if (alpha < 0.0f)
        {
            alpha = 0.0f;
            bIncreasing = true;
        }
    }

    unsigned int color = (unsigned int) (alpha * 255.0f) | 0xFFFFFF00;
    if (m_pressed[m_selectedIndex]->m_color != 0xFFFFFFFF || m_selectedIndex == kCreaProf_Name)
    {
        m_selected[m_selectedIndex]->m_color = color;
    }
    else
    {
        m_selected[m_selectedIndex]->m_color = 0xFFFFFF00;
    }
}

/*
================
ScoreNameMessageBox::SetPrimed

Marks the box as active when primed, or finished when cleared
================
*/
void ScoreNameMessageBox::SetPrimed(bool a_bState)
{
    m_bIsDone = !a_bState;
}

/*
================
ScoreNameMessageBox::IsDone

Starts true and stays false from priming until the box is marked done again
================
*/
bool ScoreNameMessageBox::IsDone()
{
    return m_bIsDone;
}

/*
================
ScoreNameMessageBox::SetNameTarget

Reads the initial name from the destination buffer. The caller must supply at least 16 bytes.
================
*/
void ScoreNameMessageBox::SetNameTarget(char *ap_TargetArray)
{
    mp_TargetString = ap_TargetArray;
    m_textEntry->SetName((unsigned char *) mp_TargetString);
}

/*
================
ScoreNameMessageBox::SetTitle

Sets the heading displayed by Draw
================
*/
void ScoreNameMessageBox::SetTitle(std::string a_Title)
{
    m_Title = a_Title;
}
}
