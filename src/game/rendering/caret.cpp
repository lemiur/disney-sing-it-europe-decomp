// caret.cpp -- player's pitch indicator, sweep line and particle trail along the singing bar

#include "game.h"
#include "zoeMath.h"

static unsigned int RED = RED_MASK | ALPHA_MASK;
static unsigned int BLUE = BLUE_MASK | ALPHA_MASK;
static unsigned int GREEN = GREEN_MASK | ALPHA_MASK;

/*
================
Caret::Caret

Starts the caret with default timing, MIDI note range 45 to 79 and its trail particle system
================
*/
Caret::Caret()
    : m_player(0),
      m_caret(0),
      m_ball(0),
      m_trailEffect(NULL),
      m_pageStartTime(0.0f),
      m_pageLength(0.0f),
      m_time(0.0f),
      m_pitch(0.0f),
      m_target(0),
      m_lowestNote(45),
      m_highestNote(79),
      m_lenience(0.0f),
      m_currentY(0.0f),
      m_targetY(0.0f),
      m_dampingRate(1.0f),
      m_prevBallPos(0.0f, 0.0f, 0.0f)
{
    InitParticles();
}

/*
================
Caret::~Caret

Releases the caret textures and stops and deletes its particle trail
================
*/
Caret::~Caret()
{
    zoeGlDeleteTextureRef(m_caret);
    zoeGlDeleteTextureRef(m_sweep);
    zoeGlDeleteTextureRef(m_ball);
    if (m_trailEffect != NULL)
    {
        if (m_trailEffect->On())
        {
            m_trailEffect->SwitchOff();
        }
        delete m_trailEffect;
        m_trailEffect = NULL;
    }
}

/*
================
Caret::InitParticles

Creates the difficulty-specific trail particle system and clips it to the singing bar's horizontal bounds
================
*/
void Caret::InitParticles()
{
    // BUG: only the constructor calls this, before SetPlayerID, so every caret gets the first player's difficulty and bar
    GameInput::DifficultyLevel level = Frontend::g_FE->GetGameIO()->m_in.m_difficultyLevel[m_player];
    switch (level)
    {
    case GameInput::kEasy:
        m_trailEffect = ParticleSystem::CreateParticleSystem("game/skins/SingIt/particle/trl-easy.lua");
        break;
    case GameInput::kMedium:
        m_trailEffect = ParticleSystem::CreateParticleSystem("game/skins/SingIt/particle/trl-med.lua");
        break;
    case GameInput::kHard:
        m_trailEffect = ParticleSystem::CreateParticleSystem("game/skins/SingIt/particle/trl-hard.lua");
        break;
    default:
        zoePrintf("No valid difficulty could be found \n");
        ASSERT(86, 0);
    }
    m_trailEffect->m_set->m_type.m_color = WHITE;
    m_trailEffect->m_set->m_type.m_Start_Alpha = 0.8f;
    SongRenderer::Backplate *BBp = Frontend::SingItGameScreen::GetBarBackplate(m_player);
    const float leftMostPoint = BBp->GetBarXpos() - BBp->GetBarWidth() * 0.5f;
    const float rightMostPoint = leftMostPoint + BBp->GetBarWidth();
    m_trailEffect->m_set->SetXPosBounds(leftMostPoint, rightMostPoint);
}

/*
================
Caret::SetPlayerID

Assigns the player index and loads the caret, sweep and ball textures for the chosen texture set
================
*/
void Caret::SetPlayerID(const unsigned int playerID, const unsigned int textureSet)
{
    m_player = playerID;
    SongRenderer::Backplate *BBp = Frontend::SingItGameScreen::GetBarBackplate(m_player);
    const float offset_y = BBp->GetBarYpos() - BBp->GetBarHeight() * 0.45f;
    const float bottomY = offset_y + BBp->GetBarHeight() * 0.9f;
    // BUG: shadows the m_currentY and m_targetY members with unused locals instead of setting them to bottomY
    float m_currentY = bottomY;
    float m_targetY = bottomY;
    GameSkin *skin = Frontend::g_FE->GetGameSkin();
    m_caret = LoadTexture(skin->GetCaret(textureSet).m_caret.c_str());
    m_sweep = LoadTexture(skin->GetCaret(textureSet).m_sweep.c_str());
    m_ball = LoadTexture(skin->GetCaret(textureSet).m_ball.c_str());
}

/*
================
Caret::SetPageStartTime
================
*/
void Caret::SetPageStartTime(const float startTime)
{
    m_pageStartTime = startTime;
}

/*
================
Caret::SetPageLength
================
*/
void Caret::SetPageLength(const float length)
{
    m_pageLength = length;
}

/*
================
Caret::SetTime
================
*/
void Caret::SetTime(const float time)
{
    m_time = time;
}

/*
================
Caret::SetPitch
================
*/
void Caret::SetPitch(const float pitch)
{
    m_pitch = pitch;
}

/*
================
Caret::SetTargetPitch
================
*/
void Caret::SetTargetPitch(const char target)
{
    m_target = target;
}

/*
================
Caret::SetNoteRange

Sets the lowest and highest MIDI notes displayed on the singing bar
================
*/
void Caret::SetNoteRange(const unsigned int lowestNote, const unsigned int highestNote)
{
    m_lowestNote = lowestNote;
    m_highestNote = highestNote;
}

/*
================
Caret::GetLenience
================
*/
const float Caret::GetLenience() const
{
    return m_lenience;
}

/*
================
Caret::SetLenience
================
*/
void Caret::SetLenience(const float lenience)
{
    m_lenience = lenience;
}

/*
================
Caret::Update

Moves the sung pitch, or the target note in cheat mode, by octaves to within half an octave of the target and
back toward the displayed notes. Damps the ball toward its height on the bar, or toward the bottom without a pitch.
================
*/
void Caret::Update()
{
    float pitch;
    if (!Frontend::g_FE->GetGameIO()->m_in.m_cheatMode)
    {
        pitch = m_pitch;
    }
    else
    {
        pitch = (float) m_target;
    }
    GameSkin *skin = Frontend::g_FE->GetGameSkin();
    SongRenderer::Backplate *BBp = Frontend::SingItGameScreen::GetBarBackplate(m_player);
    const float barHeight = BBp->GetBarHeight();
    const float offset_y = BBp->GetBarYpos() - BBp->GetBarHeight() * 0.5f;
    const float bottomY = offset_y + BBp->GetBarHeight();
    const float ballDiameter = skin->GetCaret(m_player).m_ball_diameter;
    const unsigned int rangeTop = (unsigned int) ((float) m_highestNote + m_lenience);
    const unsigned int rangeBottom = (unsigned int) ((float) m_lowestNote - m_lenience);
    const float noteScaler = barHeight / (float) (rangeTop - rangeBottom);
    float y = bottomY;
    // Note 36 isn't sung. SongLoader::Load takes its lyric and its length away.
    if (pitch > 0.0f && pitch != 36.0f)
    {
        float lowestPitch = (float) m_target - 6.0f;
        float highestPitch = (float) m_target + 6.0f;
        while (pitch < lowestPitch)
        {
            pitch += 12.0f;
        }
        while (pitch > highestPitch)
        {
            pitch -= 12.0f;
        }
        if (pitch < (float) m_lowestNote)
        {
            pitch += 12.0f;
        }
        if (pitch > (float) m_highestNote)
        {
            pitch -= 12.0f;
        }
        y = pitch - (float) rangeBottom;
        y *= noteScaler;
        y = bottomY - y;
    }
    m_targetY = y;
    float difference = 0.0f;
    unsigned int iterations = 2;
    for (unsigned int i = 0; i < iterations; i++)
    {
        difference = m_targetY - m_currentY;
        m_currentY += difference * m_dampingRate;
    }
}

/*
================
Caret::UpdateParticles

Spaces emitters along the ball's path. Switches off emission when the integer bottom Y minus the integer ball Y is below two.
================
*/
void Caret::UpdateParticles()
{
    if (!m_trailEffect->On())
    {
        m_trailEffect->SwitchOn();
    }
    SongRenderer::Backplate *BBp = Frontend::SingItGameScreen::GetBarBackplate(m_player);
    const float offset_y = BBp->GetBarYpos() - BBp->GetBarHeight() * 0.5f;
    const float bottomY = offset_y + BBp->GetBarHeight();
    int m_int_currentY = (int) m_currentY;
    int m_int_bottomY = (int) bottomY;
    if (m_int_bottomY - m_int_currentY < 2)
    {
        m_trailEffect->SwitchOff();
    }
    const float barWidth = BBp->GetBarWidth() * 0.9f;
    const float leftMostPoint = BBp->GetBarXpos() - BBp->GetBarWidth() * 0.45f;
    const float rightMostPoint = leftMostPoint + barWidth;
    float time = m_time - m_pageStartTime;
    float x = time / m_pageLength;
    x *= barWidth;
    x += leftMostPoint;
    zoeMath::vector3 latestBallPos(x, m_currentY, 0.0f);
    float xDiff = (latestBallPos.GetX() - m_prevBallPos.GetX()) / (float) (m_trailEffect->m_numEmitters - 1);
    float yDiff = (latestBallPos.GetY() - m_prevBallPos.GetY()) / (float) (m_trailEffect->m_numEmitters - 1);
    if (xDiff < 0.0f)
    {
        m_prevBallPos.SetX(x);
        m_prevBallPos.SetY(m_currentY);
        xDiff = 0.0f;
        yDiff = 0.0f;
    }
    zoeMath::vector3 emitterPos;
    for (unsigned int i = 0; i < m_trailEffect->m_numEmitters; i++)
    {
        emitterPos.SetX(latestBallPos.GetX() - (float) i * xDiff);
        emitterPos.SetY(latestBallPos.GetY() - (float) i * yDiff);
        emitterPos.SetZ(0.0f);
        m_trailEffect->m_emitters[i]->SetPos(emitterPos);
    }
    {
        ScopedProfilerSegment yellow(YELLOW);
        m_trailEffect->Update();
    }
    m_prevBallPos = latestBallPos;
}

/*
================
Caret::RenderCaret

Skips On Your Own mode. Clips the sweep to the bar and draws the line only when its centre is strictly inside.
================
*/
void Caret::RenderCaret() const
{
    if (SingItLogic::OnYourOwn() == true)
    {
        return;
    }
    SongRenderer::Backplate *BBp = Frontend::SingItGameScreen::GetBarBackplate(m_player);
    const float barWidth = BBp->GetBarWidth() * 0.9f;
    const float offset_y = BBp->GetBarYpos() - BBp->GetBarHeight() * 0.5f;
    zoeGlColor(0xFFFFFFDD);
    float time = m_time - m_pageStartTime;
    float x = time / m_pageLength;
    const float leftMostPoint = BBp->GetBarXpos() - BBp->GetBarWidth() * 0.45f;
    x *= barWidth;
    x += leftMostPoint;
    float w = 13.0f;
    float h = BBp->GetBarHeight();
    GameSkin *skin = Frontend::g_FE->GetGameSkin();
    const float rightMostPoint = leftMostPoint + barWidth;
    const float leftClampPoint = BBp->GetBarXpos() - BBp->GetBarWidth() * 0.5f;
    const float rightClampPoint = leftClampPoint + BBp->GetBarWidth();
    float sweepLeftPoint = x - skin->GetCaret(m_player).m_sweep_width;
    if (sweepLeftPoint < leftClampPoint)
    {
        sweepLeftPoint = leftClampPoint;
    }
    float sweepWidth = x - sweepLeftPoint;
    if (sweepLeftPoint + sweepWidth > rightClampPoint)
    {
        sweepWidth = rightClampPoint - sweepLeftPoint;
    }
    if (sweepWidth > 0.0f)
    {
        int bm = zoeGetBlendmode();
        zoeSetBlendmode(2);
        zoeGlSetTexture(m_sweep);
        zoeGlDrawNonRotatableSpriteTL(sweepLeftPoint, offset_y, 0.0f, sweepWidth, h);
        zoeSetBlendmode(bm);
    }
    zoeMath::Clamp<float>(x, leftClampPoint, rightClampPoint);
    if (x == rightClampPoint || x == leftClampPoint)
    {
        return;
    }
    zoeGlSetTexture(m_caret);
    zoeGlDrawNonRotatableSpriteTL(x - w * 0.5f, offset_y, 0.0f, w, h);
}

/*
================
Caret::RenderBall

Draws the pitch ball only between the horizontal edges of the bar and outside On Your Own mode
================
*/
void Caret::RenderBall() const
{
    if (SingItLogic::OnYourOwn() == true)
    {
        return;
    }
    GameSkin *skin = Frontend::g_FE->GetGameSkin();
    SongRenderer::Backplate *BBp = Frontend::SingItGameScreen::GetBarBackplate(m_player);
    const float offset_y = BBp->GetBarYpos() - BBp->GetBarHeight() * 0.5f;
    const float ballW = skin->GetCaret(m_player).m_ball_texture_size;
    const float ballH = skin->GetCaret(m_player).m_ball_texture_size;
    const float barWidth = BBp->GetBarWidth() * 0.9f;
    const float leftMostPoint = BBp->GetBarXpos() - BBp->GetBarWidth() * 0.45f;
    const float rightMostPoint = leftMostPoint + barWidth;
    float time = m_time - m_pageStartTime;
    float x = time / m_pageLength;
    x *= barWidth;
    x += leftMostPoint;
    const float leftClampPoint = BBp->GetBarXpos() - BBp->GetBarWidth() * 0.5f;
    const float rightClampPoint = leftClampPoint + BBp->GetBarWidth();
    zoeMath::Clamp<float>(x, leftClampPoint, rightClampPoint);
    if (x == rightClampPoint || x == leftClampPoint)
    {
        return;
    }
    zoeGlSetTexture(m_ball);
    zoeGlDrawNonRotatableSpriteC(x, m_currentY, 0.0f, ballW, ballH);
}

/*
================
Caret::RenderDebugText

Prints the target, raw pitch and adjusted pitch. In cheat mode the adjustment starts from the target.
================
*/
void Caret::RenderDebugText() const
{
    float pitch;
    if (!Frontend::g_FE->GetGameIO()->m_in.m_cheatMode)
    {
        pitch = m_pitch;
    }
    else
    {
        pitch = (float) m_target;
    }
    // Note 36 isn't sung. SongLoader::Load takes its lyric and its length away.
    if (pitch > 0.0f && pitch != 36.0f)
    {
        float lowestPitch = (float) m_target - 6.0f;
        float highestPitch = (float) m_target + 6.0f;
        while (pitch < lowestPitch)
        {
            pitch += 12.0f;
        }
        while (pitch > highestPitch)
        {
            pitch -= 12.0f;
        }
        if (pitch < (float) m_lowestNote)
        {
            pitch += 12.0f;
        }
        if (pitch > (float) m_highestNote)
        {
            pitch -= 12.0f;
        }
        char buf[128];
        sprintf(buf, "Target: %d, Pitch: %2f Adjusted Pitch: %2f\n", m_target, m_pitch, pitch);
        zoeFont::Font f;
        f.SetSize(40.0f);
        f.SetColor(0xFFFFFFFF);
        zoeFont::PrintText(0.0f, g_kGameHeight * 0.5f, 0.0f, g_kGameWidth, 100.0f, buf, &f, zoeFont::CENTER_X_ALIGN);
    }
}

/*
================
Caret::SetDampingRate
================
*/
void Caret::SetDampingRate(const float rate)
{
    m_dampingRate = rate;
}

/*
================
Caret::RenderParticles

Renders the caret's particle trail inside a profiler segment unless singing on your own
================
*/
void Caret::RenderParticles() const
{
    ScopedProfilerSegment purple(PURPLE);
    if (SingItLogic::OnYourOwn() == true)
    {
        return;
    }
    m_trailEffect->Render();
}
