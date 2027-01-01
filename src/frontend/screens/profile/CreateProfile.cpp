// CreateProfile.cpp -- screen where the player enters a name and saves a new profile

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
enum
{
    kCreaProf_Name,
    kCreaProf_Save,
    kCreaProf_Exit
};

/*
================
CreateProfileScreen::CreateProfileScreen

Sets up the create-profile screen with its scene script, a new text entry widget, and MainMenu as the default next screen
================
*/
CreateProfileScreen::CreateProfileScreen(const std::string &name)
{
    m_name = name;
    m_transitionOnTime = 0.0f;
    m_transitionOffTime = 0.0f;
    m_worldHelper.m_scriptName = "scripts/creaprof.lua";
    m_textEntry = new TextEntry;
    m_nextScreen = "MainMenu";
}

/*
================
CreateProfileScreen::~CreateProfileScreen
================
*/
CreateProfileScreen::~CreateProfileScreen()
{
    delete m_textEntry;
}

/*
================
CreateProfileScreen::setDefaultOverlay

Sets the info bar text to the default accept prompt
================
*/
void CreateProfileScreen::setDefaultOverlay()
{
    std::string s_newOverlay;
    s_newOverlay += Language::GetString(Language::GetStringId("FRONTEND_InfobarAccept"));
    subtitleText->m_text = s_newOverlay;
}

/*
================
CreateProfileScreen::setOverTextEntryOverlay

Sets the info bar text to prompt the player to press the accept button to enter a name
================
*/
void CreateProfileScreen::setOverTextEntryOverlay()
{
    std::string s_newOverlay;
    s_newOverlay += Language::GetString(Language::GetStringId("FRONTEND_InfobarABtn"));
    s_newOverlay += " ";
    s_newOverlay += Language::GetString(Language::GetStringId("PERSONALIZE_EnterName"));
    subtitleText->m_text = s_newOverlay;
}

/*
================
CreateProfileScreen::setTextEntryOverlay

Sets the info bar text shown while the player is editing the profile name
================
*/
void CreateProfileScreen::setTextEntryOverlay()
{
    std::string s_newOverlay;
    s_newOverlay += Language::GetString(Language::GetStringId("FRONTEND_InfobarAccept"));
    subtitleText->m_text = s_newOverlay;
}

/*
================
CreateProfileScreen::UpdateInput

Forwards input to the text entry widget when active, or handles menu navigation between the name field, save, and exit buttons
================
*/
void CreateProfileScreen::UpdateInput()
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
            case kCreaProf_Save:
                SaveProfile();
                break;
            case kCreaProf_Exit:
                TransitionBack();
                break;
            default:
                ASSERT(153, 0);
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
            case kCreaProf_Save:
                Highlight(kCreaProf_Name);
                break;
            case kCreaProf_Exit:
                Highlight(kCreaProf_Save);
                break;
            default:
                ASSERT(171, 0);
                break;
            }
        }
        else if (pad->IsPressed(zoePad::Pad::kDown, 0))
        {
            switch (m_selectedIndex)
            {
            case kCreaProf_Name:
                Highlight(kCreaProf_Save);
                break;
            case kCreaProf_Save:
                Highlight(kCreaProf_Exit);
                break;
            case kCreaProf_Exit:
                Highlight(kCreaProf_Exit);
                break;
            default:
                ASSERT(189, 0);
                break;
            }
        }
        else
        {
            PointerCollisionCheck();
        }
    }
}

/*
================
CreateProfileScreen::SaveProfile

Highlights the name field for an empty name or one or two spaces. Otherwise saves the profile name and starts the next transition.
================
*/
void CreateProfileScreen::SaveProfile()
{
    char *buffer = (char *) m_textEntry->GetName();
    std::string s_profileName(buffer);
    int b_isBlank = 1;
    for (int i = 0; i < (int) s_profileName.length(); i++)
    {
        // BUG: substr(i, i + 1) takes two spaces at i == 1 if available. The test needs substr(i, 1).
        std::string s_temp = s_profileName.substr(i, i + 1);
        if (s_temp != " ")
        {
            b_isBlank = 0;
            i = s_profileName.length();
        }
    }
    if (!b_isBlank)
    {
        Profile_Space::Profile::getInstance()->SetName((char *) m_textEntry->GetName());
        AutoSave::Save();
        TransitionTo(m_nextScreen);
    }
    else
    {
        Highlight(kCreaProf_Name);
    }
}

/*
================
CreateProfileScreen::PointerCollisionCheck

Ignores pointer input
================
*/
void CreateProfileScreen::PointerCollisionCheck()
{
}

/*
================
CreateProfileScreen::UpdateActive

Updates the screen, the text entry widget even when disabled, and the button highlight
================
*/
void CreateProfileScreen::UpdateActive(const float elapsed)
{
    Screen::UpdateActive(elapsed);
    m_textEntry->UpdateActive(elapsed);
    PulsateHighlight(elapsed);
}

/*
================
CreateProfileScreen::Draw

Draws the screen and updates the info bar text for the current editing state and highlighted button
================
*/
void CreateProfileScreen::Draw()
{
    Screen::Draw();
    if (m_textEntry->GetEnabled())
    {
        setTextEntryOverlay();
    }
    else
    {
        switch (m_selectedIndex)
        {
        case kCreaProf_Name:
            setOverTextEntryOverlay();
            break;
        default:
            setDefaultOverlay();
            break;
        }
    }
}

/*
================
CreateProfileScreen::OnEnter

Maps the left stick to the D-pad, binds the scene's text and button sprites to the screen and text entry widget,
highlights the name field, and loads the current profile name
================
*/
void CreateProfileScreen::OnEnter()
{
    Screen::OnEnter();
    ASSERT(339, m_worldHelper.m_world);
    zoePad::Pad *pad = g_FE->GetController(0);
    pad->MapStickAsDigital(zoePad::Pad::kLeftStick, zoePad::Pad::kDirectionPad);
    subtitleText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "CreaProf_InfoBarOverlay");
    ASSERT(345, subtitleText);
    glScene::Text *nameText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "creaprof_textEntry_name_text");
    ASSERT(351, nameText);
    m_textEntry->SetNameText(nameText);
    glScene::Sprite *upSpriteSelected = (glScene::Sprite *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "creaprof_textEntry_arrowUp_selected_sprite");
    ASSERT(358, upSpriteSelected);
    m_textEntry->SetSprite(0, 0, upSpriteSelected);
    glScene::Sprite *downSpriteSelected = (glScene::Sprite *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "creaprof_textEntry_arrowDown_selected_sprite");
    ASSERT(365, downSpriteSelected);
    m_textEntry->SetSprite(1, 0, downSpriteSelected);
    glScene::Sprite *upSpriteDeselected = (glScene::Sprite *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "creaprof_textEntry_arrowUp_deselected_sprite");
    ASSERT(372, upSpriteDeselected);
    m_textEntry->SetSprite(0, 1, upSpriteDeselected);
    glScene::Sprite *downSpriteDeselected = (glScene::Sprite *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "creaprof_textEntry_arrowDown_deselected_sprite");
    ASSERT(379, downSpriteDeselected);
    m_textEntry->SetSprite(1, 1, downSpriteDeselected);
    m_pressed[kCreaProf_Name] = m_selected[kCreaProf_Name] = (glScene::Sprite *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "creaprof_textEntry_bck_selected_sprite");
    ASSERT(388, m_pressed[kCreaProf_Name]);
    m_deselected[kCreaProf_Name] = (glScene::Sprite *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "creaprof_textEntry_bck_deselected_sprite");
    ASSERT(393, m_deselected[kCreaProf_Name]);
    m_selected[kCreaProf_Save] = (glScene::Sprite *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "creaprof_save_selected_sprite");
    ASSERT(399, m_selected[kCreaProf_Save]);
    m_deselected[kCreaProf_Save] = (glScene::Sprite *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "creaprof_save_deselected_sprite");
    ASSERT(404, m_deselected[kCreaProf_Save]);
    m_pressed[kCreaProf_Save] = (glScene::Sprite *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "creaprof_save_pressed_sprite");
    ASSERT(409, m_pressed[kCreaProf_Save]);
    m_selected[kCreaProf_Exit] = (glScene::Sprite *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "creaprof_exit_selected_sprite");
    ASSERT(415, m_selected[kCreaProf_Exit]);
    m_deselected[kCreaProf_Exit] = (glScene::Sprite *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "creaprof_exit_deselected_sprite");
    ASSERT(420, m_deselected[kCreaProf_Exit]);
    m_pressed[kCreaProf_Exit] = (glScene::Sprite *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "creaprof_exit_pressed_sprite");
    ASSERT(425, m_pressed[kCreaProf_Exit]);
    Highlight(kCreaProf_Name);
    char buffer[128];
    Profile_Space::Profile::getInstance()->GetName(buffer);
    m_textEntry->SetName((unsigned char *) buffer);
}

/*
================
CreateProfileScreen::OnExit

Exits the screen and, unless returning to the previous screen, notifies the memory card screen that a new profile was created
================
*/
void CreateProfileScreen::OnExit()
{
    Screen::OnExit();
    if (!m_transitionBack)
    {
        MemoryCardScreen *memCard = (MemoryCardScreen *) g_FE->GetScreenManager()->GetScreen("MemoryCard");
        memCard->HandledCreatedNewProfile();
    }
}

/*
================
CreateProfileScreen::OnActive
================
*/
void CreateProfileScreen::OnActive()
{
    Screen::OnActive();
}

/*
================
CreateProfileScreen::OnDeactive
================
*/
void CreateProfileScreen::OnDeactive()
{
    Screen::OnDeactive();
}

/*
================
CreateProfileScreen::UnloadAssets
================
*/
void CreateProfileScreen::UnloadAssets()
{
}

/*
================
CreateProfileScreen::LoadAssets
================
*/
void CreateProfileScreen::LoadAssets()
{
}

/*
================
CreateProfileScreen::Press

Hides pressed and selected sprites before showing the requested pressed sprite
================
*/
void CreateProfileScreen::Press(int button)
{
    ResetAll();
    m_pressed[button]->m_color = 0xFFFFFFFF;
}

/*
================
CreateProfileScreen::Highlight

Selects the given button and resets all button highlight and pressed sprites to transparent
================
*/
void CreateProfileScreen::Highlight(int button)
{
    m_selectedIndex = button;
    ResetAll();
}

/*
================
CreateProfileScreen::ResetAll

Hides the pressed and selected highlight sprites of all three buttons by setting their alpha to zero
================
*/
void CreateProfileScreen::ResetAll()
{
    for (int i = 0; i < 3; i++)
    {
        m_pressed[i]->m_color = 0xFFFFFF00;
        m_selected[i]->m_color = 0xFFFFFF00;
    }
}

/*
================
CreateProfileScreen::PulsateHighlight

Pulses the selected button's highlight sprite alpha between transparent and opaque, or hides it while a non-name button is pressed
================
*/
void CreateProfileScreen::PulsateHighlight(const float elapsed)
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
}
