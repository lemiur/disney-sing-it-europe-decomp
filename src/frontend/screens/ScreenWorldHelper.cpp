// ScreenWorldHelper.cpp -- owns a screen's glScene world and runs its Lua scripts

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
static void PopulateAndStart(glScene::Factory &factory, const std::string &name);
static void Populate(glScene::Factory &f, const std::string &name);
static void RunScript(glScene::World &w, const std::string &name);
static bool IsRunning(glScene::World &w, const std::string &name);
static void StopScript(glScene::World &w, const std::string &name);

/*
================
ScreenWorldHelper::ScreenWorldHelper

Binds the helper to the front end with no world loaded yet
================
*/
ScreenWorldHelper::ScreenWorldHelper(Frontend &f)
    : m_world(NULL), m_fe(f), m_worldAge(0)
{
    ASSERT(29, & f);
}

/*
================
ScreenWorldHelper::~ScreenWorldHelper

Frees the scene world if the screen has not already exited
================
*/
ScreenWorldHelper::~ScreenWorldHelper()
{
    if (m_world != NULL)
    {
        delete m_world;
        m_world = NULL;
    }
}

/*
================
ScreenWorldHelper::Update

Advances the scene world by the elapsed time when it is loaded
================
*/
void ScreenWorldHelper::Update(float dt)
{
    if (m_world != NULL)
    {
        m_world->Update(dt);
    }
}

/*
================
ScreenWorldHelper::Render

Draws the scene world when it is loaded
================
*/
void ScreenWorldHelper::Render()
{
    if (m_world != NULL)
    {
        m_world->Render();
    }
}

/*
================
ScreenWorldHelper::OnEnter

Replaces the world, loads the scripts, queues background and OnEnter, and fills in localised text
================
*/
void ScreenWorldHelper::OnEnter()
{
    OnExit();
    AssertNoWorld();
    m_world = new glScene::World;
    m_worldAge = zoeGlDisplayGetVSyncCount();
    glScene::Factory factory(*m_world);
    FrontendAddWorlds(factory.m_resolveWorlds, m_fe);
    PopulateAndStart(factory, m_scriptName);
    Language::SetupComponentsString(m_world->m_components);
}

/*
================
ScreenWorldHelper::AssertNoWorld

Logs the frame numbers and asserts if a previous scene world is still alive
================
*/
void ScreenWorldHelper::AssertNoWorld() const
{
    if (m_world != NULL)
    {
        zoePrintf("\n\nERROR:\n");
        zoePrintf("Previous world created on frame %d\n", m_worldAge);
        unsigned int now = zoeGlDisplayGetVSyncCount();
        zoePrintf("Asking for a new world on frame %d\n", now);
        zoePrintf("\n\n Check the screen that you are going into.\n");
        zoePrintf("It is failing to call Screen::OnExit\n");
    }
    ASSERT(89, !m_world);
}

/*
================
ScreenWorldHelper::OnExit

Destroys the screen's scene world and clears the pointer
================
*/
void ScreenWorldHelper::OnExit()
{
    if (m_world != NULL)
    {
        delete m_world;
        m_world = NULL;
    }
}

/*
================
ScreenWorldHelper::OnActive
================
*/
void ScreenWorldHelper::OnActive()
{
}

/*
================
ScreenWorldHelper::OnDeactive

Runs the scene's OnExit script when the screen leaves focus
================
*/
void ScreenWorldHelper::OnDeactive()
{
    if (m_world != NULL)
    {
        RunScript(*m_world, "OnExit");
    }
}

/*
================
ScreenWorldHelper::RunGlSceneScript
================
*/
void ScreenWorldHelper::RunGlSceneScript(const std::string &name)
{
    RunScript(*m_world, name);
}

/*
================
ScreenWorldHelper::StopGlSceneScript
================
*/
void ScreenWorldHelper::StopGlSceneScript(const std::string &name)
{
    StopScript(*m_world, name);
}

/*
================
ScreenWorldHelper::IsRunningScript
================
*/
bool ScreenWorldHelper::IsRunningScript(const std::string &name)
{
    return IsRunning(*m_world, name);
}

/*
================
PopulateAndStart

Loads the shared script and the screen's script into the world, then queues background and OnEnter
================
*/
static void PopulateAndStart(glScene::Factory &factory, const std::string &name)
{
    Populate(factory, "scripts/shared.lua");
    Populate(factory, name);
    glScene::World &world = factory.m_world;
    RunScript(world, "background");
    RunScript(world, "OnEnter");
}

/*
================
Populate

Finds a Lua script resource by name across the resolve worlds and loads it through the factory
================
*/
static void Populate(glScene::Factory &f, const std::string &name)
{
    if (!name.empty())
    {
        glScene::Component *cmp = glScene::WorldListFindComponent(f.m_resolveWorlds, name);
        if (cmp == NULL)
        {
            zoePrintf("Can't find '%s'\n", name.c_str());
        }
        ASSERT(154, cmp);
        glScene::UserDataResource *udr = dynamic_cast<glScene::UserDataResource *>(cmp);
        if (udr == NULL)
        {
            zoePrintf("Component '%s' is not a UserData\n", name.c_str());
        }
        ASSERT(163, udr);
        glScene::FactoryLoadUserData(f, *udr);
    }
}

/*
================
RunScript

Queues a named command in the world to run if it exists
================
*/
static void RunScript(glScene::World &w, const std::string &name)
{
    glScene::Command *cmd = glScene::CmdListFindByName(w.m_commands, name);
    if (cmd != NULL)
    {
        w.m_runningCommands.push_back(cmd);
    }
}

/*
================
IsRunning

Returns whether the named command in the world is currently running
================
*/
static bool IsRunning(glScene::World &w, const std::string &name)
{
    glScene::Command *cmd = glScene::CmdListFindByName(w.m_commands, name);
    if (cmd != NULL)
    {
        return cmd->IsRunning();
    }
    return false;
}

/*
================
StopScript

Finishes a running command in the world and removes it from the running list
================
*/
static void StopScript(glScene::World &w, const std::string &name)
{
    glScene::Command *cmd = glScene::CmdListFindByName(w.m_runningCommands, name);
    if (cmd != NULL)
    {
        if (cmd->IsRunning())
        {
            cmd->Finish();
            std::list<glScene::Command*>::iterator it;
            for (it = w.m_runningCommands.begin(); it != w.m_runningCommands.end(); ++it)
            {
                if (*it == cmd)
                {
                    w.m_runningCommands.erase(it);
                    break;
                }
            }
        }
    }
}
}
