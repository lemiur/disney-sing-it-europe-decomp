// Particles.cpp -- 2D sprite particles, particle sets, emitters, and particle systems

#include "game.h"
#include "zoeMath.h"

static unsigned int RED = RED_MASK | ALPHA_MASK;
static unsigned int BLUE = BLUE_MASK | ALPHA_MASK;
static unsigned int GREEN = GREEN_MASK | ALPHA_MASK;

/*
================
PRand

Scales a random integer by the maximum signed 32-bit value
================
*/
static inline float PRand()
{
    float f = (float) rand() / (float) 0x7FFFFFFF;
    return f;
}

/*
================
ParticleType::ParticleType

Defaults a particle type to opaque white with no texture
================
*/
ParticleType::ParticleType()
    : m_color(WHITE), m_Start_Alpha(1.0f), m_tex(0)
{
}

/*
================
ParticleType::ParticleType

Copies all settings from another particle type
================
*/
ParticleType::ParticleType(const ParticleType &other)
    : m_minAge(other.m_minAge),
      m_maxAge(other.m_maxAge),
      m_minStartSize(other.m_minStartSize),
      m_maxStartSize(other.m_maxStartSize),
      m_minEndSize(other.m_minEndSize),
      m_maxEndSize(other.m_maxEndSize),
      m_color(other.m_color),
      m_Start_Alpha(other.m_Start_Alpha),
      m_tex(other.m_tex)
{
}

/*
================
ParticleType::~ParticleType
================
*/
ParticleType::~ParticleType()
{
}

/*
================
Particle::Particle

Starts a particle dead with full alpha and no remaining lifetime
================
*/
Particle::Particle()
    : m_ttl(0.0f)
{
    m_alpha = 1.0f;
    m_IsDead = true;
}

/*
================
Particle::Update

Marks an expired particle dead before moving it. Otherwise advances it by delta seconds and kills it if alpha drops below zero.
================
*/
void Particle::Update(float delta)
{
    if (m_ttl <= 0.0f)
    {
        m_IsDead = true;
    }
    else
    {
        zoeMath::vector3 displacement(m_vel);
        zoeMath::Scale(displacement, displacement, delta);
        zoeMath::Add(m_pos, m_pos, displacement);
        m_ttl -= delta;
        m_size += m_grow * delta;
        m_alpha += m_fade * delta;
        if (m_alpha < 0.0f)
        {
            m_alpha = 0.0f;
            m_ttl = 0.0f;
            m_IsDead = true;
        }
    }
}

/*
================
Particle::Render

Draws the particle as a sprite at its position with its current size, color, and alpha
================
*/
void Particle::Render() const
{
    const float w = m_size;
    const float h = m_size;
    const float x = m_pos.GetX();
    const float y = m_pos.GetY();
    const float z = 0.0f;
    unsigned int col = m_color;
    col &= ~ALPHA_MASK;
    col |= (unsigned char) (m_alpha * 255.0f);
    zoeGlColor(col);
    zoeGlDrawNonRotatableSpriteC(x, y, z, w, h);
}

/*
================
Particle::ComeAlive

Sets lifetime and linear fade for a nonzero age. The caller sets the live flag.
================
*/
void Particle::ComeAlive(float age, float alpha)
{
    m_ttl = m_totalAge = age;
    m_alpha = alpha;
    m_fade = alpha / age;
    m_fade = 0.0f - m_fade;
}

/*
================
Particle::Fraction

Returns the elapsed fraction of a nonzero lifetime without clamping it
================
*/
float Particle::Fraction() const
{
    float f = m_ttl / m_totalAge;
    f = 1.0f - f;
    return f;
}

/*
================
Particle::SetSizes

Sets the particle's current size and growth rate so it scales from start to end over its lifetime
================
*/
void Particle::SetSizes(float start, float end)
{
    float range = end - start;
    float f = Fraction();
    m_size = start + f * range;
    m_grow = range / m_totalAge;
}

/*
================
Particle::SetColor
================
*/
void Particle::SetColor(unsigned int color)
{
    m_color = color;
}

/*
================
Particle::GetPosition
================
*/
const zoeMath::vector3 *Particle::GetPosition() const
{
    return &m_pos;
}

/*
================
ParticleSet::ParticleSet

Copies the particle type and allocates a pool of num particles. The bounds check stays off because operator new clears the memory.
================
*/
ParticleSet::ParticleSet(ParticleType &type, unsigned int num)
    : m_type(type), m_particles(new Particle[num]), m_num(num), m_i(0)
{
}

/*
================
ParticleSet::~ParticleSet

Frees the particle pool and releases the particle type's texture reference
================
*/
ParticleSet::~ParticleSet()
{
    delete[] m_particles;
    m_particles = NULL;
    if (m_type.m_tex != 0)
    {
        zoeGlDeleteTextureRef(m_type.m_tex);
        m_type.m_tex = 0;
    }
}

/*
================
ParticleSet::Update

Updates every live particle in the set using the previous frame's elapsed time
================
*/
void ParticleSet::Update()
{
    float delta = GetPrevFrameTime();
    for (unsigned int i = 0; i < m_num; i++)
    {
        Particle &p = m_particles[i];
        if (!p.m_IsDead)
        {
            p.Update(delta);
        }
    }
}

/*
================
ParticleSet::Render

Draws live particles when a texture is set and restores the previous colour. Horizontal clipping is optional.
================
*/
void ParticleSet::Render()
{
    unsigned int t = m_type.m_tex;
    if (t != 0)
    {
        const unsigned int prev = zoeGlGetColor();
        zoeGlColor(m_type.m_color);
        zoeGlSetTexture(t);
        for (unsigned int i = 0; i < m_num; i++)
        {
            const Particle &p = m_particles[i];
            bool renderParticle = true;
            if (m_do_bounds_check)
            {
                const zoeMath::vector3 *pos = p.GetPosition();
                renderParticle = BoundsCheckXPos(pos);
            }
            if (!p.m_IsDead && renderParticle)
            {
                p.Render();
            }
        }
        zoeGlColor(prev);
    }
}

/*
================
ParticleSet::BoundsCheckXPos

Returns true if the position's X coordinate lies within the inclusive horizontal bounds
================
*/
bool ParticleSet::BoundsCheckXPos(const zoeMath::vector3 *pos)
{
    if (pos->GetX() >= m_min_x_pos && pos->GetX() <= m_max_x_pos)
    {
        return true;
    }
    else
    {
        return false;
    }
}

/*
================
ParticleSet::SetXPosBounds

Enables horizontal clipping and sets the inclusive X range within which particles are drawn
================
*/
void ParticleSet::SetXPosBounds(float minX, float maxX)
{
    m_do_bounds_check = true;
    m_min_x_pos = minX;
    m_max_x_pos = maxX;
}

/*
================
ParticleSet::GetFree

Finds the next dead particle in the pool starting from the last used index, wrapping around. Returns the starting slot if all particles are alive.
================
*/
Particle &ParticleSet::GetFree()
{
    const unsigned int start = m_i;
    unsigned int i = start;
    bool found = false;
    do
    {
        const Particle *p = &m_particles[i];
        if (p->m_IsDead)
        {
            found = true;
            break;
        }
        i++;
        if (i >= m_num)
        {
            i -= m_num;
        }
    } while (i != start);
    if (!found)
    {
        i = start;
    }
    m_i = i;
    return m_particles[i];
}

/*
================
ParticleEmitter::ParticleEmitter

Starts the timer at zero with a one-second interval. It is switched on because operator new clears the flags.
================
*/
ParticleEmitter::ParticleEmitter(ParticleSet &set)
    : m_set(set), m_timer(0.0f), m_invRate(1.0f)
{
}

/*
================
ParticleEmitter::~ParticleEmitter
================
*/
ParticleEmitter::~ParticleEmitter()
{
}

/*
================
ParticleEmitter::Update

While switched on, attempts an emission for each interval strictly exceeded by the timer
================
*/
void ParticleEmitter::Update()
{
    if (On())
    {
        m_timer += GetPrevFrameTime();
        while (m_timer > m_invRate)
        {
            Emit();
            m_timer -= m_invRate;
        }
    }
}

/*
================
ParticleEmitter::Emit

Randomises X and Y velocity, lifetime and sizes. A full pool blocks emission unless replacement is enabled.
================
*/
void ParticleEmitter::Emit()
{
    Particle &p = m_set.GetFree();
    static bool KILL_LIVING_PARTICLES = false;
    if (p.m_IsDead || KILL_LIVING_PARTICLES)
    {
        ParticleType &type = m_set.m_type;
        p.m_pos = m_pos;
        p.m_vel.SetX(m_vel.GetX() + (PRand() * (m_rand_vel.GetX() * 2.0f) - m_rand_vel.GetX()));
        p.m_vel.SetY(m_vel.GetY() + (PRand() * (m_rand_vel.GetY() * 2.0f) - m_rand_vel.GetY()));
        p.m_vel.SetZ(0.0f);
        float rnd = PRand();
        float age = type.m_minAge + (type.m_maxAge - type.m_minAge) * rnd;
        ASSERT(306, age >= type.m_minAge && age <= type.m_maxAge);
        p.ComeAlive(age, type.m_Start_Alpha);
        float startSize = type.m_minStartSize + PRand() * (type.m_maxStartSize - type.m_minStartSize);
        float endSize = type.m_minEndSize + PRand() * (type.m_maxEndSize - type.m_minEndSize);
        p.SetSizes(startSize, endSize);
        p.SetColor(type.m_color);
        p.m_IsDead = false;
    }
}

/*
================
ParticleSystem::ParticleSystem

Takes ownership of the particle set and creates numEmitters emitters bound to it
================
*/
ParticleSystem::ParticleSystem(ParticleSet *set, unsigned int numEmitters)
    : m_set(set), m_numEmitters(numEmitters)
{
    Init();
}

/*
================
ParticleSystem::~ParticleSystem

Destroys all emitters, frees the emitter pointer array, and deletes the owned particle set
================
*/
ParticleSystem::~ParticleSystem()
{
    for (unsigned int i = 0; i < m_numEmitters; i++)
    {
        delete m_emitters[i];
        m_emitters[i] = NULL;
    }
    // BUG: m_emitters was allocated with new[] in Init, so delete[] was meant; calls operator delete instead of operator delete[]
    delete m_emitters;
    delete m_set;
    m_set = NULL;
}

/*
================
ParticleSystem::Init

Allocates the emitter array and constructs each emitter bound to the system's particle set
================
*/
void ParticleSystem::Init()
{
    m_emitters = new ParticleEmitter *[m_numEmitters];
    for (unsigned int i = 0; i < m_numEmitters; i++)
    {
        m_emitters[i] = new ParticleEmitter(*m_set);
    }
}

/*
================
ParticleSystem::Update

Updates the particle set and every emitter in the system
================
*/
void ParticleSystem::Update()
{
    m_set->Update();
    for (unsigned int i = 0; i < m_numEmitters; i++)
    {
        m_emitters[i]->Update();
    }
}

/*
================
ParticleSystem::Render
================
*/
void ParticleSystem::Render()
{
    m_set->Render();
}

/*
================
ParticleSystem::SwitchOn

Switches on every emitter in the system
================
*/
void ParticleSystem::SwitchOn()
{
    for (unsigned int i = 0; i < m_numEmitters; i++)
    {
        m_emitters[i]->SwitchOn();
    }
}

/*
================
ParticleSystem::SwitchOff

Switches off every emitter in the system
================
*/
void ParticleSystem::SwitchOff()
{
    for (unsigned int i = 0; i < m_numEmitters; i++)
    {
        m_emitters[i]->SwitchOff();
    }
}

/*
================
ParticleSystem::On

Returns true if at least one emitter in the system is switched on
================
*/
bool ParticleSystem::On() const
{
    bool on = false;
    for (unsigned int i = 0; i < m_numEmitters; i++)
    {
        ParticleEmitter *e = m_emitters[i];
        if (e->On())
        {
            on = true;
            break;
        }
    }
    return on;
}

/*
================
ParticleSystem::CreateParticleSystem

Loads a Lua particle script from filename and returns a new particle system with its particle type, texture, and emitters.
The caller owns the returned system.
================
*/
ParticleSystem *ParticleSystem::CreateParticleSystem(const char *filename)
{
    LuaWrapper luaWrapper;
    LoadLua(&luaWrapper, filename);
    ParticleType partType;
    unsigned int numParticles = (unsigned int) luaWrapper.GetNumberGlobal("num_particles");
    unsigned int numEmitters = (unsigned int) luaWrapper.GetNumberGlobal("num_emitters");
    luaWrapper.PushGlobalTable("particle_type");
    partType.m_minAge = luaWrapper.GetNumberField("min_age");
    partType.m_maxAge = luaWrapper.GetNumberField("max_age");
    partType.m_minStartSize = luaWrapper.GetNumberField("min_start_size");
    partType.m_maxStartSize = luaWrapper.GetNumberField("max_start_size");
    partType.m_minEndSize = luaWrapper.GetNumberField("min_end_size");
    partType.m_maxEndSize = luaWrapper.GetNumberField("max_end_size");
    const char *textureName = luaWrapper.GetStringField("texture_name");
    partType.m_tex = LoadTexture(textureName);
    ParticleSet *partSet = new ParticleSet(partType, numParticles);
    ParticleSystem *partSystem = new ParticleSystem(partSet, numEmitters);
    luaWrapper.Pop();
    luaWrapper.PushGlobalTable("particle_emitters");
    for (unsigned int i = 0; i < numEmitters; i++)
    {
        luaWrapper.PushTableIndex(i);
        zoeMath::vector3 posVec;
        zoeMath::vector3 velVec;
        zoeMath::vector3 velRandVec;
        luaWrapper.PushTableField("pos");
        posVec.SetX(luaWrapper.GetNumberField("x"));
        posVec.SetY(luaWrapper.GetNumberField("y"));
        posVec.SetZ(0.0f);
        luaWrapper.Pop();
        luaWrapper.PushTableField("vel");
        velVec.SetX(luaWrapper.GetNumberField("x"));
        velVec.SetY(luaWrapper.GetNumberField("y"));
        velVec.SetZ(0.0f);
        luaWrapper.Pop();
        if (luaWrapper.FieldExists("vel_rand"))
        {
            luaWrapper.PushTableField("vel_rand");
            velRandVec.SetX(luaWrapper.GetNumberField("x"));
            velRandVec.SetY(luaWrapper.GetNumberField("y"));
            velRandVec.SetZ(0.0f);
            luaWrapper.Pop();
        }
        float testValue = luaWrapper.GetNumberField("xRandomness");
        partSystem->m_emitters[i]->SetPos(posVec);
        partSystem->m_emitters[i]->SetVel(velVec);
        partSystem->m_emitters[i]->SetRandVel(velRandVec);
        partSystem->m_emitters[i]->SetRate(luaWrapper.GetNumberField("emission_rate"));
        luaWrapper.Pop();
    }
    luaWrapper.Pop();
    return partSystem;
}
