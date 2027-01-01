// Page.cpp -- a page of song note bars and lyrics and the renderer that draws them

#include "game.h"
#include "zoeMath.h"

namespace SongRenderer
{
/*
================
Page::~Page

Clears the page's note bars and lyric lines and frees their storage
================
*/
Page::~Page()
{
    m_bars.clear();
    std::vector<Bar>(m_bars).swap(m_bars);
    m_lines.clear();
    std::vector<Line>(m_lines).swap(m_lines);
}

/*
================
PageRenderer::PageRenderer

Sets up the bar and line renderers for drawing song pages with the default note-bar textures
================
*/
PageRenderer::PageRenderer()
    : m_barRenderer(false)
{
}

/*
================
PageRenderer::Render

Draws a song page's note bars and lyrics for one player, placing the current page's
text on line 1 and the next page's text on line 2. The caller must ensure
page_num + 1 is in bounds when drawSecondLineOfText is true.
================
*/
void PageRenderer::Render(const std::vector<Page> &pages, const unsigned int page_num, unsigned int playerIdx,
    bool drawFirstLineOfText, bool drawSecondLineOfText, bool drawGraphicElements, const bool textOverlay)
{
    if (drawGraphicElements)
    {
        m_barRenderer.Render(pages[page_num].m_bars, playerIdx, 0, false, false);
    }
    if (drawFirstLineOfText)
    {
        m_lineRenderer.Render(pages[page_num].m_lines, playerIdx, 1, textOverlay);
    }
    if (drawSecondLineOfText)
    {
        m_lineRenderer.Render(pages[page_num + 1].m_lines, playerIdx, 2, textOverlay);
    }
}
}
