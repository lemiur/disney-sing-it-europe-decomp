// BarrelSelect.cpp -- barrel selector screen for choosing which song's high score table to view

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
/*
================
BarrelSelectScreen::BarrelSelectScreen

Sets up the barrel select screen with its transition times, scene script, and initial scroll state
================
*/
BarrelSelectScreen::BarrelSelectScreen(const std::string &name)
{
    m_name = name;
    m_transitionOnTime = 0.3f;
    m_transitionOffTime = 0.3f;
    m_held_Up_ButtonLoop = false;
    m_held_Down_ButtonLoop = false;
    m_held_Up_ButtonFor = 0.0f;
    m_held_Down_ButtonFor = 0.0f;
    m_worldHelper.m_scriptName = "scripts/bselect.lua";
    Clear();
}

/*
================
BarrelSelectScreen::Clear

Resets the selected score table index to the start of the barrel
================
*/
void BarrelSelectScreen::Clear()
{
    m_currentPosition = 0;
}

/*
================
BarrelSelectScreen::~BarrelSelectScreen
================
*/
BarrelSelectScreen::~BarrelSelectScreen()
{
}

/*
================
BarrelSelectScreen::UpdateInput

Reads controller input to scroll the song barrel, open the chosen high score table, or return to the previous screen.
Holding up or down repeats the scroll after an initial delay and highlights the corresponding arrow sprite.
================
*/
void BarrelSelectScreen::UpdateInput()
{
    bool lMoveDown = false;
    bool lMoveUp = false;
    float elapsed = GetPrevFrameTime();
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        if (!m_worldHelper.IsRunningScript("DownbtnPress"))
        {
            if (m_MoveDownSprite != NULL && IsInsideHighlight(m_MoveDownSprite))
            {
                m_MoveDownSprite->m_color = 0xFFFFFFFF;
            }
            else
            {
                // BUG: dereferences m_MoveDownSprite even when the NULL check above fails; meant to guard the whole if/else
                m_MoveDownSprite->m_color = 0xFFFFFF00;
            }
        }
        if (!m_worldHelper.IsRunningScript("UpbtnPress"))
        {
            if (m_MoveUpSprite != NULL && IsInsideHighlight(m_MoveUpSprite))
            {
                m_MoveUpSprite->m_color = 0xFFFFFFFF;
            }
            else
            {
                // BUG: dereferences m_MoveUpSprite even when the NULL check above fails; meant to guard the whole if/else
                m_MoveUpSprite->m_color = 0xFFFFFF00;
            }
        }
        if (pad->IsPressed(zoePad::Pad::kGo, 0))
        {
            if (IsInsideHighlight(m_MoveUpSprite))
            {
                lMoveUp = true;
            }
            else if (IsInsideHighlight(m_MoveDownSprite))
            {
                lMoveDown = true;
            }
            else
            {
                TransitionTo("HighScores");
                PlaySound(kFrontEndSoundMenuSelect);
            }
        }
        else if (pad->IsPressed(zoePad::Pad::kBack, 0))
        {
            PlaySound(kFrontEndSoundBack);
            TransitionBack();
        }
        if (pad->IsPressed(zoePad::Pad::kUp, 0) || lMoveUp)
        {
            m_MoveUpSprite->m_color = 0xFFFFFFFF;
            m_currentPosition--;
            PlaySound(kFrontEndSound_DRAW_NAVIGATE);
        }
        if (pad->IsPressed(zoePad::Pad::kDown, 0) || lMoveDown)
        {
            m_MoveDownSprite->m_color = 0xFFFFFFFF;
            m_currentPosition++;
            PlaySound(kFrontEndSound_DRAW_NAVIGATE);
        }
        if (pad->IsHeld(zoePad::Pad::kUp) || lMoveUp)
        {
            const float HoldFor = m_held_Up_ButtonLoop ? 0.05f : 0.5f;
            m_MoveUpSprite->m_color = 0xFFFFFFFF;
            if (m_held_Up_ButtonFor > HoldFor)
            {
                m_held_Up_ButtonLoop = true;
                m_held_Up_ButtonFor = 0.0f;
                m_currentPosition--;
                PlaySound(kFrontEndSound_DRAW_NAVIGATE);
            }
            else
            {
                m_held_Up_ButtonFor += elapsed;
            }
        }
        else
        {
            m_MoveUpSprite->m_color = 0xFFFFFF00;
            // BUG: m_held_Up_ButtonFor is not cleared here, so time from an earlier press shortens the delay of the next one
            m_held_Up_ButtonLoop = false;
        }
        if (pad->IsHeld(zoePad::Pad::kDown) || lMoveDown)
        {
            const float HoldFor = m_held_Down_ButtonLoop ? 0.05f : 0.5f;
            m_MoveDownSprite->m_color = 0xFFFFFFFF;
            if (m_held_Down_ButtonFor > HoldFor)
            {
                m_held_Down_ButtonLoop = true;
                m_held_Down_ButtonFor = 0.0f;
                m_currentPosition++;
                PlaySound(kFrontEndSound_DRAW_NAVIGATE);
            }
            else
            {
                m_held_Down_ButtonFor += elapsed;
            }
        }
        else
        {
            m_MoveDownSprite->m_color = 0xFFFFFF00;
            // BUG: m_held_Down_ButtonFor is not cleared here, so time from an earlier press shortens the delay of the next one
            m_held_Down_ButtonLoop = false;
        }
        SortRollover(m_currentPosition);
        Profile_Space::getProfile()->SetActiveScoreTable(m_currentPosition);
        if (m_MoveUpSprite != NULL)
        {
            ProcessHighlight(m_MoveUpSprite);
        }
        if (m_MoveDownSprite != NULL)
        {
            ProcessHighlight(m_MoveDownSprite);
        }
        ProcessRumble(pad);
    }
}

/*
================
BarrelSelectScreen::UpdateActive
================
*/
void BarrelSelectScreen::UpdateActive(const float elapsed)
{
    Screen::UpdateActive(elapsed);
}

/*
================
BarrelSelectScreen::ProcessHighlight

Does nothing
================
*/
void BarrelSelectScreen::ProcessHighlight(glScene::Sprite *sprite)
{
}

/*
================
BarrelSelectScreen::IsInsideHighlight

Always returns false
================
*/
bool BarrelSelectScreen::IsInsideHighlight(glScene::Sprite *sprite)
{
    return false;
}

/*
================
BarrelSelectScreen::ProcessRumble

Does nothing
================
*/
void BarrelSelectScreen::ProcessRumble(zoePad::Pad *pad)
{
}

/*
================
BarrelSelectScreen::Draw

Walks from two tables before the selection to three after it, excluding the end. Table zero shows the combined label and song tables show artist and title.
================
*/
void BarrelSelectScreen::Draw()
{
    Screen::Draw();
    int l_TableCount = Profile_Space::getProfile()->GetScoreTableCount();
    int startPos = 0;
    int endPos = 0;
    startPos = m_currentPosition - 2;
    SortRollover(startPos);
    endPos = m_currentPosition + 3;
    SortRollover(endPos);
    char nodeName[256];
    glScene::NodeGroup *lNode;
    glScene::Text *lTextNode;
    int screenElementPosition = 0;
    unsigned int posThing = startPos;
    while (posThing != endPos)
    {
        if (posThing < l_TableCount)
        {
            sprintf(nodeName, "textPosition%.2d", screenElementPosition + 1);
            lNode = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, nodeName);
            ASSERT(323, lNode);
            if (lNode != NULL)
            {
                lTextNode = (glScene::Text *) lNode;
                if (lTextNode != NULL)
                {
                    if (posThing != 0)
                    {
                        Data::Song *song = g_contentPack->m_songs[posThing - 1];
                        if (song != NULL)
                        {
                            lTextNode->m_text = song->GetArtist()->GetName() + " - ";
                            lTextNode->m_text += song->GetName();
                        }
                    }
                    else
                    {
                        lTextNode->m_text = Language::GetString(Language::GetStringId("SCORE_CombinedHighScores"));
                    }
                }
            }
        }
        posThing++;
        if (posThing >= l_TableCount)
        {
            posThing = 0;
        }
        screenElementPosition++;
    }
}

/*
================
BarrelSelectScreen::SortRollover

Adds or subtracts one table count when the index passes an end
================
*/
void BarrelSelectScreen::SortRollover(int &pInput)
{
    int l_TableCount = Profile_Space::getProfile()->GetScoreTableCount();
    if (pInput < 0)
    {
        pInput += l_TableCount;
    }
    if (pInput > l_TableCount - 1)
    {
        pInput -= l_TableCount;
    }
}

/*
================
BarrelSelectScreen::OnEnter

Configures HighScores to start at column three with table switching enabled and a return to this screen. Finds the two scroll arrows.
================
*/
void BarrelSelectScreen::OnEnter()
{
    Screen::OnEnter();
    m_insideThisFrame = false;
    m_rumble_in = 4;
    m_selected = NULL;
    HighScores *highScores = (HighScores *) g_FE->GetScreenManager()->GetScreen("HighScores");
    highScores->SetTransitionToBarrelSelect();
    highScores->SetTableMode(3, 1);
    m_MoveUpSprite = (glScene::Sprite *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "scoreTable_HzBarT_S");
    ASSERT(391, m_MoveUpSprite);
    m_MoveDownSprite = (glScene::Sprite *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "scoreTable_HzBarB_S");
    ASSERT(396, m_MoveDownSprite);
}

/*
================
BarrelSelectScreen::OnExit
================
*/
void BarrelSelectScreen::OnExit()
{
    Screen::OnExit();
}

/*
================
BarrelSelectScreen::OnActive
================
*/
void BarrelSelectScreen::OnActive()
{
    Screen::OnActive();
}

/*
================
BarrelSelectScreen::OnDeactive
================
*/
void BarrelSelectScreen::OnDeactive()
{
    Screen::OnDeactive();
}

/*
================
BarrelSelectScreen::UnloadAssets
================
*/
void BarrelSelectScreen::UnloadAssets()
{
}

/*
================
BarrelSelectScreen::LoadAssets
================
*/
void BarrelSelectScreen::LoadAssets()
{
}

/*
================
BarrelSelectScreen::PlaySound

Plays the front-end sound effect for kEventId if it is available
================
*/
void BarrelSelectScreen::PlaySound(int kEventId)
{
    Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent((FrontEndSounds) kEventId);
    if (pEvent != NULL)
    {
        StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
    }
}
}
