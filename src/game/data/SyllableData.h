// SyllableData.h -- text of a single lyric syllable in song data

#include "game.h"

namespace SongData
{
/*
================
Syllable::Syllable

Creates a syllable with its lyric text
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

