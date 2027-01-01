// TextMenuItem.cpp -- a menu entry drawn as text with focus colour and flag overrides

#include "game.h"

static unsigned int RED = Frontend::RED_MASK | Frontend::ALPHA_MASK;

namespace Frontend
{
/*
================
TextMenuItem::TextMenuItem

Creates an empty white text item at font size 30 with no flags or focus overrides
================
*/
TextMenuItem::TextMenuItem()
    : m_flags(0), m_changeMask(0), m_changeBits(0), m_normalCol(WHITE), m_focusCol(WHITE)
{
    m_text = "";
    m_size = 30.0f;
}

/*
================
TextMenuItem::TextMenuItem

Creates a white text item with the given text and font flags at font size 30
================
*/
TextMenuItem::TextMenuItem(std::string &text, int fontFlags)
    : m_flags(fontFlags), m_changeMask(0), m_changeBits(0), m_normalCol(WHITE), m_focusCol(WHITE)
{
    m_text = text;
    m_size = 30.0f;
}

/*
================
TextMenuItem::TextMenuItem

Creates a white text item with the localised text for textKey, the given font flags, and the default font size
================
*/
TextMenuItem::TextMenuItem(int textKey, int fontFlags)
    : m_flags(fontFlags), m_changeMask(0), m_changeBits(0), m_normalCol(WHITE), m_focusCol(WHITE)
{
    zoeFont::Font f;
    m_text = Language::GetString(textKey);
    ASSERT(62, m_text != "");
    m_size = f.GetSize();
}

/*
================
TextMenuItem::~TextMenuItem
================
*/
TextMenuItem::~TextMenuItem()
{
}

/*
================
TextMenuItem::Update

Does nothing because text menu items do not animate on their own
================
*/
void TextMenuItem::Update(const float elapsed)
{
}

/*
================
TextMenuItem::Render

Draws the item's text in its box, which is scaled about its centre, with the focus colour and flag overrides when focused
================
*/
void TextMenuItem::Render() const
{
    float w = m_width * m_scale_x;
    float h = m_height * m_scale_y;
    float offset_w = (w - m_width) / 2.0f;
    float offset_h = (h - m_height) / 2.0f;
    float x = m_pos_x - offset_w;
    float y = m_pos_y - offset_h;
    zoeFont::Font f;
    unsigned int col = GetColour();
    f.SetColor(col);
    f.SetSize(m_size);
    int flags = m_flags;
    if (HasFocus())
    {
        flags &= ~m_changeMask;
        flags |= m_changeBits;
    }
    zoeFont::PrintText(x, y, 0.0f, w, h, m_text.c_str(), f, flags);
}

/*
================
TextMenuItem::GetColour

Returns the focused colour when the item has focus, or the normal colour otherwise
================
*/
unsigned int TextMenuItem::GetColour() const
{
    unsigned int col = HasFocus() ? m_focusCol : m_normalCol;
    return col;
}

/*
================
TextMenuItem::SetText

Sets the item's text from the localised string for textKey
================
*/
void TextMenuItem::SetText(int textKey)
{
    m_text = Language::GetString(textKey);
}

/*
================
TextMenuItem::SetFocusFlags

Sets the mask of font flags to clear and the flag bits to apply while the item has focus
================
*/
void TextMenuItem::SetFocusFlags(int changeMask, int bits)
{
    m_changeMask = changeMask;
    m_changeBits = bits;
}

/*
================
TextMenuItem::SetColor

Sets the text colours used when the item is unfocused and when it has focus
================
*/
void TextMenuItem::SetColor(unsigned int normal, unsigned int focused)
{
    m_normalCol = normal;
    m_focusCol = focused;
}
}
