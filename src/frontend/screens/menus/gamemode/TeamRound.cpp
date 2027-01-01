// TeamRound.cpp -- team play round setup screen for choosing the sequence of Duet and Versus rounds

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
enum { BUTTON_TEAM_DUET = 0, BUTTON_TEAM_RANDOM = 2 };

/*
================
TeamRoundScreen::TeamRoundScreen

Creates the four action buttons, six visible round slots and scroll removal callback
================
*/
TeamRoundScreen::TeamRoundScreen(const std::string &name)
    : SingItGenericMenuScreen(name), m_scrollMenu(name)
{
    m_name = name;
    m_transitionOnTime = 0.3f;
    m_transitionOffTime = 0.3f;
    m_worldHelper.m_scriptName = "scripts/teamrnd.lua";
    m_InfoBarOverlay = NULL;
    for (int num = 0; num < 4; num++)
    {
        m_menu.AddItem(new glSceneButtonMenuItem);
    }
    m_menu.SetSelectedItemNum(0);
    for (int num = 0; num < 6; num++)
    {
        m_scrollMenu.AddItem(new glSceneButtonMenuItem);
    }
    m_scrollMenu.SetSelectedItemNum(0);
    m_scrollMenu.SetSelectionCB(TeamRoundScreen::ScrollSelectionActionStatic, this);
}

/*
================
TeamRoundScreen::~TeamRoundScreen
================
*/
TeamRoundScreen::~TeamRoundScreen()
{
}

/*
================
TeamRoundScreen::UpdateButtons

Looks up both hit boxes. IsInsideHighlight always returns false here, so neither menu changes focus.
================
*/
void TeamRoundScreen::UpdateButtons()
{
    glScene::Sprite *sprite = (glScene::Sprite *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "scorebreakdown_ScRolInset_M");
    if (IsInsideHighlight(sprite))
    {
        if (!m_menu.IsFocused())
        {
            m_menu.SetFocus(true);
            m_scrollMenu.SetFocus(false);
        }
        SetInfoText();
    }
    sprite = (glScene::Sprite *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "TeamRound_Scroll_HitBox");
    if (IsInsideHighlight(sprite) && !m_scrollMenu.IsEmpty())
    {
        if (m_menu.IsFocused())
        {
            m_menu.SetFocus(false);
            m_scrollMenu.SetFocus(true);
            int curFocus = zoeMath::Min<int>(m_scrollMenu.GetSelectedItemNum(), m_scrollMenu.GetNumItems() - 1);
            curFocus = zoeMath::Max<int>(0, curFocus);
            m_scrollMenu.SetSelectedItemNum(curFocus);
        }
        SetInfoText();
    }
}

/*
================
TeamRoundScreen::UpdateInput

Handles controller navigation between the action menu and the round list.
Go adds a round, removes the chosen one or starts team play. Back removes the last round, or leaves when there is none.
================
*/
void TeamRoundScreen::UpdateInput()
{
    if (m_scrollMenu.IsEmpty() && m_scrollMenu.IsFocused())
    {
        // BUG: doesn't call SetInfoText as the other changes of focus do. The prompt for Go stays missing after
        // the last round has been removed from the focused list, until the text is next set.
        m_menu.SetFocus(true);
        m_scrollMenu.SetFocus(false);
    }
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        if (pad->IsPressed(zoePad::Pad::kLeft, 0) || pad->IsPressed(zoePad::Pad::kRight, 0))
        {
            g_FE->PlaySound(kFrontEndSoundMenuNavigate);
            if (m_menu.IsFocused() && !m_scrollMenu.IsEmpty())
            {
                m_menu.SetFocus(false);
                m_scrollMenu.SetFocus(true);
                int curFocus = zoeMath::Min<int>(m_scrollMenu.GetSelectedItemNum(), m_scrollMenu.GetNumItems() - 1);
                curFocus = zoeMath::Max<int>(0, curFocus);
                m_scrollMenu.SetSelectedItemNum(curFocus);
            }
            else
            {
                m_menu.SetFocus(true);
                m_scrollMenu.SetFocus(false);
            }
            SetInfoText();
        }
        if (pad->IsPressed(zoePad::Pad::kGo, 0))
        {
            g_FE->PlaySound(kFrontEndSoundMenuSelect);
            if (m_menu.IsFocused())
            {
                int selectedButtonNum = m_menu.GetSelectedItemNum();
                if (selectedButtonNum == 3)
                {
                    std::vector<int> games;
                    const std::vector<std::string> &names = m_scrollMenu.GetVirtualButtonNames();
                    if (names.size() != 0)
                    {
                        for (int i = 0; i < (int) names.size(); i++)
                        {
                            if (names[i] == Language::GetString(35))
                            {
                                games.push_back(SCREEN_MODE_DUET);
                            }
                            else
                            {
                                games.push_back(SCREEN_MODE_VERSUS);
                            }
                        }
                        TeamPlayGameAction::GetTeamPlayAction()->Setup(games);
                        TransitionTo("TeamPlayLogic");
                    }
                }
                else
                {
                    if (selectedButtonNum == BUTTON_TEAM_RANDOM)
                    {
                        selectedButtonNum = ranRange(BUTTON_TEAM_DUET, BUTTON_TEAM_RANDOM - 1);
                    }
                    ASSERT(175, selectedButtonNum >= BUTTON_TEAM_DUET && selectedButtonNum < BUTTON_TEAM_RANDOM);
                    // BUTTON_TEAM_DUET adds string 36, which starts a Versus round above. The ASSERT names the button,
                    // so either that name or this choice is wrong. The texts on the buttons aren't known.
                    std::string mess(selectedButtonNum != BUTTON_TEAM_DUET ? Language::GetString(35) : Language::GetString(36));
                    m_scrollMenu.AddEntry(mess, -1);
                    SetButtonEnabledness();
                }
            }
            else
            {
                ASSERT(184, m_scrollMenu.IsFocused());
                m_scrollMenu.DoButtonAction();
            }
        }
        else if (pad->IsPressed(zoePad::Pad::kBack, 0))
        {
            if (m_scrollMenu.IsEmpty())
            {
                g_FE->PlaySound(kFrontEndSoundMenuSelect);
                m_menu.SetTransitioningBack();
                TransitionBack();
            }
            else
            {
                g_FE->PlaySound(kFrontEndSound_GIG_REMOVE);
                int which = m_scrollMenu.GetCurrentVirtualEntryNum() - 1;
                m_scrollMenu.RemoveEntry(which, true);
                SetButtonEnabledness();
            }
        }
    }
}

/*
================
TeamRoundScreen::ScrollSelectionAction

Removes the selected round from the round list and updates the menu buttons
================
*/
void TeamRoundScreen::ScrollSelectionAction(int which)
{
    m_scrollMenu.RemoveEntry(which, false);
    SetButtonEnabledness();
}

/*
================
TeamRoundScreen::UpdateActive

Updates the base menu screen and the round list menu
================
*/
void TeamRoundScreen::UpdateActive(const float elapsed)
{
    SingItGenericMenuScreen::UpdateActive(elapsed);
    m_scrollMenu.Update(elapsed);
}

/*
================
TeamRoundScreen::Draw

Resets the drawing colour to white and draws the screen
================
*/
void TeamRoundScreen::Draw()
{
    zoeGlColor(0xFFFFFFFF);
    Screen::Draw();
}

/*
================
TeamRoundScreen::OnEnter

Initialises both menus in the scene world, enables button state colouring, shows the info bar overlay and refreshes button states
================
*/
void TeamRoundScreen::OnEnter()
{
    SingItGenericMenuScreen::OnEnter();
    m_menu.SetWorld(m_worldHelper.m_world);
    m_menu.OnEnter(false);
    m_menu.SetFocus(true);
    for (int i = 0; i < 4; i++)
    {
        glSceneButtonMenuItem *mi = dynamic_cast<glSceneButtonMenuItem *>(m_menu.GetMenuItem(i));
        ASSERT(259, mi);
        mi->SetEnabledColouring(true);
    }
    m_scrollMenu.SetWorld(m_worldHelper.m_world);
    m_scrollMenu.OnEnter(true);
    m_scrollMenu.SetFocus(false);
    m_InfoBarOverlay = dynamic_cast<glScene::Text *>(glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "InfoBarOverlay"));
    ASSERT(275, m_InfoBarOverlay);
    m_InfoBarOverlay->m_visible = true;
    SetButtonEnabledness();
}

/*
================
TeamRoundScreen::OnExit
================
*/
void TeamRoundScreen::OnExit()
{
    SingItGenericMenuScreen::OnExit();
}

/*
================
TeamRoundScreen::UnloadAssets
================
*/
void TeamRoundScreen::UnloadAssets()
{
}

/*
================
TeamRoundScreen::LoadAssets
================
*/
void TeamRoundScreen::LoadAssets()
{
}

/*
================
TeamRoundScreen::SetButtonEnabledness

Enables or disables the add-round and start buttons according to whether the round list is empty or full.
Advances the selection if the current button becomes disabled and refreshes the info bar.
================
*/
void TeamRoundScreen::SetButtonEnabledness()
{
    if (m_scrollMenu.IsFull())
    {
        m_menu.GetMenuItem(BUTTON_TEAM_DUET)->Disable();
        m_menu.GetMenuItem(1)->Disable();
        m_menu.GetMenuItem(BUTTON_TEAM_RANDOM)->Disable();
        m_menu.GetMenuItem(3)->Enable();
    }
    else if (m_scrollMenu.IsEmpty())
    {
        m_menu.GetMenuItem(BUTTON_TEAM_DUET)->Enable();
        m_menu.GetMenuItem(1)->Enable();
        m_menu.GetMenuItem(BUTTON_TEAM_RANDOM)->Enable();
        m_menu.GetMenuItem(3)->Disable();
    }
    else
    {
        m_menu.GetMenuItem(BUTTON_TEAM_DUET)->Enable();
        m_menu.GetMenuItem(1)->Enable();
        m_menu.GetMenuItem(BUTTON_TEAM_RANDOM)->Enable();
        m_menu.GetMenuItem(3)->Enable();
    }
    if (!m_menu.GetMenuItem(m_menu.GetSelectedItemNum())->IsEnabled())
    {
        m_menu.MoveMenuItem(1);
    }
    SetInfoText();
}

/*
================
TeamRoundScreen::SetInfoText

Builds the button prompt text for the info bar overlay based on menu focus and whether any rounds have been added
================
*/
void TeamRoundScreen::SetInfoText()
{
    char buffer[256] = "";
    if (m_scrollMenu.IsFocused())
    {
    }
    else
    {
        strcat(buffer, Language::GetString(296));
        strcat(buffer, " ");
        strcat(buffer, Language::GetString(268));
        strcat(buffer, " ");
    }
    if (!m_scrollMenu.IsEmpty())
    {
        strcat(buffer, Language::GetString(298));
        strcat(buffer, " ");
    }
    else
    {
        strcat(buffer, Language::GetString(295));
        strcat(buffer, " ");
    }
    ASSERT(363, m_InfoBarOverlay);
    m_InfoBarOverlay->m_text = buffer;
}

/*
================
TeamRoundScreen::IsInsideHighlight

Always returns false, leaving pointer highlight detection disabled
================
*/
bool TeamRoundScreen::IsInsideHighlight(glScene::Sprite *sprite)
{
    return false;
}
}
