// Syllable.h -- a lyric syllable drawn by the song renderer

#include "game.h"

namespace SongRenderer
{
/*
================
Syllable::Syllable
================
*/
inline Syllable::Syllable(const std::string &text)
    : m_text(text)
{
}

/*
================
Syllable::GetText
================
*/
inline std::string Syllable::GetText() const
{
    return m_text;
}
}
