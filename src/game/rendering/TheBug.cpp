// TheBug.cpp -- on-screen song title graphic that scales in, displays the song text, and scales out

#include "game.h"
#include "zoeMath.h"

namespace SongRenderer
{
/*
================
TheBug::TheBug
================
*/
TheBug::TheBug()
{
}

/*
================
TheBug::~TheBug
================
*/
TheBug::~TheBug()
{
    Clean();
}

/*
================
TheBug::Init

Reuses the overlay texture if loaded, stores the song text and starts the move-in phase
================
*/
void TheBug::Init(const std::string &songText)
{
    GameSkin *gameSkin = Frontend::g_FE->GetGameSkin();
    if (gameSkin == NULL)
    {
        ASSERT(26, gameSkin);
        return;
    }
    const GameSkin::TheBugComponents theBug(gameSkin->GetTheBugComponents());
    if (m_theBugTex == 0)
    {
        m_theBugTex = LoadTexture(theBug.m_theBugTex.c_str());
    }
    m_bugState = kMoveIn;
    m_moveInTime = theBug.m_inTime;
    m_idleTime = theBug.m_idleTime;
    m_moveOutTime = theBug.m_outTime;
    m_songText = songText;
    m_timer = 0.0f;
    m_alpha = 0.0f;
    m_scale = 0.0f;
    const float xPos = theBug.m_xPos;
    const float yPos = theBug.m_yPos;
    m_startPos.Set(xPos, yPos);
    m_idlePos.Set(xPos, yPos);
    m_endPos.Set(xPos, yPos);
}

/*
================
TheBug::Clean

Releases the overlay texture and clears its handle
================
*/
void TheBug::Clean()
{
    zoeGlDeleteTextureRef(m_theBugTex);
    m_theBugTex = 0;
}

/*
================
TheBug::Update

Advances the overlay timer through its move-in, idle, move-out, and finished states, updating its scale and alpha along the way
================
*/
void TheBug::Update()
{
    if (m_bugState != kFinished)
    {
        bool used = true;
        m_timer += GetPrevFrameTime();
        if (m_bugState == kMoveIn)
        {
            float coeff = m_timer / m_moveInTime;
            m_alpha = Lerp(coeff, 0.0f, 1.0f);
            m_scale = LerpB(coeff, 0.0f, 1.0f);
            if (m_timer > m_moveInTime)
            {
                m_bugState = kIdle;
                m_timer = 0.0f;
                m_alpha = 1.0f;
            }
        }
        if (m_bugState == kIdle)
        {
            if (m_timer > m_idleTime)
            {
                m_bugState = kMoveOut;
                m_timer = 0.0f;
            }
        }
        if (m_bugState == kMoveOut)
        {
            float coeff = m_timer / m_moveOutTime;
            m_alpha = Lerp(coeff, 1.0f, 0.0f);
            m_scale = LerpB(1.0f - coeff, 0.0f, 1.0f);
            if (m_timer > m_moveOutTime)
            {
                m_bugState = kFinished;
                m_timer = 0.0f;
                m_alpha = 0.0f;
            }
        }
    }
}

/*
================
TheBug::Render

Draws the scaled overlay sprite while active, and fades in the centered song text during the idle phase
================
*/
void TheBug::Render()
{
    m_actualPos = m_idlePos;
    if (m_bugState != kFinished)
    {
        bool used = true;
        zoeGlColor(0xFFFFFFFF);
        zoeGlSetTexture(m_theBugTex);
        zoeGlDrawNonRotatableSpriteC(m_actualPos.x, m_actualPos.y, 0.0f, m_scale * 1024.0f * 1.1f, m_scale * 256.0f * 1.3f);
    }
    if (m_bugState == kIdle)
    {
        float coeff = m_timer / 0.5f;
        zoeMath::Clamp<float>(coeff, 0.0f, 1.0f);
        float alpha = Lerp(coeff, 0.0f, 1.0f);
        zoeFont::Font f;
        f.SetSize(40.0f);
        f.SetColor(0x000000FF);
        f.SetColor(0.0f, 0.0f, 0.0f, alpha);
        char buf[128];
        sprintf(buf, "%s", m_songText.c_str());
        zoeFont::PrintText(m_actualPos.x - 130.0f, m_actualPos.y - 22.0f, 0.0f, 500.0f, 53.0f, buf, &f, zoeFont::CENTER_X_ALIGN | zoeFont::CENTER_Y_ALIGN);
    }
}

/*
================
TheBug::Lerp

Interpolates between startPos and endPos using a sine ease curve
================
*/
float TheBug::Lerp(const float &coeff, const float &startPos, const float &endPos)
{
    return startPos + zoeMath::SinInterp(coeff) * (endPos - startPos);
}

/*
================
TheBug::LerpB

Interpolates between startPos and endPos with a bounce curve
================
*/
float TheBug::LerpB(const float &coeff, const float &startPos, const float &endPos)
{
    return zoeMath::BoingInterp(startPos, endPos, coeff);
}
}
