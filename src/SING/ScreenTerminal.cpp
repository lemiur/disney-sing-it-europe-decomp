// ScreenTerminal.cpp -- on-screen debug terminal that queues and renders recent lines of text

#include "game.h"

namespace ScreenTerminal
{
static unsigned int g_nest = 0;
static bool g_initted = false;
static const unsigned int MAX = 10;
}

static std::list<std::string> g_q;

namespace ScreenTerminal
{
static void RenderLine(const std::string &line, float &y);
static void RenderAndPresent();

/*
================
Add

Keeps up to MAX old lines before appending the new one. Ignores calls while adding or rendering.
================
*/
void Add(const char *c_str)
{
    if (g_nest != 0)
    {
        return;
    }
    g_nest++;
    unsigned int num = g_q.size();
    if (num > MAX)
    {
        unsigned int remove = num - MAX;
        for (unsigned int i = 0; i < remove; i++)
        {
            g_q.pop_front();
        }
    }
    std::string s(c_str);
    g_q.push_back(s);
    g_nest--;
}

/*
================
GetLine

Returns the prefix before the first newline and removes just that prefix from s
================
*/
static std::string GetLine(std::string &s)
{
    std::string line;

    unsigned int index = s.find_first_of('\n');
    if (index == std::string::npos)
    {
        index = s.length();
    }

    line = s.substr(0, index);
    // A leading newline stays in s, so another call would return an empty string.
    s = s.substr(index);

    return line;
}

/*
================
Render

Draws all queued log lines down the screen when the terminal is initialised and not already running
================
*/
void Render()
{
    if (!g_initted)
    {
        return;
    }
    if (g_nest != 0)
    {
        return;
    }
    g_nest++;
    float y = 0.0f;
    std::list<std::string>::iterator it = g_q.begin();
    while (it != g_q.end())
    {
        RenderLine(*it, y);
        ++it;
    }
    g_nest--;
}

/*
================
RenderLine

Draws a single log line at the current vertical position y and advances y by the font's line height
================
*/
static void RenderLine(const std::string &line, float &y)
{
    ASSERT(97, &line);
    const float x = 300.0f;
    const float z = 0.0f;
    const float w = 10000.0f;
    const float h = 10000.0f;
    zoeFont::Font f;
    const char *str = line.c_str();
    zoeFont::PrintText(x, y, z, w, h, str, f, 0);
    y += f.NewlineHeight();
}

/*
================
Init
================
*/
void Init()
{
    g_initted = true;
}

/*
================
AddAndRender

Appends a line to the on-screen log and immediately draws and presents the terminal
================
*/
void AddAndRender(const char *line)
{
    Add(line);
    RenderAndPresent();
}

/*
================
RenderAndPresent

Clears the screen, renders the queued terminal lines into a display list, submits it, and swaps buffers
================
*/
static void RenderAndPresent()
{
    zoeGlSync();
    void *list = GetDisplayList();
    unsigned int size = GetDisplayListSize();
    zoeGlStart(list, size);
    zoeGlClear(3);
    Render();
    zoeGlEnd();
    zoeGlCallList(list, size);
    zoeGlSync();
    zoeGlDisplaySwapBuffers();
}
}
