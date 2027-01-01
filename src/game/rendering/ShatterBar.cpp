// ShatterBar.cpp -- breaking a note bar into flying, fading pieces

#include "game.h"
#include "zoeMath.h"

static unsigned int RED = RED_MASK | ALPHA_MASK;
static unsigned int BLUE = BLUE_MASK | ALPHA_MASK;
static unsigned int GREEN = GREEN_MASK | ALPHA_MASK;

namespace SongRenderer
{
/*
================
ShatterBar::ShatterBar

Starts with no shatter pieces, no texture, and zero piece width
================
*/
ShatterBar::ShatterBar()
    : m_centre_components(NULL)
{
    m_num_centre_components = 0;
    m_centre_texture = 0;
    m_component_width = 0.0f;
}

/*
================
ShatterBar::~ShatterBar

Frees the shatter pieces if they have been allocated
================
*/
ShatterBar::~ShatterBar()
{
    if (m_centre_components != NULL)
    {
        delete[] m_centre_components;
        m_centre_components = NULL;
    }
}

/*
================
ShatterBar::Init

Breaks a note bar into square shatter pieces positioned along its width at the given offset.
Each piece starts alive, fully opaque, tinted white, and flying in a random 2D direction with the given texture.
================
*/
void ShatterBar::Init(Bar *parentBar, float leftMostPoint, float yPosition, unsigned int centre_tex)
{
    m_current_frame = 0;
    m_color = WHITE;
    m_centre_texture = centre_tex;
    m_height = parentBar->GetHeight();
    m_component_width = m_height;
    float startFrameNum = 0.0f;
    float barWidth = parentBar->GetWidth();
    m_num_centre_components = (int) (barWidth / m_component_width) * 4 + 2;
    float component_gap = barWidth / m_num_centre_components - 1.0f;
    m_centre_components = new CentreComponent[m_num_centre_components];
    for (int i = 0; i < m_num_centre_components; i++)
    {
        float xPos = parentBar->GetPosX() + i * component_gap + leftMostPoint;
        float yPos = parentBar->GetPosY() + yPosition;
        float xVel = ranUnit() * 200.0f - 100.0f;
        float yVel = ranUnit() * 200.0f - 100.0f;
        float zVel = 0.0f;
        m_centre_components[i].m_pos.SetX(xPos);
        m_centre_components[i].m_pos.SetY(yPos);
        m_centre_components[i].m_pos.SetZ(0.0f);
        m_centre_components[i].m_vel.SetX(xVel);
        m_centre_components[i].m_vel.SetY(yVel);
        m_centre_components[i].m_vel.SetZ(zVel);
        m_centre_components[i].m_alpha = 1.0f;
        m_centre_components[i].m_IsAlive = true;
        m_centre_components[i].m_width = m_component_width;
        m_centre_components[i].m_start_frame = (int) startFrameNum;
    }
}

/*
================
ShatterBar::Update

Moves each active shatter piece by its velocity and fades its alpha each frame, marking it dead once it vanishes
================
*/
void ShatterBar::Update()
{
    const float frameTime = GetPrevFrameTime();
    m_current_frame++;
    for (int num = 0; num < m_num_centre_components; num++)
    {
        if (m_centre_components[num].m_IsAlive)
        {
            if (m_centre_components[num].m_start_frame < m_current_frame)
            {
                float newPosX = m_centre_components[num].m_pos.GetX() + m_centre_components[num].m_vel.GetX() * frameTime;
                float newPosY = m_centre_components[num].m_pos.GetY() + m_centre_components[num].m_vel.GetY() * frameTime;
                float newPosZ = m_centre_components[num].m_pos.GetZ() + m_centre_components[num].m_vel.GetZ() * frameTime;
                m_centre_components[num].m_pos.SetX(newPosX);
                m_centre_components[num].m_pos.SetY(newPosY);
                m_centre_components[num].m_pos.SetZ(newPosZ);
                m_centre_components[num].m_alpha -= 0.08f;
                if (m_centre_components[num].m_alpha <= 0.0f)
                {
                    m_centre_components[num].m_IsAlive = false;
                }
            }
        }
    }
}

/*
================
ShatterBar::IsStillAlive

Returns true while any piece is marked alive
================
*/
bool ShatterBar::IsStillAlive() const
{
    for (int num = 0; num < m_num_centre_components; num++)
    {
        if (m_centre_components[num].m_IsAlive)
        {
            return true;
        }
    }
    return false;
}

/*
================
ShatterBar::Render

Draws each living shatter piece as a sprite tinted with the bar colour and the piece's current alpha.
Restores the previous draw colour when done.
================
*/
void ShatterBar::Render()
{
    unsigned int prev_col = zoeGlGetColor();
    zoeGlSetTexture(m_centre_texture);
    for (int num = 0; num < m_num_centre_components; num++)
    {
        if (m_centre_components[num].m_IsAlive)
        {
            unsigned int col = m_color;
            float alpha = m_centre_components[num].m_alpha;
            col &= ~ALPHA_MASK;
            col |= (unsigned char) (alpha * 255.0f);
            zoeGlColor(col);
            zoeGlDrawNonRotatableSpriteC(m_centre_components[num].m_pos.GetX(), m_centre_components[num].m_pos.GetY(), 0.0f,
                m_centre_components[num].m_width, m_height);
        }
    }
    zoeGlColor(prev_col);
}
}
