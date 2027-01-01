// Cursor.h -- inline methods of the on-screen cursor: pad number, visibility, and active state

#include "game.h"

/*
================
Cursor::SetPadNumber
================
*/
inline void Cursor::SetPadNumber(int num)
{
    m_PadNumber = num;
}

/*
================
Cursor::Show
================
*/
inline void Cursor::Show()
{
    SetHidden(false);
}

/*
================
Cursor::Hide
================
*/
inline void Cursor::Hide()
{
    SetHidden(true);
}

/*
================
Cursor::Enable
================
*/
inline void Cursor::Enable()
{
    SetActive(true);
}

/*
================
Cursor::Disable
================
*/
inline void Cursor::Disable()
{
    SetActive(false);
}
