// Backplate.cpp -- animated backplate behind the song pitch bars

#include "game.h"
#include "zoeMath.h"

namespace SongRenderer
{
/*
================
Backplate::Backplate
================
*/
Backplate::Backplate()
{
}

/*
================
Backplate::~Backplate
================
*/
Backplate::~Backplate()
{
}

/*
================
Backplate::Init

Loads the backplate textures, sets its position and size, and starts the fade-in animation
================
*/
void Backplate::Init(const std::string &mainTex, const std::string &endTex, const std::string &brightTex, const float xPos, const float yPos,
    const float width, const float height, const float gap, const float endWidths, const float endHeights)
{
    ASSERT(27, Frontend::g_FE);
    GameSkin *skin = Frontend::g_FE->GetGameSkin();
    m_PBarMainTex = LoadTexture(mainTex.c_str());
    m_PBEndTex = LoadTexture(endTex.c_str());
    if (!brightTex.empty())
    {
        m_PBEndBrightTex = LoadTexture(brightTex.c_str());
    }
    else
    {
        m_PBEndBrightTex = 0;
    }
    m_fTimeThroughFadeIn = 0.0f;
    m_fTimeThroughFadeOut = 0.0f;
    m_fTimeThroughOpen = 0.0f;
    m_fTimeThroughClose = 0.0f;
    m_alpha = 0.0f;
    m_fBarWidth = width;
    m_fBarHeight = height;
    m_BarWActual = 0.0f;
    m_BarHActual = m_fBarHeight;
    m_xpos = xPos;
    m_ypos = yPos;
    m_gap = gap;
    m_barEndW = endWidths;
    m_barEndH = endHeights;
    m_brightFadeTime = 1.0f;
    m_brightFader = 0.0f;
    m_eBarBackgroudState = kFadeIn;
}

/*
================
Backplate::Clear

Releases the backplate textures
================
*/
void Backplate::Clear()
{
    zoeGlDeleteTextureRef(m_PBarMainTex);
    zoeGlDeleteTextureRef(m_PBEndTex);
    zoeGlDeleteTextureRef(m_PBEndBrightTex);
}

/*
================
Backplate::Update

Advances the backplate fade-in, open, close, and fade-out animations and counts down the bright end-cap fader
================
*/
void Backplate::Update()
{
    const float frameTime = GetPrevFrameTime();
    if (m_eBarBackgroudState == kFadeIn)
    {
        static const float kFadeInTime = 0.5f;
        m_fTimeThroughFadeIn += frameTime;
        float coeff = m_fTimeThroughFadeIn / kFadeInTime;
        if (coeff > 1.0f)
        {
            coeff = 1.0f;
            m_eBarBackgroudState = kOpen;
        }
        m_alpha = Lerp(coeff, 0.0f, 1.0f);
    }
    if (m_eBarBackgroudState == kFadeOut)
    {
        static const float kFadeOutTime = 0.5f;
        m_fTimeThroughFadeOut += frameTime;
        float coeff = m_fTimeThroughFadeOut / kFadeOutTime;
        if (coeff > 1.0f)
        {
            coeff = 1.0f;
            m_eBarBackgroudState = kError;
        }
        m_alpha = Lerp(coeff, 1.0f, 0.0f);
    }
    if (m_eBarBackgroudState == kOpen)
    {
        static const float kOpenTime = 0.5f;
        m_fTimeThroughOpen += frameTime;
        float coeff = m_fTimeThroughOpen / kOpenTime;
        m_alpha = 1.0f;
        if (coeff > 1.0f)
        {
            coeff = 1.0f;
            m_eBarBackgroudState = kIdle;
        }
        m_BarWActual = Lerp(coeff, 0.0f, m_fBarWidth);
    }
    if (m_eBarBackgroudState == kClose)
    {
        static const float kCloseTime = 0.5f;
        m_fTimeThroughClose += frameTime;
        float coeff = m_fTimeThroughClose / kCloseTime;
        m_alpha = 1.0f;
        if (coeff > 1.0f)
        {
            coeff = 1.0f;
            m_eBarBackgroudState = kFadeOut;
        }
        m_BarWActual = Lerp(coeff, m_fBarWidth, 0.0f);
    }
    if (m_brightFader > 0.0f)
    {
        m_brightFader -= frameTime;
    }
}

/*
================
Backplate::Render

Draws the backplate bar and end caps with the current alpha, plus the bright end-cap flash when active.
Skipped in On Your Own mode.
================
*/
void Backplate::Render()
{
    if (SingItLogic::OnYourOwn() == true)
    {
        return;
    }
    int w = 0;
    int h = 0;
    float xpos = m_xpos;
    float ypos = m_ypos;
    int mainBarW = 0;
    int mainBarH = 0;
    unsigned int alphaComponent = (unsigned int) (m_alpha * 255.0f) & 0xFF;
    zoeGlColor(alphaComponent | 0xFFFFFF00);
    zoeGlSetTexture(m_PBEndTex);
    zoeGlDrawNonRotatableSpriteTL(xpos - m_BarWActual * 0.5f - m_barEndW - m_gap, ypos - m_barEndH * 0.5f, 0.0f, m_barEndW, m_barEndH);
    zoeGlDrawNonRotatableSpriteTL(m_BarWActual * 0.5f + xpos + m_barEndW + m_gap, ypos - m_barEndH * 0.5f, 0.0f, -m_barEndW, m_barEndH);
    if (m_PBEndBrightTex != 0 && m_brightFader > 0.0f)
    {
        float brightAlpha = m_brightFader / m_brightFadeTime;
        brightAlpha *= m_alpha;
        unsigned int brightAlphaCmp = (unsigned int) (brightAlpha * 255.0f) & 0xFF;
        zoeGlColor(brightAlphaCmp | 0xFFFFFF00);
        zoeGlSetTexture(m_PBEndBrightTex);
        zoeGlDrawNonRotatableSpriteTL(xpos - m_BarWActual * 0.5f - m_barEndW - m_gap, ypos - m_barEndH * 0.5f, 0.0f, m_barEndW, m_barEndH);
        zoeGlDrawNonRotatableSpriteTL(m_BarWActual * 0.5f + xpos + m_barEndW + m_gap, ypos - m_barEndH * 0.5f, 0.0f, -m_barEndW, m_barEndH);
        zoeGlColor(alphaComponent | 0xFFFFFF00);
    }
    zoeGlSetTexture(m_PBarMainTex);
    zoeGlDrawNonRotatableSpriteC(xpos, ypos, 0.0f, m_BarWActual, m_BarHActual);
    zoeGlColor4f(1.0f, 1.0f, 1.0f, 1.0f);
}

/*
================
Backplate::GetBarWidth
================
*/
float Backplate::GetBarWidth()
{
    return m_fBarWidth;
}

/*
================
Backplate::GetBarHeight
================
*/
float Backplate::GetBarHeight()
{
    return m_fBarHeight;
}

/*
================
Backplate::GetBarXpos
================
*/
float Backplate::GetBarXpos()
{
    return m_xpos;
}

/*
================
Backplate::GetBarYpos
================
*/
float Backplate::GetBarYpos()
{
    return m_ypos;
}

/*
================
Backplate::ActivateFader

Restarts the end-cap flash for the configured fade time
================
*/
void Backplate::ActivateFader()
{
    m_brightFader = m_brightFadeTime;
}

/*
================
Backplate::SetBrightFadeTime
================
*/
void Backplate::SetBrightFadeTime(const float t)
{
    m_brightFadeTime = t;
}

/*
================
Lerp

Linearly interpolates from startPos to endPos by coeff
================
*/
float Lerp(const float &coeff, const float &startPos, const float &endPos)
{
    return startPos + coeff * (endPos - startPos);
}
}
