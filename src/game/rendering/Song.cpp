// Song.cpp -- a song's pages of bars and lyrics and the renderer that draws them

#include "game.h"
#include "zoeMath.h"

static unsigned int RED = RED_MASK | ALPHA_MASK;
static unsigned int BLUE = BLUE_MASK | ALPHA_MASK;
static unsigned int GREEN = GREEN_MASK | ALPHA_MASK;

namespace SongRenderer
{
/*
================
Song::Song
================
*/
Song::Song()
{
}

/*
================
Song::~Song

Clears the song's pages and releases their storage
================
*/
Song::~Song()
{
    m_pages.clear();
    std::vector<Page>(m_pages).swap(m_pages);
}

/*
================
Song_Renderer::Song_Renderer
================
*/
Song_Renderer::Song_Renderer()
{
}

/*
================
Song_Renderer::Render

Draws the requested parts of a page and optionally the next page's lyrics.
The boolean flags choose which lyric lines, graphics, and text overlay to show.
================
*/
void Song_Renderer::Render(const Song &song, unsigned int page_num, unsigned int playerIdx,
    bool drawFirstLineOfText, bool drawSecondLineOfText, bool drawGraphicElements, const bool textOverlay)
{
    m_pageRenderer.Render(song.m_pages, page_num, playerIdx, drawFirstLineOfText, drawSecondLineOfText, drawGraphicElements, textOverlay);
}
}
