// Bar.cpp -- note bars on the song track and the renderer that draws them and their shatter effect

#include "game.h"
#include "zoeMath.h"

namespace SongRenderer
{
unsigned int BarRenderer::m_num_shatter_bars[3] = { 0, 0, 0 };
ShatterBar *BarRenderer::m_Shatter_Bars[3] = { NULL, NULL, NULL };
unsigned int BarRenderer::m_prev_multiplier[3] = { 0, 0, 0 };
bool BarRenderer::m_shatter_effect_alive[3] = { false, false, false };
}

namespace SongRenderer
{
/*
================
Bar::Bar

Creates a note bar with its position, size, and curved-end flags
================
*/
Bar::Bar(const float pos_x, const float pos_y, const float width, const float height, const bool drawStartCurve, const bool drawEndCurve)
    : m_pos_x(pos_x), m_pos_y(pos_y), m_width(width), m_height(height), m_drawStartCurve(drawStartCurve), m_drawEndCurve(drawEndCurve)
{
}

/*
================
Bar::Bar

Copies a note bar's position, size, and curved-end flags from another bar
================
*/
Bar::Bar(const Bar &other)
{
    m_pos_x = other.m_pos_x;
    m_pos_y = other.m_pos_y;
    m_width = other.m_width;
    m_height = other.m_height;
    m_drawStartCurve = other.m_drawStartCurve;
    m_drawEndCurve = other.m_drawEndCurve;
}

/*
================
Bar::~Bar
================
*/
Bar::~Bar()
{
}

/*
================
Bar::CheckMemory

Empty placeholder for checking bar memory
================
*/
void Bar::CheckMemory()
{
}

/*
================
BarRenderer::BarRenderer

Loads three particle textures and the note bars for three skin slots.
For hit bars, multiplier index zero uses only frame zero. Higher indices use three frames each.
================
*/
BarRenderer::BarRenderer(const bool correctTexture)
    : m_correctTexture(correctTexture), m_cur_frame_num(0.0f)
{
    GameSkin *gameSkin = Frontend::g_FE->GetGameSkin();
    ASSERT(70, gameSkin);
    m_Shatter_texture[0] = LoadTexture("game/skins/SingIt/textures/Particle/part01.tex");
    m_Shatter_texture[1] = LoadTexture("game/skins/SingIt/textures/Particle/part02.tex");
    m_Shatter_texture[2] = LoadTexture("game/skins/SingIt/textures/Particle/part03.tex");
    for (unsigned int i = 0; i < 3; i++)
    {
        if (!correctTexture)
        {
            m_barTextureBody[i][0][0] = LoadTexture(gameSkin->GetBar(i).m_body.c_str());
            m_barTextureEnd[i][0][0] = LoadTexture(gameSkin->GetBar(i).m_ends.c_str());
            // j and k start at 1, so [i][0][1..2] and [i][1..3][0] keep the zero that operator new put there
            for (unsigned int j = 1; j < 4; j++)
            {
                for (unsigned int k = 1; k < 3; k++)
                {
                    m_barTextureBody[i][j][k] = 0;
                    m_barTextureEnd[i][j][k] = 0;
                }
            }
        }
        else
        {
            m_barTextureBody[i][0][0] = LoadTexture(gameSkin->GetHitBar(i, 0, 0).m_body.c_str());
            m_barTextureEnd[i][0][0] = LoadTexture(gameSkin->GetHitBar(i, 0, 0).m_ends.c_str());
            m_barTextureBody[i][0][1] = 0;
            m_barTextureEnd[i][0][1] = 0;
            m_barTextureBody[i][0][2] = 0;
            m_barTextureEnd[i][0][2] = 0;
            for (unsigned int j = 1; j < 4; j++)
            {
                for (unsigned int k = 0; k < 3; k++)
                {
                    m_barTextureBody[i][j][k] = LoadTexture(gameSkin->GetHitBar(i, j, k).m_body.c_str());
                    m_barTextureEnd[i][j][k] = LoadTexture(gameSkin->GetHitBar(i, j, k).m_ends.c_str());
                }
            }
        }
    }
}

/*
================
BarRenderer::~BarRenderer

Releases the bar and shatter textures and deletes any active shatter bars
================
*/
BarRenderer::~BarRenderer()
{
    for (unsigned int i = 0; i < 3; i++)
    {
        zoeGlDeleteTextureRef(m_Shatter_texture[i]);
        for (unsigned int j = 0; j < 4; j++)
        {
            for (unsigned int k = 0; k < 3; k++)
            {
                if (m_barTextureBody[i][j][k] != 0)
                {
                    zoeGlDeleteTextureRef(m_barTextureBody[i][j][k]);
                }
                if (m_barTextureEnd[i][j][k] != 0)
                {
                    zoeGlDeleteTextureRef(m_barTextureEnd[i][j][k]);
                }
            }
        }
        if (m_Shatter_Bars[i] != NULL)
        {
            // BUG: leaves m_shatter_effect_alive set, so leaving a song during a burst stops all later bursts of this player
            delete[] m_Shatter_Bars[i];
            m_Shatter_Bars[i] = NULL;
        }
    }
}

/*
================
BarRenderer::UpdateFrameNumber
================
*/
void BarRenderer::UpdateFrameNumber(float cur_frame_num)
{
    m_cur_frame_num = cur_frame_num;
}

/*
================
BarRenderer::Render

Draws a player's note bars inside their backplate, with rounded start and end caps where enabled.
A request starts a burst if none is active. Hit bars keep drawing the pieces while paused.
================
*/
void BarRenderer::Render(const std::vector<Bar> &bars, unsigned int playerNum, unsigned int multiplierIndex, bool create_shatter_bars, bool game_paused)
{
    int frameIndex = 0;
    if (multiplierIndex != 0)
    {
        frameIndex = static_cast<int>(m_cur_frame_num);
    }
    if (SingItLogic::OnYourOwn() == true)
    {
        return;
    }

    Backplate *BBp = Frontend::SingItGameScreen::GetBarBackplate(playerNum);
    ASSERT(169, BBp);

    std::vector<Bar> bars_data = bars;
    unsigned int num_bars = bars_data.size();

    const float leftMostPoint = BBp->GetBarXpos() - (BBp->GetBarWidth() * 0.45f);
    const float offset_y = BBp->GetBarYpos() - (BBp->GetBarHeight() * 0.5f);

    const float barEndWidths = 22.0f;
    float thisBarEndWidths = 0.0f;
    float thisBarBodyWidth = 0.0f;
    float barVerticalCentering = 0.0f;

    zoeGlSetTexture(m_barTextureBody[playerNum][multiplierIndex][frameIndex]);

    for (unsigned int num = 0; num < num_bars; num++)
    {
        if (bars_data[num].GetWidth() > (barEndWidths * 2.0f))
        {
            thisBarEndWidths = barEndWidths;
            thisBarBodyWidth = bars_data[num].GetWidth();
        }
        else
        {
            thisBarBodyWidth = 0.0f;
            thisBarEndWidths = 0.5f * bars_data[num].GetWidth();
        }

        barVerticalCentering = bars_data[num].GetHeight() * 0.5f;

        float leftBarCurveSize = bars_data[num].DrawStartCurve() ? barEndWidths : 0.0f;
        float rightBarCurveSize = bars_data[num].DrawEndCurve() ? barEndWidths : 0.0f;
        thisBarBodyWidth -= leftBarCurveSize + rightBarCurveSize;
        if (thisBarBodyWidth < 0.0f)
        {
            thisBarBodyWidth = 0.0f;
        }

        zoeGlDrawNonRotatableSpriteTL(
            bars_data[num].GetPosX() + leftBarCurveSize + leftMostPoint,
            bars_data[num].GetPosY() + offset_y - barVerticalCentering,
            0.0f,
            thisBarBodyWidth,
            bars_data[num].GetHeight());
    }

    zoeGlSetTexture(m_barTextureEnd[playerNum][multiplierIndex][frameIndex]);

    for (unsigned int num = 0; num < num_bars; num++)
    {
        if (bars_data[num].GetWidth() > (barEndWidths * 2.0f))
        {
            thisBarEndWidths = barEndWidths;
            thisBarBodyWidth = bars_data[num].GetWidth();
        }
        else
        {
            thisBarBodyWidth = 0.0f;
            thisBarEndWidths = 0.5f * bars_data[num].GetWidth();
        }

        barVerticalCentering = bars_data[num].GetHeight() * 0.5f;

        float leftBarCurveSize = bars_data[num].DrawStartCurve() ? barEndWidths : 0.0f;
        float rightBarCurveSize = bars_data[num].DrawEndCurve() ? barEndWidths : 0.0f;

        if (bars_data[num].DrawStartCurve())
        {
            zoeGlDrawNonRotatableSpriteTLUV(
                leftMostPoint + bars_data[num].GetPosX(),
                bars_data[num].GetPosY() + offset_y - barVerticalCentering,
                0.0f,
                thisBarEndWidths,
                bars_data[num].GetHeight(),
                0.0f,
                0.0f,
                thisBarEndWidths / barEndWidths,
                1.0f);
        }

        if (bars_data[num].DrawEndCurve())
        {
            zoeGlDrawNonRotatableSpriteTLUV(
                leftMostPoint + bars_data[num].GetPosX() + bars_data[num].GetWidth(),
                bars_data[num].GetPosY() + offset_y - barVerticalCentering,
                0.0f,
                -thisBarEndWidths,
                bars_data[num].GetHeight(),
                0.0f,
                0.0f,
                thisBarEndWidths / barEndWidths,
                1.0f);
        }
    }

    if (!m_shatter_effect_alive[playerNum] && create_shatter_bars)
    {
        unsigned int shatter_texture_index = m_prev_multiplier[playerNum] - 1;
        InitShatterBars(bars, leftMostPoint, offset_y, m_Shatter_texture[shatter_texture_index], playerNum);
        m_prev_multiplier[playerNum] = 0;
    }

    if (m_correctTexture && multiplierIndex > m_prev_multiplier[playerNum])
    {
        m_prev_multiplier[playerNum] = multiplierIndex;
    }

    if (m_correctTexture && m_Shatter_Bars[playerNum] != NULL && m_shatter_effect_alive[playerNum])
    {
        if (!game_paused)
        {
            UpdateShatterBars(playerNum);
        }
    }

    if (m_correctTexture && m_Shatter_Bars[playerNum] != NULL && m_shatter_effect_alive[playerNum])
    {
        RenderShatterBars(playerNum);
    }
}

/*
================
BarRenderer::InitShatterBars

Creates and initialises the shatter-bar burst for a player's current note bars using the given particle texture
================
*/
void BarRenderer::InitShatterBars(const std::vector<Bar> &bars, float leftMostPoint, float offset_y, unsigned int centre_tex, unsigned int playerNum)
{
    m_num_shatter_bars[playerNum] = bars.size();
    m_Shatter_Bars[playerNum] = new ShatterBar[m_num_shatter_bars[playerNum]];

    for (unsigned int i = 0; i < m_num_shatter_bars[playerNum]; i++)
    {
        Bar *cur_bar = const_cast<Bar *>(&bars[i]);
        m_Shatter_Bars[playerNum][i].Init(cur_bar, leftMostPoint, offset_y, centre_tex);
    }

    m_shatter_effect_alive[playerNum] = true;
}

/*
================
BarRenderer::UpdateShatterBars

Updates living bars and frees the array if no bar was alive at the start of the update
================
*/
void BarRenderer::UpdateShatterBars(unsigned int playerNum)
{
    bool deleteBars = true;

    for (unsigned int i = 0; i < m_num_shatter_bars[playerNum]; i++)
    {
        if (m_Shatter_Bars[playerNum][i].IsStillAlive())
        {
            m_Shatter_Bars[playerNum][i].Update();
            deleteBars = false;
        }
    }

    if (deleteBars)
    {
        m_shatter_effect_alive[playerNum] = false;
        delete[] m_Shatter_Bars[playerNum];
        m_Shatter_Bars[playerNum] = NULL;
    }
}

/*
================
BarRenderer::RenderShatterBars

Asks each bar in the player's array to draw its surviving pieces
================
*/
void BarRenderer::RenderShatterBars(unsigned int playerNum)
{
    for (unsigned int i = 0; i < m_num_shatter_bars[playerNum]; i++)
    {
        m_Shatter_Bars[playerNum][i].Render();
    }
}
}
