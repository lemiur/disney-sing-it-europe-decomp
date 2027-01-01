// Actor.cpp -- an animated actor that loads transition chains from Lua and steps between animations

#include "game.h"

/*
================
Actor::Actor

Takes ownership of the animation wrapper, which must not be NULL
================
*/
Actor::Actor(AnimationWrapper *anim)
    : m_anim(anim), m_chain(NULL)
{
    ASSERT(13, anim);
}

/*
================
Actor::~Actor

Deletes the owned animation wrapper
================
*/
Actor::~Actor()
{
    delete m_anim;
}

/*
================
Actor::Load

Reads entries from the actor transitions table. LoadTransitionData discards the resulting transitions.
================
*/
void Actor::Load(lua_State &luaState)
{
    LuaWrapper lua(&luaState);
    int numFields = 0;
    int i = 0;
    std::string animID;
    ASSERT(29, lua.GlobalExists( "actor" ));
    lua.PushGlobalTable("actor");
    lua.PushTableField("transitions");
    numFields = lua.TableSize();
    for (i = 0; i < numFields; i++)
    {
        lua.PushTableIndex(i);
        LoadTransitionData(lua);
        lua.Pop();
    }
    lua.Pop();
}

/*
================
Actor::Update

Advances the animation and steps any pending transition toward the target animation
================
*/
void Actor::Update()
{
    m_anim->Update();
    if (!m_targetAnim.empty())
    {
        TransitionStep();
    }
}

/*
================
Actor::ShiftAnimation

Starts transitioning to the named animation, following a transition chain if one exists
================
*/
void Actor::ShiftAnimation(const std::string &name)
{
    m_chain = GetPathToAnim(name);
    if (m_chain != NULL)
    {
        m_chainPos = m_chain->begin();
    }
    m_targetAnim = name;
}

/*
================
Actor::SetPaused

Pauses or resumes the actor's animation
================
*/
void Actor::SetPaused(const bool paused)
{
    m_anim->SetPaused(paused);
}

/*
================
Actor::CurrentAnimation

Returns the current animation name stored by the actor
================
*/
const std::string Actor::CurrentAnimation() const
{
    return m_currentAnim;
}

/*
================
Actor::TargetAnimation

Returns the name of the animation being transitioned to, or an empty string if none
================
*/
const std::string Actor::TargetAnimation() const
{
    return m_targetAnim;
}

/*
================
Actor::GetState

Returns whether the actor is in an error state, paused, transitioning, or playing
================
*/
const STATE Actor::GetState() const
{
    if (m_anim == NULL)
    {
        return ERROR;
    }
    if (m_anim->IsPaused())
    {
        return PAUSED;
    }
    if (!m_targetAnim.empty())
    {
        return TRANSITIONING;
    }
    return PLAYING;
}

/*
================
Actor::GetPathToAnim

Looks for a chain under the current animation in the transitions of the named one, and returns NULL without one
================
*/
std::vector<std::string> *const Actor::GetPathToAnim(const std::string &name)
{
    // BUG: a missing name inserts a null pointer that is dereferenced before the chain lookup
    // BUG: LoadTransitionData files the chains under the starting animation and the target, so the two names are exchanged here
    std::map<std::string, std::vector<std::string> > &chains = m_transitions[name]->chains;
    std::map<std::string, std::vector<std::string> >::iterator itr;
    itr = chains.find(m_currentAnim);
    if (itr != chains.end())
    {
        return &itr->second;
    }
    return NULL;
}

/*
================
Actor::TransitionStep

Waits for the animation to finish unless its blend type is SNAP. Then moves to the next animation of the chain,
passing over the first, or to the target when there is no chain or it has ended.
================
*/
void Actor::TransitionStep()
{
    if (m_transitions[m_currentAnim]->blend_type == Actor::Transitions::SNAP || m_anim->HasFinished())
    {
        bool transitionComplete = true;
        if (m_chain != NULL)
        {
            ++m_chainPos;
            if (m_chainPos != m_chain->end())
            {
                m_currentAnim = *m_chainPos;
                transitionComplete = false;
            }
        }
        if (transitionComplete)
        {
            m_currentAnim = m_targetAnim;
            m_targetAnim.clear();
        }
        m_anim->ShiftAnimation(m_currentAnim);
    }
}

/*
================
Actor::LoadTransitionData

Loads one animation's blend mode and transition chains from the Lua table on top of the stack
================
*/
void Actor::LoadTransitionData(LuaWrapper &lua)
{
    Actor::Transitions *trans = new Actor::Transitions;
    std::string animation(lua.GetStringField("animation"));
    std::string blend(lua.GetStringField("blend"));
    trans->blend_type = GetBlendTypeFromName(blend);
    if (lua.FieldExists("chains"))
    {
        lua.PushTableField("chains");
        int numFields = lua.TableSize();
        for (int i = 0; i < numFields; i++)
        {
            lua.PushTableIndex(i);
            LoadChainData(lua, *trans);
            lua.Pop();
        }
        // BUG: leaves the chains table on top, so the caller pops it in place of the transition
    }
    // BUG: discards out without storing trans in the map, leaking trans and leaving new entries null
    m_transitions[animation];
    std::pair<std::string, Actor::Transitions *> out;
    out.first = animation;
    out.second = trans;
}

/*
================
Actor::LoadChainData

Loads a target animation and its sequence of intermediate animations from the Lua table on top of the stack into trans
================
*/
void Actor::LoadChainData(LuaWrapper &lua, Actor::Transitions &trans)
{
    std::string target(lua.GetStringField("target"));
    std::string currentAnimName;
    std::vector<std::string> path;
    lua.PushTableField("path");
    int numFields = lua.TableSize();
    for (int i = 1; i <= numFields; i++)
    {
        currentAnimName = lua.GetStringArrayField(i);
        path.push_back(currentAnimName);
    }
    lua.Pop();
    trans.chains[target] = path;
}

/*
================
Actor::GetBlendTypeFromName

Converts a blend mode name ("snap" or "wait", case-insensitively) to its BLEND_TYPE value, or UNDEFINED if unrecognized
================
*/
const Actor::Transitions::BLEND_TYPE Actor::GetBlendTypeFromName(const std::string &name)
{
    std::string nameLower(name);
    for (std::string::iterator i = nameLower.begin(); i != nameLower.end(); ++i)
    {
        char c = *i;
        *i = tolower(c);
    }
    if (nameLower == "snap")
    {
        return Actor::Transitions::SNAP;
    }
    else if (nameLower == "wait")
    {
        return Actor::Transitions::WAIT;
    }
    return Actor::Transitions::UNDEFINED;
}
