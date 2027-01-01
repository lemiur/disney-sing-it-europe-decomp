// Bar.h -- inline accessors of a bar drawn by the song renderer: place, size, and curved ends

#include "game.h"

namespace SongRenderer
{
/*
================
Bar::GetPosX
================
*/
inline float Bar::GetPosX() const
{
    return m_pos_x;
}

/*
================
Bar::GetPosY
================
*/
inline float Bar::GetPosY() const
{
    return m_pos_y;
}

/*
================
Bar::GetWidth
================
*/
inline float Bar::GetWidth() const
{
    return m_width;
}

/*
================
Bar::GetHeight
================
*/
inline float Bar::GetHeight() const
{
    return m_height;
}

/*
================
Bar::DrawStartCurve

Returns whether the start of the bar is drawn with a curve
================
*/
inline const bool Bar::DrawStartCurve() const
{
    return m_drawStartCurve;
}

/*
================
Bar::DrawEndCurve

Returns whether the end of the bar is drawn with a curve
================
*/
inline const bool Bar::DrawEndCurve() const
{
    return m_drawEndCurve;
}
}
