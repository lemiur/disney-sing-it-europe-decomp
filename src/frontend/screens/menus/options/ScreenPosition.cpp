// ScreenPosition.cpp -- options screen that lets the player adjust the display offset

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
static const int MAX_SCREEN_MOVE = 50;
}

namespace Frontend
{
/*
================
ScreenPositionScreen::ScreenPositionScreen

Sets the screen name and points the scene helper at the screen-position script with zero transition times
================
*/
ScreenPositionScreen::ScreenPositionScreen(const std::string &name)
{
    m_name = name;
    m_transitionOnTime = 0.0f;
    m_transitionOffTime = 0.0f;
    m_worldHelper.m_scriptName = "scripts/scrnpos.lua";
}

/*
================
ScreenPositionScreen::~ScreenPositionScreen
================
*/
ScreenPositionScreen::~ScreenPositionScreen()
{
}

/*
================
ScreenPositionScreen::UpdateInput

Moves each axis up to 50 units either way. A successful step lights its arrow and plays a sound.
Go saves the offsets and Back restores the saved offsets before returning.
================
*/
void ScreenPositionScreen::UpdateInput()
{
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        for (int num = 0; num < NUM_ARROW_DIRECTIONS; num++)
        {
            m_moveArrowSelection[num]->m_visible = false;
        }
        if (pad->IsPressed(zoePad::Pad::kGo, 0))
        {
            Profile_Space::getProfile()->SetScreenPositions(m_screen_x, m_screen_y);
            AutoSave::Save();
            TransitionBack();
            PlaySound(kFrontEndSoundMenuSelect);
        }
        else if (pad->IsPressed(zoePad::Pad::kBack, 0))
        {
            Profile_Space::getProfile()->GetScreenPositions(m_screen_x, m_screen_y);
            zoeGlDisplayOffset(m_screen_x, m_screen_y);
            TransitionBack();
            PlaySound(kFrontEndSoundNo_Select);
        }
        else
        {
            if (pad->IsPressed(zoePad::Pad::kUp, 0) || pad->IsHeld(zoePad::Pad::kUp))
            {
                m_screen_y--;
                if (m_screen_y < -MAX_SCREEN_MOVE)
                {
                    m_screen_y = -MAX_SCREEN_MOVE;
                }
                else
                {
                    m_moveArrowSelection[2]->m_visible = true;
                    zoeGlDisplayOffset(m_screen_x, m_screen_y);
                    PlaySound(kFrontEndSoundMenuNavigate);
                }
            }
            else if (pad->IsPressed(zoePad::Pad::kDown, 0) || pad->IsHeld(zoePad::Pad::kDown))
            {
                m_screen_y++;
                if (m_screen_y > MAX_SCREEN_MOVE)
                {
                    m_screen_y = MAX_SCREEN_MOVE;
                }
                else
                {
                    m_moveArrowSelection[3]->m_visible = true;
                    zoeGlDisplayOffset(m_screen_x, m_screen_y);
                    PlaySound(kFrontEndSoundMenuNavigate);
                }
            }
            if (pad->IsPressed(zoePad::Pad::kLeft, 0) || pad->IsHeld(zoePad::Pad::kLeft))
            {
                m_screen_x--;
                if (m_screen_x < -MAX_SCREEN_MOVE)
                {
                    m_screen_x = -MAX_SCREEN_MOVE;
                }
                else
                {
                    m_moveArrowSelection[0]->m_visible = true;
                    zoeGlDisplayOffset(m_screen_x, m_screen_y);
                    PlaySound(kFrontEndSoundMenuNavigate);
                }
            }
            else if (pad->IsPressed(zoePad::Pad::kRight, 0) || pad->IsHeld(zoePad::Pad::kRight))
            {
                m_screen_x++;
                if (m_screen_x > MAX_SCREEN_MOVE)
                {
                    m_screen_x = MAX_SCREEN_MOVE;
                }
                else
                {
                    m_moveArrowSelection[1]->m_visible = true;
                    zoeGlDisplayOffset(m_screen_x, m_screen_y);
                    PlaySound(kFrontEndSoundMenuNavigate);
                }
            }
        }
    }
}

/*
================
ScreenPositionScreen::UpdateActive
================
*/
void ScreenPositionScreen::UpdateActive(const float elapsed)
{
    Screen::UpdateActive(elapsed);
}

/*
================
ScreenPositionScreen::Draw
================
*/
void ScreenPositionScreen::Draw()
{
    Screen::Draw();
}

/*
================
ScreenPositionScreen::OnEnter

Looks up the four highlighted direction-arrow groups in the scene and loads the player's current screen offset from the profile
================
*/
void ScreenPositionScreen::OnEnter()
{
    Screen::OnEnter();
    char buf[256];
    for (int num = 0; num < NUM_ARROW_DIRECTIONS; num++)
    {
        sprintf(buf, "screen_pos_arrow%d_selected", num + 1);
        m_moveArrowSelection[num] = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, buf);
    }
    Profile_Space::getProfile()->GetScreenPositions(m_screen_x, m_screen_y);
}

/*
================
ScreenPositionScreen::OnExit
================
*/
void ScreenPositionScreen::OnExit()
{
    Screen::OnExit();
}

/*
================
ScreenPositionScreen::OnActive
================
*/
void ScreenPositionScreen::OnActive()
{
    Screen::OnActive();
}

/*
================
ScreenPositionScreen::OnDeactive
================
*/
void ScreenPositionScreen::OnDeactive()
{
    Screen::OnDeactive();
}

/*
================
ScreenPositionScreen::UnloadAssets
================
*/
void ScreenPositionScreen::UnloadAssets()
{
}

/*
================
ScreenPositionScreen::LoadAssets
================
*/
void ScreenPositionScreen::LoadAssets()
{
}

/*
================
ScreenPositionScreen::PlaySound

Plays the front-end sound event identified by kSoundIn if one is registered
================
*/
void ScreenPositionScreen::PlaySound(int kSoundIn)
{
    Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent((FrontEndSounds) kSoundIn);
    if (pEvent != NULL)
    {
        StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
    }
}
}
