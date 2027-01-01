// LoadSaveDelete.cpp -- screen for loading and saving the player profile on the memory card

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
enum
{
    kLSD_Button_Load,
    kLSD_Button_Save
};

enum
{
    kLSD_State_Selected,
    kLSD_State_Deselected,
    kLSD_State_Pressed
};

/*
================
LoadSaveDeleteScreen::LoadSaveDeleteScreen

Initialises the profile load/save screen with its name and Lua scene script
================
*/
LoadSaveDeleteScreen::LoadSaveDeleteScreen(const std::string &name)
{
    m_name = name;
    m_transitionOnTime = 0.0f;
    m_transitionOffTime = 0.0f;
    m_MsgPrompt = MSG_NONE;
    m_worldHelper.m_scriptName = "scripts/loadsave.lua";
    m_bFinishedOperation = false;
}

/*
================
LoadSaveDeleteScreen::~LoadSaveDeleteScreen
================
*/
LoadSaveDeleteScreen::~LoadSaveDeleteScreen()
{
}

/*
================
LoadSaveDeleteScreen::UpdateInput

Selects load or save and opens a confirmation prompt. Back returns immediately. Opening either prompt schedules a return on the next input update.
================
*/
void LoadSaveDeleteScreen::UpdateInput()
{
    if (m_bFinishedOperation)
    {
        TransitionBack();
        m_bFinishedOperation = false;
        return;
    }
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        if (pad->IsPressed(zoePad::Pad::kBack, 0))
        {
            g_FE->PlaySound(kFrontEndSoundMenuSelect);
            TransitionBack();
        }
        else if (pad->IsPressed(zoePad::Pad::kGo, 0))
        {
            g_FE->PlaySound(kFrontEndSoundMenuSelect);
            if (Press(m_selectedIndex))
            {
                switch (m_selectedIndex)
                {
                case kLSD_Button_Load:
                    m_bFinishedOperation = true;
                    m_MsgPrompt = MSG_LOAD;
                    g_FE->GetMessageBox()->Activate(Language::GetString(605), 328, 327, MsgBoxCallbackS, this);
                    break;
                case kLSD_Button_Save:
                    {
                        m_bFinishedOperation = true;
                        m_MsgPrompt = MSG_SAVE;
                        const char *msg = Language::GetString(609);
                        g_FE->GetMessageBox()->Activate(msg, 327, 328, MsgBoxCallbackS, this);
                    }
                    break;
                default:
                    ASSERT(121, 0);
                    break;
                }
            }
        }
        else
        {
            bool handledInput = PointerCollisionCheck();
            if (!handledInput)
            {
                if (pad->IsPressed(zoePad::Pad::kUp, 0))
                {
                    g_FE->PlaySound(kFrontEndSoundMenuNavigate);
                    m_selectedIndex--;
                    if (m_selectedIndex < 0)
                    {
                        m_selectedIndex = kLSD_Button_Save;
                    }
                    Highlight(m_selectedIndex);
                }
                else if (pad->IsPressed(zoePad::Pad::kDown, 0))
                {
                    g_FE->PlaySound(kFrontEndSoundMenuNavigate);
                    m_selectedIndex++;
                    if (m_selectedIndex == 2)
                    {
                        m_selectedIndex = kLSD_Button_Load;
                    }
                    Highlight(m_selectedIndex);
                }
            }
        }
    }
}

/*
================
LoadSaveDeleteScreen::PointerCollisionCheck

Always returns false, indicating that no pointer input was handled
================
*/
bool LoadSaveDeleteScreen::PointerCollisionCheck()
{
    bool handledInput = false;
    return handledInput;
}

/*
================
LoadSaveDeleteScreen::UpdateActive

Pulses the highlighted button and updates the active screen
================
*/
void LoadSaveDeleteScreen::UpdateActive(const float elapsed)
{
    PulsateHighlight(elapsed);
    Screen::UpdateActive(elapsed);
}

/*
================
LoadSaveDeleteScreen::Draw
================
*/
void LoadSaveDeleteScreen::Draw()
{
    Screen::Draw();
}

/*
================
LoadSaveDeleteScreen::OnEnter

Looks up the load and save button sprites in the scene, highlights the load button, and clears the active memory card operation
================
*/
void LoadSaveDeleteScreen::OnEnter()
{
    Screen::OnEnter();
    m_sprites[kLSD_Button_Load][kLSD_State_Selected] =
        (glScene::Sprite *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "loadsave_load_selected_sprite");
    ASSERT(262, m_sprites[kLSD_Button_Load][kLSD_State_Selected]);
    m_sprites[kLSD_Button_Load][kLSD_State_Deselected] =
        (glScene::Sprite *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "loadsave_load_deselected_sprite");
    ASSERT(267, m_sprites[kLSD_Button_Load][kLSD_State_Deselected]);
    m_sprites[kLSD_Button_Load][kLSD_State_Pressed] =
        (glScene::Sprite *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "loadsave_load_pressed_sprite");
    ASSERT(272, m_sprites[kLSD_Button_Load][kLSD_State_Pressed]);
    m_sprites[kLSD_Button_Save][kLSD_State_Selected] =
        (glScene::Sprite *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "loadsave_save_selected_sprite");
    ASSERT(279, m_sprites[kLSD_Button_Save][kLSD_State_Selected]);
    m_sprites[kLSD_Button_Save][kLSD_State_Deselected] =
        (glScene::Sprite *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "loadsave_save_deselected_sprite");
    ASSERT(284, m_sprites[kLSD_Button_Save][kLSD_State_Deselected]);
    m_sprites[kLSD_Button_Save][kLSD_State_Pressed] =
        (glScene::Sprite *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "loadsave_save_pressed_sprite");
    ASSERT(289, m_sprites[kLSD_Button_Save][kLSD_State_Pressed]);
    Highlight(kLSD_Button_Load);
    m_CurrentOp = MCOP_NONE;
}

/*
================
LoadSaveDeleteScreen::OnExit
================
*/
void LoadSaveDeleteScreen::OnExit()
{
    Screen::OnExit();
}

/*
================
LoadSaveDeleteScreen::OnActive
================
*/
void LoadSaveDeleteScreen::OnActive()
{
    Screen::OnActive();
}

/*
================
LoadSaveDeleteScreen::OnDeactive
================
*/
void LoadSaveDeleteScreen::OnDeactive()
{
    Screen::OnDeactive();
}

/*
================
LoadSaveDeleteScreen::UnloadAssets
================
*/
void LoadSaveDeleteScreen::UnloadAssets()
{
}

/*
================
LoadSaveDeleteScreen::LoadAssets
================
*/
void LoadSaveDeleteScreen::LoadAssets()
{
}

/*
================
LoadSaveDeleteScreen::ResetAll

Hides the pressed and selected sprites for both buttons by setting their alpha to zero
================
*/
void LoadSaveDeleteScreen::ResetAll()
{
    for (int i = 0; i < 2; i++)
    {
        m_sprites[i][kLSD_State_Pressed]->m_color = 0xFFFFFF00;
        m_sprites[i][kLSD_State_Selected]->m_color = 0xFFFFFF00;
    }
}

/*
================
LoadSaveDeleteScreen::PulsateHighlight

Pulses the selected button's highlight alpha smoothly between zero and full opacity unless the button is currently pressed
================
*/
void LoadSaveDeleteScreen::PulsateHighlight(const float elapsed)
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
    if (m_sprites[m_selectedIndex][kLSD_State_Pressed]->m_color != 0xFFFFFFFF)
    {
        m_sprites[m_selectedIndex][kLSD_State_Selected]->m_color = color;
    }
}

/*
================
LoadSaveDeleteScreen::Press

Marks the given button as pressed and returns true, or returns false if it is already pressed
================
*/
bool LoadSaveDeleteScreen::Press(int button)
{
    if (m_sprites[button][kLSD_State_Pressed]->m_color == 0xFFFFFFFF)
    {
        return false;
    }
    else
    {
        m_selectedIndex = button;
        ResetAll();
        m_sprites[button][kLSD_State_Pressed]->m_color = 0xFFFFFFFF;
        return true;
    }
}

/*
================
LoadSaveDeleteScreen::Highlight

Selects the given button and clears the highlight and pressed overlays on all buttons
================
*/
void LoadSaveDeleteScreen::Highlight(int button)
{
    m_selectedIndex = button;
    ResetAll();
}

/*
================
LoadSaveDeleteScreen::MsgBoxCallback

Starts the confirmed memory card save, load, or delete operation for the active confirmation prompt. Nothing opens the delete prompt.
================
*/
void LoadSaveDeleteScreen::MsgBoxCallback(int result)
{
    switch (m_MsgPrompt)
    {
    case MSG_SAVE:
        if (result == 0)
        {
            m_CurrentOp = MCOP_SAVE;
            MemCard::Save(MemCardCallback, this);
        }
        break;
    case MSG_LOAD:
        if (result == 1)
        {
            m_CurrentOp = MCOP_LOAD;
            MemCard::Load(MemCardCallback, this);
        }
        break;
    case MSG_DELETE:
        if (result == 1)
        {
            MemCard::Delete(NULL, NULL);
        }
        break;
    default:
        ASSERT(436, false);
        break;
    }
}

/*
================
MsgBoxCallbackS

Forwards a message box response callback to the LoadSaveDeleteScreen instance
================
*/
void MsgBoxCallbackS(void *pParam, int result)
{
    LoadSaveDeleteScreen *pObj = (LoadSaveDeleteScreen *) pParam;
    pObj->MsgBoxCallback(result);
}

/*
================
ExitScreen

Looks up the profile load/save screen and exits it
================
*/
void ExitScreen()
{
    LoadSaveDeleteScreen *screen = (LoadSaveDeleteScreen *) g_FE->GetScreenManager()->GetScreen("LoadSaveDelete");
    screen->Exit();
}

/*
================
EnterScreen

Looks up the profile load/save screen and re-enters it
================
*/
void EnterScreen()
{
    LoadSaveDeleteScreen *screen = (LoadSaveDeleteScreen *) g_FE->GetScreenManager()->GetScreen("LoadSaveDelete");
    screen->Enter();
}

/*
================
LoadSaveDeleteScreen::MemCardCallback

On a successful load, reapplies settings and restores the background and cursors between screen exit and re-entry.
Clears the operation on every result and resets to the menu on an exit request.
================
*/
void LoadSaveDeleteScreen::MemCardCallback(void *pParam, zoeMC::eMCError error, int data)
{
    LoadSaveDeleteScreen *screen = (LoadSaveDeleteScreen *) pParam;
    if (screen->m_CurrentOp == MCOP_LOAD)
    {
        if (error == zoeMC::kMCError_None)
        {
            ExitScreen();
            Profile_Space::Profile::getInstance()->ApplySettings();
            g_FE->SetDrawBackground(true);
            g_FE->SetAllCursorsHidden(false);
            EnterScreen();
        }
    }
    screen->m_CurrentOp = MCOP_NONE;
    if (error == zoeMC::kMCError_ExitApp)
    {
        SING_Reset(SING_RESET_MENU);
    }
}

/*
================
LoadSaveDeleteScreen::Exit
================
*/
void LoadSaveDeleteScreen::Exit()
{
    OnExit();
}

/*
================
LoadSaveDeleteScreen::Enter
================
*/
void LoadSaveDeleteScreen::Enter()
{
    OnEnter();
}
}
