// ButtonMenuItem.cpp -- a menu button with a normal texture, focus animations and pointer hit-testing

#include "game.h"

namespace Frontend
{
/*
================
ButtonMenuItem::ButtonMenuItem

Creates a button in its normal state with an idle texture and focus animations.
The button takes ownership of the animations and frees them on destruction.
================
*/
ButtonMenuItem::ButtonMenuItem(unsigned int *tex, AnimationInstance *preSelectAnim, AnimationInstance *selectedAnim, AnimationInstance *postSelectAnim)
    : m_normalTexture(tex), m_preSelectAnim(preSelectAnim), m_selectedAnim(selectedAnim), m_postSelectAnim(postSelectAnim), m_focusLastFrame(false)
{
    m_state = Button_Normal;
}

/*
================
ButtonMenuItem::~ButtonMenuItem

Deletes the button's focus animations
================
*/
ButtonMenuItem::~ButtonMenuItem()
{
    if (m_preSelectAnim != NULL)
    {
        delete m_preSelectAnim;
        m_preSelectAnim = NULL;
    }
    if (m_selectedAnim != NULL)
    {
        delete m_selectedAnim;
        m_selectedAnim = NULL;
    }
    if (m_postSelectAnim != NULL)
    {
        delete m_postSelectAnim;
        m_postSelectAnim = NULL;
    }
}

/*
================
ButtonMenuItem::Update

Advances the active focus animation and transitions the button between normal, pre-select, selected and post-select states
================
*/
void ButtonMenuItem::Update(const float elapsed)
{
    if (m_state == Button_Over_Preselect)
    {
        m_preSelectAnim->Update();
        float timeLeft = m_preSelectAnim->GetDuration() - m_preSelectAnim->GetCurrentTimeAnim();
        bool finished = timeLeft <= 0.0f;
        if (finished)
        {
            m_state = Button_Over_Selected;
        }
    }
    else if (m_state == Button_Over_Selected)
    {
        m_selectedAnim->Update();
    }
    else if (m_state == Button_Over_Postselect)
    {
        m_postSelectAnim->Update();
        // BUG: reads m_preSelectAnim instead of m_postSelectAnim, so post-select finishes immediately or never leaves this state
        float timeLeft = m_postSelectAnim->GetDuration() - m_preSelectAnim->GetCurrentTimeAnim();
        bool finished = timeLeft <= 0.0f;
        if (finished)
        {
            m_state = Button_Normal;
        }
    }
    if (m_focusLastFrame && !HasFocus())
    {
        m_state = Button_Over_Postselect;
    }
    if (!m_focusLastFrame && HasFocus())
    {
        m_state = Button_Over_Preselect;
    }
    m_focusLastFrame = HasFocus();
}

/*
================
ButtonMenuItem::Render

Draws the button scaled about its centre using the idle texture or the current frame of the active focus animation
================
*/
void ButtonMenuItem::Render() const
{
    float w = m_width * m_scale_x;
    float h = m_height * m_scale_y;
    float offset_w = (w - m_width) / 2.0f;
    float offset_h = (h - m_height) / 2.0f;
    float x = m_pos_x - offset_w;
    float y = m_pos_y - offset_h;
    FrameInfo info;
    if (m_state == Button_Normal)
    {
        zoeGlSetTexture(*m_normalTexture);
    }
    else if (m_state == Button_Over_Preselect)
    {
        m_preSelectAnim->GetFrame(info);
        zoeGlSetTexture(info.tex);
    }
    else if (m_state == Button_Over_Selected)
    {
        m_selectedAnim->GetFrame(info);
        zoeGlSetTexture(info.tex);
    }
    else if (m_state == Button_Over_Postselect)
    {
        m_postSelectAnim->GetFrame(info);
        zoeGlSetTexture(info.tex);
    }
    zoeGlDrawNonRotatableSpriteTL(x, y, 0.0f, w, h);
}

/*
================
ButtonMenuItem::IsPointerOver

Tests whether the pointer at (X, Y) lies inside the button's scaled bounds.
Focuses the button and returns true if it does; otherwise defocuses it and returns false.
================
*/
bool ButtonMenuItem::IsPointerOver(float X, float Y)
{
    float w = m_width * m_scale_x;
    float h = m_height * m_scale_y;
    float offset_w = (w - m_width) / 2.0f;
    float offset_h = (h - m_height) / 2.0f;
    float x = m_pos_x - offset_w;
    float y = m_pos_y - offset_h;
    if (X > x && x + w > X && Y > y && y + h > Y)
    {
        Focus();
        return true;
    }
    else
    {
        Defocus();
        return false;
    }
}
}
