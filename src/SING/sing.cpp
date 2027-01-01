// sing.cpp -- game lifecycle: subsystem startup and shutdown, per-frame update and rendering

#include "game.h"
#include "zoeMath.h"
#include "MatrixOperations.h"

eResetState g_ResetState = SING_RESET_NONE;
static void MemoryReport();
static void StartRender();
static void EndRender();
static void WaitForVSync30();
static void DrawSafeZone();
static void RenderStats();

/*
================
SING_Init

Exercises the allocator and a vector before starting game services and loading the front end
================
*/
void SING_Init()
{
    zoePrintf("SING_Init\n");
    zoePrintf("operator new startup\n");
    int *i = new int;
    delete i;
    {
        zoePrintf("STL startup\n");
        std::vector<int> v;
        v.push_back(1);
    }
    zoePrintf("Asset memory\n");
    InitAssetMemory();
    zoePrintf("Display lists\n");
    InitDisplayLists();
    zoePrintf("GL\n");
    InitGL();
    InitFonts();
    zoePrintf("io\n");
    IO_Init();
    LoadingScreen::GetInstance()->Init();
    zoePrintf("sound\n");
    StaticSingleton<Audio::SoundInterface>::Instance().InitSound();
    zoePrintf("Video system\n");
    HeapReport();
    InitVideoSystem();
    zoePrintf("fourier\n");
    Audio::InitNewMicFactory();
    Audio::InitHoldingBuffers();
    StaticSingleton<Fourier>::Instance().Init();
    zoePrintf("Midi note info\n");
    HeapReport();
    StaticSingleton<MidiInfo>::Instance().Init();
    zoePrintf("fonts, language\n");
    HeapReport();
    LoadButtonGraphics();
    ScreenTerminal::Init();
    const bool PRINT_TO_SCREEN = false;
    Language::Init();
    zoePrintf("MemCard\n");
    MemCard::Init();
    zoePrintf("pads\n");
    HeapReport();
    InitPads();
    zoePrintf("timer\n");
    InitTimer();
    zoePrintf("profiler\n");
    InitProfiler();
    zoePrintf("config\n");
    LoadConfig();
    zoePrintf("frontend\n");
    Frontend::Init();
}

/*
================
SING_Destroy

Shuts down the game's subsystems and frees the loading screen
================
*/
void SING_Destroy()
{
    zoePrintf("Destroy Pads...\n");
    DestroyPads();
    zoePrintf("DeInit Fourier...\n");
    StaticSingleton<Fourier>::Instance().DeInit();
    zoePrintf("DeInit MidiInfo...\n");
    StaticSingleton<MidiInfo>::Instance().DeInit();
    zoePrintf("Destroy Sound...\n");
    StaticSingleton<Audio::SoundInterface>::Instance().DestroySound();
    zoePrintf("Destroy Frontend...\n");
    Frontend::Destroy();
    zoePrintf("Destroy VideoSystem...\n");
    DestroyVideoSystem();
    zoePrintf("Removing loading screen from memory...\n");
    LoadingScreen::GetInstance()->Done();
}

/*
================
SING_Pause
================
*/
void SING_Pause()
{
    Frontend::g_FE->Pause();
}

/*
================
SING_Resume
================
*/
void SING_Resume()
{
    Frontend::g_FE->Resume();
}

/*
================
SING_Reset

Placeholder for resetting the game to a requested state; currently does nothing
================
*/
void SING_Reset(eResetState state)
{
}

/*
================
UpdateTimer

Ticks the timer whenever the VSync count is nonzero
================
*/
void UpdateTimer()
{
    static unsigned int vysc_num = 0;
    unsigned int this_vysc_num = zoeGlDisplayGetVSyncCount();
    // BUG: vysc_num is never updated, so TickTimer() runs on every call once the first VSync passes
    if (this_vysc_num != vysc_num)
    {
        TickTimer();
    }
}

/*
================
SING_Update

Calls the reset stub if requested, then profiles the frame update and optional memory report
================
*/
void SING_Update()
{
    if (g_ResetState != SING_RESET_NONE)
    {
        SING_Reset(g_ResetState);
    }
    float elapsed = GetPrevFrameTime();
    StartProfilerSegment(0xFF0000FF);
    UpdateTimer();
    zoeMC::Update(elapsed);
    UpdatePads();
    UpdateVideoSystem();
    Frontend::Update();
    StaticSingleton<Audio::SoundInterface>::Instance().UpdateSound();
    MemoryReport();
    EndProfilerSegment();
}

/*
================
MemoryReport

When enabled, prints heap usage and remaining asset memory every 31 frames
================
*/
static void MemoryReport()
{
    static bool enabled = false;
    static int counter = 0;
    if (!enabled)
    {
        return;
    }
    counter++;
    if (counter >= 31)
    {
        HeapReport();
        unsigned int asset = AssetMemoryRemaining();
        zoePrintf("%d bytes asset memory remaining\n", asset);
        counter = 0;
    }
}

/*
================
SING_Render

Renders a complete frame of the front end inside a profiled display list
================
*/
void SING_Render()
{
    StartRender();
    StartProfilerSegment(0x00FF00FF);
    Frontend::Render();
    EndProfilerSegment();
    EndRender();
}

/*
================
StartRender

Begins recording the current display list, clears the buffers and selects blend mode 1
================
*/
static void StartRender()
{
    void *list = GetDisplayList();
    unsigned int size = GetDisplayListSize();
    zoeGlStart(list, size);
    zoeGlClear(3);
    zoeSetBlendmode(1);
}

/*
================
EndRender

Finishes the overlays and display list. Waits for VSync pacing and swaps buffers before submitting the list and switching lists.
================
*/
static void EndRender()
{
    if (g_DrawSafeZone)
    {
        DrawSafeZone();
    }
    EndProfilerFrame();
    if (g_DrawProfiler)
    {
        PushOrthographicMatrix(0.0f, 1.0f, 0.75f, 0.0f, -1.0f, 1.0f);
        RenderProfiler(1.0f);
        PopProjectionMatrix();
    }
    ScreenTerminal::Render();
    unsigned int size = zoeGlEnd();
    ASSERT(684, size < GetDisplayListSize());
    zoeGlSync();
    WaitForVSync30();
    zoeGlDisplaySwapBuffers();
    StartProfilerFrame();
    void *list = GetDisplayList();
    zoeGlCallList(list, size);
    SwapDisplayList();
}

/*
================
WaitForVSync30

Targets two VSyncs after the last sampled count. Waits at most three times and warns if no wait was needed.
================
*/
static void WaitForVSync30()
{
    static unsigned int lastVsyncCounter = 0;
    unsigned int targetCount = lastVsyncCounter + 2;
    int waits = 0;
    unsigned int thisVSyncCount;
    do
    {
        thisVSyncCount = zoeGlDisplayGetVSyncCount();
        if (thisVSyncCount >= targetCount)
        {
            break;
        }
        zoeGlDisplayWaitVSync();
        waits++;
    }
    while (waits < 3);
    if (waits == 0)
    {
        zoePrintf("Warning: had to tear to maintain 30\n");
    }
    lastVsyncCounter = thisVSyncCount;
}

/*
================
DrawSafeZone

Draws red strips along each edge, leaving the central 85% of each dimension clear
================
*/
static void DrawSafeZone()
{
    static const float x_visible_percentage = 0.85f;
    static const float y_visible_percentage = 0.85f;
    static const float x_range = (1.0f - x_visible_percentage) / 2.0f;
    static const float y_range = (1.0f - y_visible_percentage) / 2.0f;
    int prev = zoeGlGetMatrixMode();
    zoeGlMatrixMode(1);
    zoeGlPushMatrix();
    zoeGlLoadIdentity();
    zoeGlOrtho(0.0f, 1.0f, 1.0f, 0.0f, 1.0f, -1.0f);
    zoeGlUpdateMatrix();
    zoeGlMatrixMode(prev);
    unsigned int prev_color = zoeGlGetColor();
    zoeGlColor(0xFF000099);
    zoeGlDrawQuadTL(0.0f, 0.0f, 0.0f, 1.0f, y_range);
    zoeGlDrawQuadTL(0.0f, 0.0f, 0.0f, x_range, 1.0f);
    zoeGlDrawQuadTL(1.0f - x_range, 0.0f, 0.0f, x_range, 1.0f);
    zoeGlDrawQuadTL(0.0f, 1.0f - y_range, 0.0f, 1.0f, y_range);
    zoeGlColor(prev_color);
    prev = zoeGlGetMatrixMode();
    zoeGlMatrixMode(1);
    zoeGlPopMatrix();
    zoeGlUpdateMatrix();
    zoeGlMatrixMode(prev);
}

/*
================
RenderStats

Placeholder for rendering debug statistics; currently does nothing
================
*/
static void RenderStats()
{
}

/*
================
MatrixTest

Draws a 50x50 green square orbiting at radius 100 around (640, 360) to test zoeMath::Matrix44 transforms
================
*/
static void MatrixTest()
{
    zoeMath::Matrix44 m;
    m.Identity();
    m.Translate(640.0f, 360.0f, 0.0f);
    static float ang = 0.0f;
    m.RotateZ(ang);
    m.Translate(0.0f, 100.0f, 0.0f);
    static float speed = 0.10471975f;
    ang += speed;
    while (ang > 2.0 * 3.14159265358979323846)
    {
        ang -= 2.0 * 3.14159265358979323846;
    }
    zoeMath::vector3 pos = m.GetTranslation();
    int w = 50;
    int h = w;
    zoeGlColor(0x00FF00FF);
    zoeGlDrawQuadTL(pos.GetX(), pos.GetY(), pos.GetZ(), w, h);
}
