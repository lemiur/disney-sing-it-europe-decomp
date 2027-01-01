// ZoeFont.h -- inline functions of the engine's font library

#ifndef ENGINE_ZOEFONT_H
#define ENGINE_ZOEFONT_H

#include "game.h"

namespace zoeFont
{

/*
================
Font::SetSize
================
*/
inline void Font::SetSize(float s)
{
    m_size = s;
}

/*
================
Font::GetSize
================
*/
inline float Font::GetSize() const
{
    return m_size;
}

/*
================
Font::SetColor
================
*/
inline void Font::SetColor(unsigned int col)
{
    m_col = col;
}

/*
================
Font::operator=

Copies the bytes because the reference member cannot be assigned
================
*/
inline Font &Font::operator=(const Font &other)
{
    memcpy(this, &other, sizeof(Font));

    return *this;
}

/*
================
PrintText
================
*/
inline void PrintText(float x, float y, float z, float w, float h, const char *text, const Font *f, int flags)
{
    PrintText(x, y, z, w, h, text, *f, flags);
}

/*
================
PageLoader::GetPage
================
*/
inline Page *PageLoader::GetPage() const
{
    return m_p;
}

/*
================
TypefaceLoader::GetTypeface
================
*/
inline Typeface *TypefaceLoader::GetTypeface() const
{
    return m_typeface;
}

}

#endif
