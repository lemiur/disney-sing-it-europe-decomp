// Menu.cpp -- a list of menu items with selection, looping and controller navigation

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
/*
================
Menu::Menu

Creates a vertical, looping menu with controls enabled and no item selected
================
*/
Menu::Menu(const std::string &name)
    : m_name(name),
      m_selected(NULL),
      m_loop(true),
      m_bEnableControls(true),
      m_verticalMenu(true),
      m_held_UpLeft_ButtonFor(0.0f),
      m_held_UpLeft_ButtonLoop(false),
      m_held_DownRight_ButtonFor(0.0f),
      m_held_DownRight_ButtonLoop(false)
{
}

/*
================
Menu::~Menu

Deletes every item that was added to the menu
================
*/
Menu::~Menu()
{
    RemoveAllItems();
}

/*
================
Menu::OnEnter

Resets the button-hold timers and repeat flags when the menu is entered. The enableSounds flag is unused in the base class.
================
*/
void Menu::OnEnter(bool enableSounds)
{
    m_held_UpLeft_ButtonFor = 0.0f;
    m_held_UpLeft_ButtonLoop = false;
    m_held_DownRight_ButtonFor = 0.0f;
    m_held_DownRight_ButtonLoop = false;
}

/*
================
Menu::OnExit

Empty base hook called when leaving the menu
================
*/
void Menu::OnExit()
{
}

/*
================
Menu::AddItem

Appends an item to the menu, which takes ownership of it
================
*/
void Menu::AddItem(MenuItem *item)
{
    m_items.push_back(item);
}

/*
================
Menu::RemoveItem

Unimplemented; does nothing
================
*/
void Menu::RemoveItem(const MenuItem *item)
{
}

/*
================
Menu::RemoveAllItems

Deletes every item in the menu and empties the item list
================
*/
void Menu::RemoveAllItems()
{
    for (int num = 0; num < GetNumItems(); num++)
    {
        delete m_items[num];
        m_items[num] = NULL;
    }
    m_items.clear();
}

/*
================
Menu::IsEmpty

Returns whether the menu has at least one item; the condition is inverted
================
*/
bool Menu::IsEmpty() const
{
    // BUG: returns true when the menu is non-empty; should be GetNumItems() == 0
    bool empty = GetNumItems() >= 1;
    return empty;
}

/*
================
Menu::GetNumItems
================
*/
int Menu::GetNumItems() const
{
    return m_items.size();
}

/*
================
Menu::SetSelectedItemNum

Selects the item at num and focuses it, then attempts to defocus the other items
================
*/
void Menu::SetSelectedItemNum(int num)
{
    ASSERT(125, num < GetNumItems ());
    m_selected = m_items[num];
    m_selected->Focus();
    for (int num = 0; num < GetNumItems(); num++)
    {
        if (m_items[num] != m_selected)
        {
            // BUG: calls Defocus() on m_selected instead of m_items[num], so other items stay focused and
            // m_selected is defocused whenever the menu has more than one item
            m_selected->Defocus();
        }
    }
}

/*
================
Menu::GetSelectedItemNum

Returns the index of the currently selected item, or asserts and returns 0 if none matches
================
*/
int Menu::GetSelectedItemNum() const
{
    for (int num = 0; num < GetNumItems(); num++)
    {
        if (m_items[num] == m_selected)
        {
            return num;
        }
    }
    ASSERT(155, false);
    return 0;
}

/*
================
Menu::GetMenuItem

Returns the menu item at index, asserting that index is within range
================
*/
MenuItem *Menu::GetMenuItem(int index) const
{
    ASSERT(165, index < GetNumItems ());
    return m_items[index];
}

/*
================
Menu::MoveToNextItem

Advances the selection to the next enabled item, wrapping to the start if looping or clamping at the end
================
*/
void Menu::MoveToNextItem()
{
    int selectedNum = GetSelectedItemNum();
    do
    {
        selectedNum++;
        if (GetNumItems() - 1 < selectedNum)
        {
            if (m_loop)
            {
                selectedNum = 0;
            }
            else
            {
                selectedNum = GetNumItems() - 1;
            }
        }
    } while (!m_items[selectedNum]->IsEnabled());
    m_selected = m_items[selectedNum];
}

/*
================
Menu::MoveToPrevItem

Moves the selection to the previous enabled item, wrapping to the end if looping or clamping at the start
================
*/
void Menu::MoveToPrevItem()
{
    int selectedNum = GetSelectedItemNum();
    do
    {
        selectedNum--;
        if (selectedNum < 0)
        {
            if (m_loop)
            {
                selectedNum = GetNumItems() - 1;
            }
            else
            {
                selectedNum = 0;
            }
        }
    } while (!m_items[selectedNum]->IsEnabled());
    m_selected = m_items[selectedNum];
}

/*
================
Menu::IsMoving

Returns true while a navigation button is being held in its auto-repeat loop
================
*/
bool Menu::IsMoving() const
{
    bool moving = m_held_UpLeft_ButtonLoop || m_held_DownRight_ButtonLoop;
    return moving;
}

/*
================
Menu::Update

Updates controller navigation when menu controls are enabled
================
*/
void Menu::Update(const float elapsed)
{
    if (m_bEnableControls)
    {
        UpdateControls(elapsed);
    }
}

/*
================
Menu::UpdateControls

Polls controller 0 to move the selection with up/down (vertical) or left/right (horizontal). Holding a direction
repeats after 0.5 seconds every 0.05 seconds.
================
*/
void Menu::UpdateControls(const float elapsed)
{
    zoePad::Pad::ButtonId UpLeft_Btn = IsVerticalMenu() ? zoePad::Pad::kUp : zoePad::Pad::kLeft;
    zoePad::Pad::ButtonId DownRight_Btn = IsVerticalMenu() ? zoePad::Pad::kDown : zoePad::Pad::kRight;
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        if (pad->IsPressed(UpLeft_Btn, 0))
        {
            MoveToPrevItem();
        }
        else if (pad->IsHeld(UpLeft_Btn))
        {
            const float HoldFor = m_held_UpLeft_ButtonLoop ? 0.05f : 0.5f;
            if (m_held_UpLeft_ButtonFor > HoldFor)
            {
                m_held_UpLeft_ButtonLoop = true;
                m_held_UpLeft_ButtonFor = 0.0f;
                MoveToPrevItem();
            }
            else
            {
                m_held_UpLeft_ButtonFor += elapsed;
            }
        }
        else if (pad->IsPressed(DownRight_Btn, 0))
        {
            MoveToNextItem();
        }
        else if (pad->IsHeld(DownRight_Btn))
        {
            const float HoldFor = m_held_DownRight_ButtonLoop ? 0.05f : 0.5f;
            if (m_held_DownRight_ButtonFor > HoldFor)
            {
                m_held_DownRight_ButtonLoop = true;
                m_held_DownRight_ButtonFor = 0.0f;
                MoveToNextItem();
            }
            // BUG: missing else branch to add elapsed to m_held_DownRight_ButtonFor, so holding down/right never repeats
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
}
