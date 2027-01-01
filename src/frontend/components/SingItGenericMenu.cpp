// SingItGenericMenu.cpp -- frontend menus backed by glScene buttons, including a scrolling list menu

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
/*
================
SingItGenericMenu::SingItGenericMenu

Starts the menu focused with no linked highlight or selected button nodes yet
================
*/
SingItGenericMenu::SingItGenericMenu(const std::string &name)
    : Menu(name), m_focus(true)
{
    m_highlightButton = NULL;
    m_selectedButton = NULL;
}

/*
================
SingItGenericMenu::~SingItGenericMenu
================
*/
SingItGenericMenu::~SingItGenericMenu()
{
}

/*
================
SingItGenericMenu::OnEnter

Resets the transition and highlight pulse state, optionally plays the
transition-on sound, and links the menu's scene button nodes. When enableSounds
is false, the staggered button click sounds during transition are also silenced.
================
*/
void SingItGenericMenu::OnEnter(bool enableSounds)
{
    Menu::OnEnter(true);
    if (enableSounds)
    {
        Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent(kFrontEndSoundMenuTransitionOn);
        if (pEvent != NULL)
        {
            StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
        }
    }
    m_quickPlayPulse = 1.0f;
    m_pulseDirection = 1;
    m_transitioningBack = false;
    m_menuOnScreenFor = 0.0f;
    for (int num = 0; num < MAX_BUTTONS; num++)
    {
        m_buttonSoundTriggered[num] = !enableSounds;
    }
    LinkButtons();
}

/*
================
SingItGenericMenu::LinkButtons

Finds and hides the menu's highlight and selected scene nodes, then binds each
button menu item to its numbered scene node and computes its button extents
================
*/
void SingItGenericMenu::LinkButtons()
{
    std::string highlightName = m_name + "_HLButton";
    m_highlightButton = (glScene::Node *) glScene::CmpListFindByName(m_world->m_components, highlightName);
    ASSERT(89, m_highlightButton);
    std::string selectedName = m_name + "_SLButton";
    m_selectedButton = (glScene::Node *) glScene::CmpListFindByName(m_world->m_components, selectedName);
    ASSERT(95, m_selectedButton);
    m_highlightButton->m_visible = false;
    m_selectedButton->m_visible = false;
    for (int num = 0; num < GetNumItems(); num++)
    {
        glSceneButtonMenuItem *glScnMenuItem = dynamic_cast<glSceneButtonMenuItem *>(m_items[num]);
        if (glScnMenuItem != NULL)
        {
            glScene::Node *lNode = NULL;
            char butName[24];
            sprintf(butName, "_button%.2i", num + 1);
            std::string fullName = m_name + butName;
            lNode = (glScene::Node *) glScene::CmpListFindByName(m_world->m_components, fullName);
            ASSERT(115, lNode);
            if (lNode != NULL)
            {
                glScnMenuItem->CalculateButtonExtents(*lNode);
                glScnMenuItem->SetNode(lNode);
            }
        }
    }
}

/*
================
SingItGenericMenu::OnActive

Recalculates each button's hit extents once the menu is active, positions the
highlight on the current selection, and makes the highlight visible
================
*/
void SingItGenericMenu::OnActive()
{
    for (int num = 0; num < GetNumItems(); num++)
    {
        glSceneButtonMenuItem *glScnMenuItem = dynamic_cast<glSceneButtonMenuItem *>(m_items[num]);
        if (glScnMenuItem != NULL)
        {
            glScene::Node *lNode = glScnMenuItem->GetNode();
            ASSERT(139, lNode);
            if (lNode != NULL)
            {
                glScnMenuItem->CalculateButtonExtents(*lNode);
            }
        }
    }
    SetSelected(m_selected);
    m_highlightButton->m_visible = true;
}

/*
================
SingItGenericMenu::OnDeactive

Plays the transition-off sound and hides the highlight node. When advancing
forward rather than backing out, places and shows the selected-button node at
the highlight's position.
================
*/
void SingItGenericMenu::OnDeactive()
{
    Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent(kFrontEndSoundMenuTransitionOff);
    if (pEvent != NULL)
    {
        StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
    }
    m_highlightButton->m_visible = false;
    if (!m_transitioningBack)
    {
        int selectedButtonNum = GetSelectedItemNum();
        m_selectedButton->m_position.SetX(m_highlightButton->m_position.GetX());
        m_selectedButton->m_position.SetY(m_highlightButton->m_position.GetY());
        m_selectedButton->m_visible = true;
    }
}

/*
================
SingItGenericMenu::OnExit

Plays the back sound, clears the scene button node pointers, and runs the base
menu exit logic
================
*/
void SingItGenericMenu::OnExit()
{
    Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent(kFrontEndSoundBack);
    if (pEvent != NULL)
    {
        StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
    }
    m_highlightButton = NULL;
    m_selectedButton = NULL;
    Menu::OnExit();
}

/*
================
SingItGenericMenu::Update

Polls menu input while enabled and focused, oscillates the highlight pulse
between 0 and 1, and updates the highlight node's alpha. When unfocused, sets
the highlight node fully transparent.
================
*/
void SingItGenericMenu::Update(const float elapsed)
{
    if (m_bEnableControls && IsFocused())
    {
        UpdateControls(elapsed);
    }
    if (m_pulseDirection == 0)
    {
        m_quickPlayPulse += elapsed;
        if (m_quickPlayPulse >= 1.0f)
        {
            m_quickPlayPulse = 1.0f;
            m_pulseDirection = 1;
        }
    }
    else
    {
        m_quickPlayPulse -= elapsed;
        if (m_quickPlayPulse <= 0.0f)
        {
            m_quickPlayPulse = 0.0f;
            m_pulseDirection = 0;
        }
    }
    if (IsFocused())
    {
        unsigned int a = (unsigned int) (m_quickPlayPulse * 255.0f);
        unsigned int c = 0xFFFFFF00;
        c |= a;
        if (m_highlightButton != NULL)
        {
            m_highlightButton->m_color = c;
        }
    }
    else
    {
        // BUG: m_highlightButton isn't checked for NULL here, as it is in the focused branch above
        m_highlightButton->m_color = 0xFFFFFF00;
    }
}

/*
================
SingItGenericMenu::UpdateTransition

Advances the transition timer and plays a click sound for each menu button at
0.1-second intervals as it enters the screen
================
*/
void SingItGenericMenu::UpdateTransition(const float elapsed, int direction)
{
    m_menuOnScreenFor += elapsed;
    for (int num = 0; num < GetNumItems(); num++)
    {
        if (m_menuOnScreenFor > (float) num * 0.1f)
        {
            if (!m_buttonSoundTriggered[num])
            {
                m_buttonSoundTriggered[num] = true;
                Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent(kFrontEndSoundMenuTransitionClick);
                if (pEvent != NULL)
                {
                    StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
                }
            }
        }
    }
}

/*
================
SingItGenericMenu::MoveMenuItem

Steps the selection by kNumberToMove (-1 or 1), wrapping around the list and
skipping disabled items
================
*/
void SingItGenericMenu::MoveMenuItem(int kNumberToMove)
{
    ASSERT(276, zoeMath::Abs(kNumberToMove)<2);
    int selectedNum = GetSelectedItemNum();
    do
    {
        selectedNum += kNumberToMove;
        if (selectedNum < 0)
        {
            selectedNum = GetNumItems() - 1;
        }
        if (GetNumItems() - 1 < selectedNum)
        {
            selectedNum = 0;
        }
    } while (!m_items[selectedNum]->IsEnabled());
    SetSelected(m_items[selectedNum]);
}

/*
================
SingItGenericMenu::SetSelected

Selects the given button menu item, resets the highlight pulse to full opacity,
and moves the highlight node to that button's position
================
*/
void SingItGenericMenu::SetSelected(MenuItem *selectedItem)
{
    glSceneButtonMenuItem *newSelectedItem = dynamic_cast<glSceneButtonMenuItem *>(selectedItem);
    ASSERT(303, newSelectedItem);
    if (newSelectedItem != NULL && m_highlightButton != NULL)
    {
        m_selected = newSelectedItem;
        m_quickPlayPulse = 1.0f;
        m_pulseDirection = 1;
        m_highlightButton->m_position = newSelectedItem->GetNode()->m_position;
    }
}

/*
================
SingItGenericMenu::SetSelectedItemNum

Selects the menu item at index num and updates the highlight node to match
================
*/
void SingItGenericMenu::SetSelectedItemNum(int num)
{
    Menu::SetSelectedItemNum(num);
    SetSelected(m_items[GetSelectedItemNum()]);
}

/*
================
SingItGenericMenu::UpdateControls

Reads player 1's controller to navigate the menu with key repeat (after 0.5 s,
then every 0.05 s), playing the select sound on go (and on back when enabled)
and the navigate sound on movement
================
*/
void SingItGenericMenu::UpdateControls(const float elapsed)
{
    int dispW = zoeGlDisplayWidth();
    int dispH = zoeGlDisplayHeight();
    zoePad::Pad::ButtonId UpLeft_Btn = IsVerticalMenu() ? zoePad::Pad::kUp : zoePad::Pad::kLeft;
    zoePad::Pad::ButtonId DownRight_Btn = IsVerticalMenu() ? zoePad::Pad::kDown : zoePad::Pad::kRight;
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        bool handledInput = PointerCollisionCheck();
        if (!handledInput)
        {
            if (pad->IsPressed(zoePad::Pad::kGo, 0))
            {
                Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent(kFrontEndSoundMenuSelect);
                if (pEvent != NULL)
                {
                    StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
                }
            }
            else if (pad->IsPressed(zoePad::Pad::kBack, 0))
            {
                if (m_backSoundEnabled)
                {
                    Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent(kFrontEndSoundMenuSelect);
                    if (pEvent != NULL)
                    {
                        StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
                    }
                }
            }
            else if (pad->IsPressed(UpLeft_Btn, 0) || pad->GetWheelDelta() > 0)
            {
                Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent(kFrontEndSoundMenuNavigate);
                if (pEvent != NULL)
                {
                    StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
                }
                MoveMenuItem(-1);
            }
            else if (pad->IsHeld(UpLeft_Btn))
            {
                const float HoldFor = m_held_UpLeft_ButtonLoop ? 0.05f : 0.5f;
                if (m_held_UpLeft_ButtonFor > HoldFor)
                {
                    Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent(kFrontEndSoundMenuNavigate);
                    if (pEvent != NULL)
                    {
                        StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
                    }
                    m_held_UpLeft_ButtonLoop = true;
                    m_held_UpLeft_ButtonFor = 0.0f;
                    MoveMenuItem(-1);
                }
                else
                {
                    m_held_UpLeft_ButtonFor += elapsed;
                }
            }
            else if (pad->IsPressed(DownRight_Btn, 0) || pad->GetWheelDelta() < 0)
            {
                Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent(kFrontEndSoundMenuNavigate);
                if (pEvent != NULL)
                {
                    StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
                }
                MoveMenuItem(1);
            }
            else if (pad->IsHeld(DownRight_Btn))
            {
                const float HoldFor = m_held_DownRight_ButtonLoop ? 0.05f : 0.5f;
                if (m_held_DownRight_ButtonFor > HoldFor)
                {
                    Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent(kFrontEndSoundMenuNavigate);
                    if (pEvent != NULL)
                    {
                        StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
                    }
                    m_held_DownRight_ButtonLoop = true;
                    m_held_DownRight_ButtonFor = 0.0f;
                    MoveMenuItem(1);
                }
                else
                {
                    m_held_DownRight_ButtonFor += elapsed;
                }
            }
        }
        if (!pad->IsHeld(UpLeft_Btn))
        {
            m_held_UpLeft_ButtonLoop = false;
            m_held_UpLeft_ButtonFor = 0.0f;
        }
        if (!pad->IsHeld(DownRight_Btn))
        {
            m_held_DownRight_ButtonLoop = false;
            m_held_DownRight_ButtonFor = 0.0f;
        }
    }
}

/*
================
SingItGenericMenu::PointerCollisionCheck

Checks whether a pointer interacted with a menu item; always returns false here
================
*/
bool SingItGenericMenu::PointerCollisionCheck()
{
    bool handledInput = false;
    return handledInput;
}

/*
================
ScrollingGenericMenu::ScrollingGenericMenu

Creates a scrolling menu with up to 8 virtual entries, no visible items yet,
player 0 active, and no selection callback
================
*/
ScrollingGenericMenu::ScrollingGenericMenu(const std::string &name)
    : SingItGenericMenu(name), m_visCount(0), m_virtualButtonMax(8), m_activePlayer(0), m_selectionCB(NULL)
{
}

/*
================
ScrollingGenericMenu::MustFindByName

Finds a scene node by name in the menu's world, asserting that it exists, and
returns it
================
*/
glScene::Node *ScrollingGenericMenu::MustFindByName(std::string name)
{
    glScene::Node *rv = (glScene::Node *) glScene::CmpListFindByName(m_world->m_components, name);
    ASSERT(560, rv);
    return rv;
}

/*
================
ScrollingGenericMenu::OnEnter

Enters the menu, clears any previous virtual entries, resets the scroll offset,
enables the back sound, and refreshes the on-screen buttons
================
*/
void ScrollingGenericMenu::OnEnter(bool enableSounds)
{
    SingItGenericMenu::OnEnter(enableSounds);
    m_virtualButtonNames.clear();
    m_virtualScroll = 0;
    m_backSoundEnabled = true;
    BuildScreenButtonsFromVirtual();
}

/*
================
ScrollingGenericMenu::OnActive

Activates the base menu to refresh button extents and selection, then leaves
the highlight node hidden
================
*/
void ScrollingGenericMenu::OnActive()
{
    SingItGenericMenu::OnActive();
    m_highlightButton->m_visible = false;
}

/*
================
ScrollingGenericMenu::OnDeactive
================
*/
void ScrollingGenericMenu::OnDeactive()
{
    SingItGenericMenu::OnDeactive();
}

/*
================
ScrollingGenericMenu::MoveMenuItem

Moves the selection down or up within the four visible list slots, scrolling
the virtual list when stepping past the top or bottom visible entry
================
*/
void ScrollingGenericMenu::MoveMenuItem(int kNumberToMove)
{
    int hilit = GetSelectedItemNum();
    if (hilit < 4)
    {
        if (kNumberToMove == 1)
        {
            if (hilit < 3)
            {
                if (hilit < (int) m_virtualButtonNames.size() - 1)
                {
                    hilit++;
                }
            }
            else
            {
                ScrollAndRebuild(1);
            }
        }
        else if (hilit > 0)
        {
            hilit--;
        }
        else
        {
            ScrollAndRebuild(-1);
        }
        SetSelected(m_items[hilit]);
    }
}

/*
================
ScrollingGenericMenu::GetMenuItem

Returns the menu item at index which cast to a scene button item, asserting
that the cast succeeds
================
*/
glSceneButtonMenuItem *ScrollingGenericMenu::GetMenuItem(int which)
{
    glSceneButtonMenuItem *rv = dynamic_cast<glSceneButtonMenuItem *>(m_items[which]);
    ASSERT(643, rv);
    return rv;
}

/*
================
ScrollingGenericMenu::Update

Updates the base menu and highlights the scroll-up and scroll-down indicators
while player 1 holds up or down. When unfocused, hides the button highlight
and makes both scroll indicators transparent.
================
*/
void ScrollingGenericMenu::Update(const float elapsed)
{
    SingItGenericMenu::Update(elapsed);
    int hilit = GetSelectedItemNum();
    if (!IsFocused())
    {
        m_highlightButton->m_visible = false;
        m_scrollUpHL->m_color = 0xFFFFFF00;
        m_scrollDownHL->m_color = 0xFFFFFF00;
    }
    else
    {
        zoePad::Pad *pad = g_FE->GetController(0);
        if (pad != NULL)
        {
            if (pad->IsHeld(zoePad::Pad::kUp))
            {
                m_scrollUpHL->m_color = 0xFFFFFFFF;
            }
            else
            {
                m_scrollUpHL->m_color = 0xFFFFFF00;
            }
            if (pad->IsHeld(zoePad::Pad::kDown))
            {
                m_scrollDownHL->m_color = 0xFFFFFFFF;
            }
            else
            {
                m_scrollDownHL->m_color = 0xFFFFFF00;
            }
        }
        PointerCollisionCheck();
    }
}

enum
{
    SEL_P1 = 0,
    SEL_P2,
    SEL_UP,
    SEL_DOWN
};

/*
================
ScrollingGenericMenu::LinkButtons

Finds and binds the four visible list buttons, their text labels, the scroll
up and down buttons, the per-mode highlight nodes, and the scroll-arrow
highlights from the menu's scene world
================
*/
void ScrollingGenericMenu::LinkButtons()
{
    for (int i = 0; i < 4; i++)
    {
        char buffer[6];
        sprintf(buffer, "%d", i + 1);
        m_listButton[i] = (glScene::Sprite *) MustFindByName(m_name + "_Scroll_Button_" + std::string(buffer));
        m_textButton[i] = (glScene::Text *) MustFindByName(m_name + "_Scroll_Text_" + std::string(buffer));
        m_listButton[i]->m_visible = false;
        m_textButton[i]->m_text = "";
        GetMenuItem(i)->SetNode(m_listButton[i]);
        GetMenuItem(i)->SetTextNode(m_textButton[i]);
        GetMenuItem(i)->CalculateButtonExtents(*m_listButton[i]);
    }
    m_listButton[4] = (glScene::Sprite *) MustFindByName(m_name + "_Scroll_Down");
    GetMenuItem(4)->SetNode(m_listButton[4]);
    GetMenuItem(4)->CalculateButtonExtents(*m_listButton[4]);
    m_listButton[5] = (glScene::Sprite *) MustFindByName(m_name + "_Scroll_Up");
    GetMenuItem(5)->SetNode(m_listButton[5]);
    GetMenuItem(5)->CalculateButtonExtents(*m_listButton[5]);
    m_textButton[4] = NULL;
    std::string highlightName;
    highlightName = m_name + "_Scroll_HLButton_P1";
    m_hilitArray[SEL_P1] = dynamic_cast<glScene::Node *>(glScene::CmpListFindByName(m_world->m_components, highlightName));
    ASSERT(731, m_hilitArray[SEL_P1]);
    m_hilitArray[SEL_P1]->m_visible = false;
    highlightName = m_name + "_Scroll_HLButton_P2";
    m_hilitArray[SEL_P2] = dynamic_cast<glScene::Node *>(glScene::CmpListFindByName(m_world->m_components, highlightName));
    ASSERT(736, m_hilitArray[SEL_P2]);
    m_hilitArray[SEL_P2]->m_visible = false;
    highlightName = m_name + "_Scroll_HLButton_Up";
    m_hilitArray[SEL_UP] = dynamic_cast<glScene::Node *>(glScene::CmpListFindByName(m_world->m_components, highlightName));
    ASSERT(741, m_hilitArray[SEL_UP]);
    m_hilitArray[SEL_UP]->m_visible = false;
    highlightName = m_name + "_Scroll_HLButton_Dn";
    m_hilitArray[SEL_DOWN] = dynamic_cast<glScene::Node *>(glScene::CmpListFindByName(m_world->m_components, highlightName));
    ASSERT(746, m_hilitArray[SEL_DOWN]);
    m_hilitArray[SEL_DOWN]->m_visible = false;
    m_highlightButton = m_hilitArray[SEL_P1];
    highlightName = m_name + "_Scroll_UpHL";
    m_scrollUpHL = dynamic_cast<glScene::Node *>(glScene::CmpListFindByName(m_world->m_components, highlightName));
    ASSERT(754, m_scrollUpHL);
    highlightName = m_name + "_Scroll_DownHL";
    m_scrollDownHL = dynamic_cast<glScene::Node *>(glScene::CmpListFindByName(m_world->m_components, highlightName));
    ASSERT(758, m_scrollDownHL);
    m_selectedButton = NULL;
    m_highlightButton->m_position = m_listButton[0]->m_position;
    m_highlightButton->m_visible = false;
}

/*
================
ScrollingGenericMenu::DoButtonAction

Invokes the selection callback for the highlighted list slot, or scrolls the
list down or up when one of the two scroll buttons is selected
================
*/
void ScrollingGenericMenu::DoButtonAction()
{
    int hilit = GetSelectedItemNum();
    if (hilit < 4)
    {
        ASSERT(784, m_selectionCB);
        m_selectionCB(m_context, hilit);
    }
    else if (hilit == 4)
    {
        ScrollAndRebuild(1);
    }
    else
    {
        ScrollAndRebuild(-1);
    }
}

/*
================
ScrollingGenericMenu::AddEntry

Appends a new virtual list entry if the menu has not reached its maximum
capacity, then scrolls down by one and rebuilds the visible buttons. The
before parameter is unused.
================
*/
void ScrollingGenericMenu::AddEntry(std::string text, int before)
{
    if ((int) m_virtualButtonNames.size() >= m_virtualButtonMax)
    {
        return;
    }
    m_virtualButtonNames.push_back(text);
    ScrollAndRebuild(1);
}

/*
================
ScrollingGenericMenu::RemoveEntry

Removes a virtual list entry by virtual index (when byVirtualEntry is true) or
by visible slot index, adjusts the selection if it now falls past the end, and
rebuilds the visible buttons
================
*/
void ScrollingGenericMenu::RemoveEntry(int which, bool byVirtualEntry)
{
    if (m_virtualButtonNames.size() == 0)
    {
        return;
    }
    int vb = which;
    if (!byVirtualEntry)
    {
        vb += m_virtualScroll;
    }
    ASSERT(825, vb >=0 && vb < (int)m_virtualButtonNames.size());
    m_virtualButtonNames.erase(m_virtualButtonNames.begin() + vb);
    int hilit = GetSelectedItemNum();
    if (hilit != 0 && hilit >= (int) m_virtualButtonNames.size())
    {
        hilit--;
        SetSelectedItemNum(hilit);
    }
    int lastVis = zoeMath::Min<int>(3, m_virtualButtonNames.size() - 1);
    lastVis = zoeMath::Max<int>(0, lastVis);
    ScrollAndRebuild(0);
}

/*
================
ScrollingGenericMenu::ScrollAndRebuild

Adjusts the virtual scroll offset by toMove, clamps it to the valid scroll
range, and refreshes the on-screen buttons
================
*/
void ScrollingGenericMenu::ScrollAndRebuild(int toMove)
{
    m_visCount = zoeMath::Min<int>(6, m_virtualButtonNames.size());
    m_virtualScroll += toMove;
    m_virtualScroll = zoeMath::Min<int>(m_virtualScroll, m_virtualButtonNames.size() - 4);
    m_virtualScroll = zoeMath::Max<int>(m_virtualScroll, 0);
    BuildScreenButtonsFromVirtual();
}

/*
================
ScrollingGenericMenu::BuildScreenButtonsFromVirtual

Populates the four visible list buttons and text labels from the virtual entry
list starting at m_virtualScroll, hiding and disabling any unused slots, and
enables the scroll buttons only when there are more than four entries
================
*/
void ScrollingGenericMenu::BuildScreenButtonsFromVirtual()
{
    for (int i = 0; i < 4; i++)
    {
        int vb = i + m_virtualScroll;
        if (vb < (int) m_virtualButtonNames.size())
        {
            m_listButton[i]->m_visible = true;
            m_textButton[i]->m_text = m_virtualButtonNames[vb];
            GetMenuItem(i)->SetEnabled(true);
        }
        else
        {
            m_listButton[i]->m_visible = false;
            m_textButton[i]->m_text = "";
            GetMenuItem(i)->SetEnabled(false);
        }
    }
    bool canScroll = m_virtualButtonNames.size() >= 5;
    GetMenuItem(4)->SetEnabled(canScroll);
    GetMenuItem(5)->SetEnabled(canScroll);
}

/*
================
ScrollingGenericMenu::PopulateChoices

Replaces the virtual entry list with choices, resets the scroll offset and
selection to the first item, and rebuilds the on-screen buttons
================
*/
void ScrollingGenericMenu::PopulateChoices(const std::vector<std::string> &choices)
{
    m_virtualButtonNames = choices;
    m_visCount = zoeMath::Min<int>(4, m_virtualButtonNames.size());
    m_virtualScroll = 0;
    SetSelectedItemNum(0);
    BuildScreenButtonsFromVirtual();
}

/*
================
ScrollingGenericMenu::SetFocusedEntry

Scrolls the list so the given virtual entry is visible, selects its on-screen
slot, and refreshes the displayed buttons
================
*/
void ScrollingGenericMenu::SetFocusedEntry(int virtualButton)
{
    ASSERT(908, virtualButton < (int)m_virtualButtonNames.size() && virtualButton >=0);
    if (virtualButton < 4)
    {
        m_virtualScroll = 0;
        SetSelectedItemNum(virtualButton);
    }
    else
    {
        m_virtualScroll = virtualButton - 3;
        SetSelectedItemNum(3);
    }
    BuildScreenButtonsFromVirtual();
}

enum
{
    TOTAL_BUTTON_NUM = 6
};

/*
================
ScrollingGenericMenu::SetSelected

Selects item, switches the active highlight node to match the scroll-down
button, scroll-up button, or active player's list slot, and moves that
highlight onto the selected button
================
*/
void ScrollingGenericMenu::SetSelected(MenuItem *item)
{
    if (m_highlightButton == NULL)
    {
        return;
    }
    m_highlightButton->m_visible = false;
    SingItGenericMenu::SetSelected(item);
    int activeNum = GetSelectedItemNum();
    ASSERT(939, activeNum>=0 && activeNum < TOTAL_BUTTON_NUM);
    ASSERT(940, m_activePlayer>=0 && m_activePlayer < 2);
    if (activeNum == 4)
    {
        m_highlightButton = m_hilitArray[SEL_DOWN];
    }
    else if (activeNum == 5)
    {
        m_highlightButton = m_hilitArray[SEL_UP];
    }
    else
    {
        m_highlightButton = m_hilitArray[m_activePlayer];
    }
    m_highlightButton->m_visible = true;
    SingItGenericMenu::SetSelected(item);
}
}
