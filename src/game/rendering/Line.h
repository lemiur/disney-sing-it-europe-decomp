// Line.h -- a lyric line of a song and its pre-built text

#include "game.h"

namespace SongRenderer
{
/*
================
Line::GetPreBuiltText
================
*/
inline const std::string &Line::GetPreBuiltText() const
{
    return m_PreBuiltText;
}
}
