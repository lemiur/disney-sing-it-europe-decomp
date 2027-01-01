// singit_io.cpp -- file and archive input, asset and script loading, and the loading screen

#include "game.h"
#include "zoeMath.h"

static float g_frameCount = 0.0f;
bool g_diskbuild = false;
static bool g_usingIndex = false;
static char *g_LoadingDisplayList = NULL;
static unsigned int maxTex = 0;
static const unsigned int DL_SIZE = 16384;
static zoeDisk::InputSource *g_input;

/*
================
IO_Init

Builds the chain of input sources (disc files, an aligned buffer, the archive), opens the archive and registers GetInputSourceFor with zoeDisk
================
*/
void IO_Init()
{
    g_input = NULL;
    g_input = new zoeDisk::ShellFileInputSource;
    g_input = new zoeDisk::AlignedBufferInputSource(0x10000, 64, *g_input);
    g_input = new zoeDisk::ArchiveInputSource(*g_input);
    zoePrintf("Opening archive\n");
    static_cast<zoeDisk::ArchiveInputSource *>(g_input)->OpenArchive("Archive", !g_diskbuild);
    zoePrintf("Archive open\n");
    ASSERT(249, g_input);
    zoeDisk::RegisterInputSourceCallback(GetInputSourceFor);
    zoePrintf("After IO Init:\n");
    HeapReport();
}

/*
================
GetInputSourceFor

Draws a frame of the loading screen, logs parts of the filename that are too long, and returns the active input source
================
*/
zoeDisk::InputSource &GetInputSourceFor(const std::string &drive, const std::string &file)
{
    LoadingScreen::GetInstance()->Render();
    AssertEightPointThree(file);
    zoeDisk::InputSource *input = NULL;
    input = g_input;
    ASSERT(272, input);
    return *input;
}

/*
================
GetInputSourceFor

Returns the active input source for a file without a drive prefix
================
*/
zoeDisk::InputSource &GetInputSourceFor(const std::string &file)
{
    std::string drive("");
    zoeDisk::InputSource &in = GetInputSourceFor(drive, file);
    return in;
}

/*
================
AssertEightPointThree

Logs each part in front of a '/', '.' or '\\' that is longer than eight characters
================
*/
void AssertEightPointThree(const std::string &filename)
{
    std::string remainder(filename);
    while (true)
    {
        unsigned int pos = remainder.find_first_of("/.\\");
        bool found = pos != std::string::npos;
        if (!found)
        {
            break;
        }
        bool ok = pos < 9;
        if (!ok)
        {
            std::string part = remainder.substr(0, pos);
            zoePrintf("\n\nError in filename '%s'\n", filename.c_str());
            zoePrintf("Part '%s' is over 8 characters\n", part.c_str());
            zoePrintf("(found separator at %d)\n", pos);
        }
        bool DO_WE_CARE = false;
        if (DO_WE_CARE)
        {
            ASSERT(309, ok);
        }
        remainder = remainder.substr(pos + 1);
    }
}

/*
================
DiskBuild
================
*/
bool DiskBuild()
{
    return g_diskbuild;
}

/*
================
LoadTexture

Reads a texture file into asset memory and returns its graphics texture reference
================
*/
unsigned int LoadTexture(const std::string &filename)
{
    zoeDisk::Loader l(filename);
    unsigned int size = l.Remaining();
    char *buf = NULL;
    buf = (char *) AllocateAssetMemory(size);
    ASSERT(338, buf);
    memset(buf, 0, size);
    l.Read(buf, size);
    unsigned int t = zoeGlCreateTextureRef(buf, size);
    return t;
}

/*
================
FileExists

Returns whether a file exists in the active input source
================
*/
bool FileExists(const std::string &filename)
{
    bool exists = g_input->Exists(filename);
    return exists;
}

/*
================
LoadLua

Reads a Lua script file from disk into a temporary buffer and loads it into the given wrapper
================
*/
void LoadLua(LuaWrapper *luawrapper, const char *filename)
{
    zoeDisk::Loader l(filename);
    unsigned int size = l.Remaining();
    char *buf = new char[size + 1];
    ASSERT(364, buf);
    l.Read(buf, size);
    buf[size] = 0;
    luawrapper->LoadBuffer(buf, size, filename);
    // BUG: buf was allocated with new[] and should be freed with delete[]
    delete buf;
}

/*
================
LoadAnimationSets

Loads each animation set Lua script in the filename map, initializes its textures, and stores the set under the same key
================
*/
void LoadAnimationSets(const std::map<std::string, std::string> &fileNames, std::map<std::string, AnimationSet*> &outSetsMap)
{
    AnimationSet *currentAnimSet = NULL;
    std::map<std::string, std::string>::const_iterator itr;
    for (itr = fileNames.begin(); itr != fileNames.end(); ++itr)
    {
        LuaWrapper lua;
        LoadLua(&lua, itr->second.c_str());
        currentAnimSet = new AnimationSet;
        ASSERT(385, currentAnimSet);
        currentAnimSet->Load(*lua.GetLuaState());
        InitAnimationSet(*currentAnimSet);
        outSetsMap[itr->first] = currentAnimSet;
    }
}

/*
================
InitAnimationSet

Loads the textures that the animation set asks for and hands each one its texture
================
*/
void InitAnimationSet(AnimationSet &animSet)
{
    std::vector<std::pair<std::string, unsigned int *> > textureRqs = animSet.GetTextureRqList();
    std::vector<std::pair<std::string, unsigned int *> >::iterator itr;
    for (itr = textureRqs.begin(); itr != textureRqs.end(); ++itr)
    {
        unsigned int t = LoadTexture(itr->first.c_str());
        *itr->second = t;
    }
}

/*
================
ThisPlatformHalvesTextures

Returns true on PS2 to indicate that textures are halved in resolution on this platform
================
*/
bool ThisPlatformHalvesTextures()
{
    bool shrink = false;
    shrink = true;
    return shrink;
}

enum { DListSize = 4096 };

/*
================
LoadingScreen::LoadingScreen

Records whether the loading screen is permitted to run and starts it uninitialized and disabled
================
*/
LoadingScreen::LoadingScreen(bool allowed)
    : m_Allowed(allowed), m_Initialized(false), m_Enabled(false)
{
}

/*
================
LoadingScreen::~LoadingScreen

Releases the loading screen's textures and display list if they are still loaded
================
*/
LoadingScreen::~LoadingScreen()
{
    if (m_Initialized)
    {
        Done();
    }
}

/*
================
LoadingScreen::Init

If the screen is allowed, loads its background and animated icon textures and allocates its display list buffer
================
*/
void LoadingScreen::Init()
{
    if (m_Allowed)
    {
        m_BackgroundTex = LoadTexture("frontend/common/textures/LDSVicon/Loadback.tex");
        m_MainTex = LoadTexture("frontend/common/textures/LDSVicon/LoadIcon.tex");
        m_CurrTex = 0;
        char buf[256];
        for (int i = 0; i < 12; i++)
        {
            sprintf(buf, "frontend/common/textures/LDSVicon/LDSV%d.tex", i + 1);
            m_Tex[i] = LoadTexture(buf);
        }
        m_DisplayList = new char[DListSize];
        m_Initialized = true;
    }
}

/*
================
LoadingScreen::Done

Disables the loading screen, deletes its textures, and frees its display list buffer
================
*/
void LoadingScreen::Done()
{
    if (m_Initialized)
    {
        m_Initialized = false;
        m_Enabled = false;
        for (int i = 0; i < 12; i++)
        {
            unsigned int tex = m_Tex[i];
            zoeGlDeleteTextureRef(tex);
        }
        zoeGlDeleteTextureRef(m_MainTex);
        zoeGlDeleteTextureRef(m_BackgroundTex);
        delete[] m_DisplayList;
    }
}

/*
================
LoadingScreen::Enable

Turns on loading screen rendering when allowed; expects it to be initialized and currently disabled
================
*/
void LoadingScreen::Enable()
{
    if (m_Allowed)
    {
        ASSERT(507, m_Initialized && !m_Enabled);
        m_Enabled = true;
    }
}

/*
================
LoadingScreen::Disable
================
*/
void LoadingScreen::Disable()
{
    m_Enabled = false;
}

/*
================
LoadingScreen::Render

Draws one frame of the mirrored loading background and animated icon while enabled,
swapping buffers and advancing the animation frame. Also handles pending resets and ticks the timer.
================
*/
void LoadingScreen::Render()
{
    if (!m_Enabled)
    {
        return;
    }
    if (g_ResetState != SING_RESET_NONE)
    {
        SING_Reset(g_ResetState);
    }
    UpdateTimer();
    // BUG: vysc_num is never updated, so this VSync check never skips duplicate frames
    static unsigned int vysc_num = 0x0BEC20AB;
    unsigned int this_vysc_num = zoeGlDisplayGetVSyncCount();
    if (this_vysc_num == vysc_num)
    {
        return;
    }
    zoeGlStart(m_DisplayList, DListSize);
    zoeGlClear(3);
    const int blendMode = zoeGetBlendmode();
    zoeSetBlendmode(1);
    const int mode = zoeGlGetMatrixMode();
    zoeGlMatrixMode(3);
    zoeGlColor(0xFFFFFFFF);
    zoeGlPushMatrix();
    zoeGlTranslate(853.5f, 240.0f, 0.0f);
    zoeGlUpdateMatrix();
    zoeGlSetTexture(m_BackgroundTex);
    zoeGlDrawSpriteC(0.0f, 0.0f, 0.0f, 1707.0f, 480.0f);
    zoeGlPopMatrix();
    zoeGlUpdateMatrix();
    zoeGlPushMatrix();
    zoeGlTranslate(853.5f, 720.0f, 0.0f);
    zoeGlScaleXYZ(1.0f, -1.0f, 1.0f);
    zoeGlUpdateMatrix();
    zoeGlSetTexture(m_BackgroundTex);
    zoeGlDrawSpriteC(0.0f, 0.0f, 0.0f, 1707.0f, 480.0f);
    zoeGlPopMatrix();
    zoeGlUpdateMatrix();
    zoeGlPushMatrix();
    zoeGlTranslate(853.5f, 480.0f, 0.0f);
    zoeGlUpdateMatrix();
    zoeGlSetTexture(m_Tex[m_CurrTex]);
    zoeGlDrawSpriteC(0.0f, 0.0f, 0.0f, 200.0f, 200.0f);
    zoeGlSetTexture(m_MainTex);
    zoeGlDrawSpriteC(0.0f, 0.0f, 0.0f, 200.0f, 200.0f);
    zoeGlPopMatrix();
    zoeGlMatrixMode(mode);
    zoeGlUpdateMatrix();
    zoeSetBlendmode(blendMode);
    const unsigned int size = zoeGlEnd();
    ASSERT(679, size < DListSize);
    zoeGlSync();
    zoeGlDisplayWaitVSync();
    zoeGlDisplaySwapBuffers();
    zoeGlCallList(m_DisplayList, size);
    SwapDisplayList();
    m_CurrTex++;
    if (m_CurrTex == 12)
    {
        m_CurrTex = 0;
    }
}

/*
================
LoadingScreen::GetInstance

Returns the single global loading screen instance, creating it on first call
================
*/
LoadingScreen *LoadingScreen::GetInstance()
{
    static LoadingScreen gInstance(true);
    return &gInstance;
}
