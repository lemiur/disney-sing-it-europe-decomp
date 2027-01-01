// FrontendSkin.cpp -- loading frontend skin assets and scene worlds

#include "game.h"
#include "zoeMath.h"

namespace Data
{
static void LoadScript(const std::string &dir, glScene::World &world);
static void PostLoadScript(glScene::World &w);
static void ShrinkFonts(std::list<glScene::Component*> &components);

/*
================
LoadFrontendSkin

Loads the assets listed in a frontend skin's index file into the asset map
================
*/
void LoadFrontendSkin(const FrontendSkin &skin, std::map<std::string, Asset> &into)
{
    std::string path("");
    path += skin.GetRoot() + "/";
    std::string indexFilename = path + "index";
    LoadAssetsFromIndex(indexFilename, into);
}

/*
================
LoadFrontendSkinWorld

Loads a frontend skin's scene world from its root directory
================
*/
void LoadFrontendSkinWorld(const FrontendSkin &skin, glScene::World &world)
{
    const std::string &dir = skin.GetRoot();
    LoadFrontendSkinWorld(dir, world);
}

/*
================
LoadFrontendSkinWorld

Builds a frontend scene world by running its Lua script, applying platform adjustments, and loading its resources
================
*/
void LoadFrontendSkinWorld(const std::string &dir, glScene::World &world)
{
    LoadScript(dir, world);
    PostLoadScript(world);
    zoePrintf("Loaded Script OK.  Loading resources\n");
    LoadWorldResources(world, dir);
}

/*
================
LoadScript

Reads world.lua from the skin directory and builds the scene world through a scene factory
================
*/
static void LoadScript(const std::string &dir, glScene::World &world)
{
    std::string index = dir + "/world.lua";
    zoeDisk::Loader l(index);
    unsigned int size = l.Remaining();
    zoePrintf("%d bytes\n", size);
    std::vector<char> vec;
    vec.resize(size + 1);
    char *buf = &vec[0];
    memset(buf, 0, size + 1);
    unsigned int read = l.Read(buf, size);
    ASSERT(69, size == read);
    glScene::Factory f(world);
    f.Load(buf, size);
}

/*
================
PostLoadScript

Adjusts loaded scene components for platforms that load textures at half resolution
================
*/
static void PostLoadScript(glScene::World &w)
{
    if (ThisPlatformHalvesTextures())
    {
        ShrinkFonts(w.m_components);
    }
}

/*
================
ShrinkFonts

Sets the texture scale of every font component in the list to half size
================
*/
static void ShrinkFonts(std::list<glScene::Component*> &components)
{
    std::list<glScene::Component*>::iterator it = components.begin();
    while (it != components.end())
    {
        glScene::Component *cmp = *it;
        ++it;
        glScene::Font *font = dynamic_cast<glScene::Font *>(cmp);
        if (font != NULL)
        {
            zoePrintf("setting texture scale on '%s'\n", font->m_name.c_str());
            const float HALF_SIZE = 0.5f;
            font->m_textureScale = HALF_SIZE;
        }
    }
}
}
