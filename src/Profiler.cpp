// Profiler.cpp -- on-screen frame profiler bars and disabled text timers

#include "game.h"

static int g_index = 0;
static float g_y = 0.0625f;
static float g_z = 0.0f;
static float g_h = 0.020833332f;
static unsigned int g_timer_idx = 0;
static const int MAX_PROFILE_SEGMENTS = 200;
static const int MAX_NESTED_SEGMENTS = 50;
static const bool TEXT_PROFILER_ACTIVATED = false;
static const unsigned int TEXT_TIMER_DEPTH = 16;
static unsigned int g_frameStart;
static int g_stackp;
static ProfileSegment g_list[MAX_PROFILE_SEGMENTS];
static ProfileSegment *g_stack[MAX_NESTED_SEGMENTS];
static unsigned int g_timers[TEXT_TIMER_DEPTH];
static void RenderSegment(const ProfileSegment *p, float frameWidth);
static void StackPush(ProfileSegment *p);
static ProfileSegment *StackPop();
static float FrameFraction(unsigned int x);

/*
================
InitProfiler

Does nothing
================
*/
void InitProfiler()
{
}

/*
================
StartProfilerFrame

Resets the segment count and stack depth and records the frame start time
================
*/
void StartProfilerFrame()
{
    g_index = 0;
    g_stackp = 0;
    g_frameStart = GetCurrentTimeMicro();
}

/*
================
StartProfilerSegment

Begins a timed segment at the current nesting depth with the given colour (alpha forced to 0x80) and pushes it onto the stack
================
*/
void StartProfilerSegment(unsigned int color)
{
    unsigned int now = GetCurrentTimeMicro();
    ASSERT(74, g_index < MAX_PROFILE_SEGMENTS);
    ProfileSegment *p = &g_list[g_index];
    g_index++;
    p->m_start = now;
    p->m_col = (color & 0xffffff00) | 0x80;
    p->m_stackLevel = g_stackp;
    StackPush(p);
}

/*
================
EndProfilerSegment

Pops the innermost active profiler segment and records its end time
================
*/
void EndProfilerSegment()
{
    unsigned int now = GetCurrentTimeMicro();
    ProfileSegment *p = StackPop();
    ASSERT(94, p);
    if (p != NULL)
    {
        p->m_end = now;
    }
}

/*
================
ScopedProfilerSegment::ScopedProfilerSegment

Starts a profiler segment with the given colour for the current scope
================
*/
ScopedProfilerSegment::ScopedProfilerSegment(unsigned int col)
{
    StartProfilerSegment(col);
}

/*
================
ScopedProfilerSegment::~ScopedProfilerSegment

Ends the profiler segment when the guard leaves scope
================
*/
ScopedProfilerSegment::~ScopedProfilerSegment()
{
    EndProfilerSegment();
}

/*
================
EndProfilerFrame

Closes any profiler segments still open on the stack at the end of the frame
================
*/
void EndProfilerFrame()
{
    while (g_stackp > 0)
    {
        EndProfilerSegment();
    }
}

/*
================
RenderProfiler

Draws a bar for every profiler segment recorded in the current frame, scaled to the given frame width
================
*/
void RenderProfiler(float width)
{
    for (int i = 0; i < g_index; i++)
    {
        ProfileSegment *p = &g_list[i];
        RenderSegment(p, width);
    }
}

/*
================
RenderSegment

Draws one profiler segment as a coloured rectangle positioned by its start offset, duration, and nesting level, preserving the draw colour
================
*/
static void RenderSegment(const ProfileSegment *p, float frameWidth)
{
    unsigned int delay = p->m_start - g_frameStart;
    float left = FrameFraction(delay) * frameWidth;
    unsigned int duration = p->m_end - p->m_start;
    float pWidth = FrameFraction(duration) * frameWidth;
    float right = left + pWidth;
    unsigned int oldColour = zoeGlGetColor();
    zoeGlColor(p->m_col);
    zoeGlDrawQuadTL(left, p->m_stackLevel * 0.02f + g_y, g_z, pWidth, g_h);
    zoeGlColor(oldColour);
}

/*
================
StackPush

Pushes an active profiler segment onto the nesting stack
================
*/
static void StackPush(ProfileSegment *p)
{
    ASSERT(157, g_stackp < MAX_NESTED_SEGMENTS);
    g_stack[g_stackp] = p;
    g_stackp++;
}

/*
================
StackPop

Pops and returns the innermost active profiler segment from the nesting stack
================
*/
static ProfileSegment *StackPop()
{
    g_stackp--;
    ASSERT(166, g_stackp >= 0);
    ProfileSegment *p = g_stack[g_stackp];
    return p;
}

/*
================
FrameFraction

Converts a duration in microseconds into a fraction of one 30 fps frame
================
*/
static float FrameFraction(unsigned int x)
{
    const float FPS = 30.0f;
    const float ONE_FRAME_MICROS = 33333.33f;
    float f = x / ONE_FRAME_MICROS;
    return f;
}

/*
================
TextProfilerStartTimer

Does nothing while text profiling is disabled
================
*/
void TextProfilerStartTimer()
{
}

/*
================
TextProfilerStopTimer

Does nothing while text profiling is disabled
================
*/
void TextProfilerStopTimer(const char *timerName)
{
}
