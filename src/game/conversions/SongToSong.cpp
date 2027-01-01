// SongToSong.cpp -- converts loaded song data into renderable pages, note bars and lyric lines

#include "game.h"
#include "zoeMath.h"

namespace SongRenderer
{
/*
================
SongConverter::ToRenderableSong

Converts a song's pages of notes and syllables into renderable bars and lyric lines.
Spoken pages keep their lyrics and omit note bars.
================
*/
void SongConverter::ToRenderableSong(const SongData::Song &data_song, Song *renderable_song, GameInput::DifficultyLevel level, const float lenience)
{
    ASSERT(24, renderable_song);

    SongData::Song data(data_song);

    std::vector<SongData::Page>::iterator it_page;
    for (it_page = data.m_pages.begin(); it_page != data.m_pages.end(); ++it_page)
    {
        Page page;

        if (!it_page->GetSpoken())
        {
            std::vector<SongData::Note>::const_iterator it;
            for (it = it_page->m_notes.begin(); it != it_page->m_notes.end(); ++it)
            {
                Bar bar = ToRenderableBar(
                    *it,
                    it_page->GetStartTime(),
                    it_page->GetPageTime(),
                    data.GetLowestNote(),
                    data.GetHighestNote(),
                    level,
                    lenience);
                page.m_bars.push_back(bar);
            }
        }

        Line line;

        std::vector<SongData::Syllable>::iterator it_Syllable;
        for (it_Syllable = it_page->m_syllables.begin(); it_Syllable != it_page->m_syllables.end(); ++it_Syllable)
        {
            Syllable syllable(it_Syllable->GetText());
            line.m_syllables.push_back(syllable);
        }

        line.PreBuildText();
        page.m_lines.push_back(line);

        renderable_song->m_pages.push_back(page);
    }
}

/*
================
SongConverter::ToRenderableBar

Converts a single note into a screen-space bar positioned across the backplate by time and pitch.
Bar thickness narrows with higher difficulty, and notes outside the song's range are placed off-screen.
================
*/
Bar SongConverter::ToRenderableBar(
    const SongData::Note &note,
    const float pageStartTime,
    const float pageLength,
    const unsigned int lowestNote,
    const unsigned int highestNote,
    GameInput::DifficultyLevel level,
    const float lenience)
{
    Backplate *BBp = Frontend::SingItGameScreen::GetBarBackplate(0);
    const float barWidth = BBp->GetBarWidth() * 0.9f;
    const float barHeight = BBp->GetBarHeight();

    float startTime = note.GetStartTime() - pageStartTime;
    float endTime = note.GetEndTime() - pageStartTime;
    float timeLength = endTime - startTime;

    float pos_x = startTime / pageLength;
    pos_x *= barWidth;

    float pos_y = -10000.0f;
    GameSkin *skin = Frontend::g_FE->GetGameSkin();
    unsigned int noteID = note.GetNote();
    const float ballDiameter = skin->GetCaret(0).m_ball_diameter;
    const unsigned int rangeTop = highestNote + lenience;
    const unsigned int rangeBottom = lowestNote - lenience;
    const float noteScaler = barHeight / (rangeTop - rangeBottom);
    if (noteID >= lowestNote && noteID <= highestNote)
    {
        noteID -= rangeBottom;
        float note_scaled = noteID;
        note_scaled *= noteScaler;
        pos_y = barHeight - note_scaled;
    }

    float width = (timeLength / pageLength) * barWidth;

    float height = 64.0f;
    switch (level)
    {
    case GameInput::kEasy:
        height = 64.0f;
        break;
    case GameInput::kMedium:
        height = 54.0f;
        break;
    case GameInput::kHard:
        height = 44.0f;
        break;
    }

    const float barEndOffset = 13.0f;
    return Bar(pos_x - barEndOffset, pos_y, width + barEndOffset * 2.0f, height, note.CloseToTargetStart(), note.CloseToTargetEnd());
}
}
