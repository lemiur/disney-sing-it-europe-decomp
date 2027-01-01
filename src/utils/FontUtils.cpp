// FontUtils.cpp -- font initialization, button icon loading, and text styling helpers

#include "game.h"

static zoeFont::Typeface *g_typeface = NULL;
static unsigned int RED = RED_MASK | ALPHA_MASK;
static unsigned int BLUE = BLUE_MASK | ALPHA_MASK;
static unsigned int GREEN = GREEN_MASK | ALPHA_MASK;
static void MakeAllNumbersSameWidth(zoeFont::Typeface &typeface);
static std::string GetButtonFilename();
static void SetFlags(zoeFont::Page *page);
static zoeFont::Typeface *LoadTypefaceFromDisk(const std::string &prefix);
static zoeFont::Typeface *LoadTypefaceFromMem(const void *texmem, unsigned int texsize, const void *fntmem, unsigned int fntsize);
static bool ButtonCharacter(int c);

/*
================
InitFonts

Loads the built-in system font and initializes the text renderer with opaque white as the default color
================
*/
void InitFonts()
{
    zoeFont::Typeface *typeface = NULL;
    typeface = LoadTypefaceFromMem(system_font_tex_data, system_font_tex_len, system_font_fnt_data, system_font_fnt_len);
    ASSERT(49, typeface);
    MakeAllNumbersSameWidth(*typeface);
    g_typeface = typeface;
    bool half = ThisPlatformHalvesTextures();
    if (half)
    {
        typeface->m_pages->m_textureScale = 0.5f;
    }
    zoeFont::Init(*g_typeface);
    zoeFont::SetDefaultFontColor(0xFFFFFFFF);
}

/*
================
MakeAllNumbersSameWidth

Gives all digits ('0' to '9') the advance of the widest one and centres each within it, so that scores do not jitter
================
*/
static void MakeAllNumbersSameWidth(zoeFont::Typeface &typeface)
{
    float max = 0.0f;
    for (char c = '0'; c <= '9'; c++)
    {
        zoeFont::GlyphInfo *info = typeface.GetGlyphInfo(c);
        if (info != NULL && info->m_advance > max)
        {
            max = info->m_advance;
        }
    }
    for (char c = '0'; c <= '9'; c++)
    {
        zoeFont::GlyphInfo *info = typeface.GetGlyphInfo(c);
        info->m_advance = max;
        info->m_offsetX = (int) (max / 2.0f - info->m_width / 2.0f);
    }
}

/*
================
LoadButtonGraphics

Loads the controller button icon font from disk and appends its glyph page to the system typeface
================
*/
void LoadButtonGraphics()
{
    std::string filename = GetButtonFilename();
    zoeFont::Typeface *buttons = LoadTypefaceFromDisk(filename);
    zoeFont::Page *page = buttons->m_pages;
    ASSERT(91, page);
    page->m_scale = 2.0f;
    SetFlags(page);
    ASSERT(94, !page->m_next);
    buttons->m_pages = NULL;
    ASSERT(96, g_typeface);
    g_typeface->AddPage(page);
    delete buttons;
}

/*
================
GetButtonFilename

Returns the base asset path for the controller button icon font
================
*/
static std::string GetButtonFilename()
{
    std::string filename("fonts/buttons");
    return filename;
}

/*
================
SetFlags

Marks every glyph on a font page as always white, so that the button icons aren't drawn in the text's colour
================
*/
static void SetFlags(zoeFont::Page *page)
{
    zoeFont::GlyphSet *glyphs = page->m_glyphs;
    ASSERT(116, glyphs);
    unsigned int num = glyphs->m_num;
    for (unsigned int i = 0; i < num; i++)
    {
        zoeFont::GlyphInfo &g = glyphs->m_infos[i];
        g.m_flags |= zoeFont::GlyphInfo::ALWAYS_WHITE;
    }
}

/*
================
LoadTypefaceFromDisk

Reads a font's .tex and .fnt files from disk into temporary buffers and builds a typeface from them
================
*/
static zoeFont::Typeface *LoadTypefaceFromDisk(const std::string &prefix)
{
    char *texture_memory;
    unsigned int sizetex;
    char *font_memory;
    unsigned int sizefnt;

    {
        std::string filename = prefix + ".tex";
        zoeDisk::Loader l(filename);
        sizetex = l.Remaining();
        texture_memory = new char[sizetex];
        l.Read(texture_memory, sizetex);
    }
    {
        std::string filename = prefix + ".fnt";
        zoeDisk::Loader l(filename);
        sizefnt = l.Remaining();
        font_memory = new char[sizefnt];
        l.Read(font_memory, sizefnt);
    }

    zoeFont::Typeface *typeface = LoadTypefaceFromMem(texture_memory, sizetex, font_memory, sizefnt);

    // BUG: font_memory and texture_memory were allocated with new[] but are freed with delete instead of delete[]
    delete font_memory;
    font_memory = NULL;
    delete texture_memory;
    texture_memory = NULL;
    return typeface;
}

/*
================
LoadTypefaceFromMem

Constructs a single-page typeface from in-memory texture and font descriptor data
================
*/
static zoeFont::Typeface *LoadTypefaceFromMem(const void *texmem, unsigned int texsize, const void *fntmem, unsigned int fntsize)
{
    const void *mem = fntmem;
    zoeFont::TypefaceLoader tl(&mem);
    zoeFont::Typeface *typeface = tl.GetTypeface();
    zoeFont::PageLoader pl(&mem, texmem, texsize);
    zoeFont::Page *page = pl.GetPage();
    typeface->AddPage(page);
    return typeface;
}

/*
================
HeadingFont

Configures target with the standard heading font size and cream color
================
*/
void HeadingFont(zoeFont::Font &target)
{
    static float HEADING_SIZE = 50.0f;
    static unsigned int HEADING_COLOR = NICE_CREME;
    zoeFont::Font f;
    f.SetSize(HEADING_SIZE);
    f.SetColor(HEADING_COLOR);
    target = f;
}

/*
================
ShadowTest

Returns whether character c should be drawn with a drop shadow; button icons are excluded
================
*/
bool ShadowTest(int c)
{
    bool shadow = true;
    if (ButtonCharacter(c))
    {
        shadow = false;
    }
    return shadow;
}

/*
================
ButtonCharacter

Returns whether character c is U+E000 (where Unicode's private use area begins) or above, where the controller button icons are
================
*/
static bool ButtonCharacter(int c)
{
    const int PRIVATE_AREA_START = 0xE000;
    bool button = c >= PRIVATE_AREA_START;
    return button;
}
