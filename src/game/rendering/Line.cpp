// Line.cpp -- lyric lines of a song and their text renderer

#include "game.h"
#include "zoeMath.h"

namespace SongRenderer
{
const float LineRenderer::m_fontSizeSmall = 38.0f;
const float LineRenderer::m_fontSizeBig = 45.0f;
const unsigned int LineRenderer::m_fontColStandard;
const unsigned int LineRenderer::m_fontAlphaFull;
const unsigned int LineRenderer::m_fontAlphaFaded;
const float LineRenderer::m_fontPosP1L1 = 795.0f;
const float LineRenderer::m_fontPosP1L2 = 840.0f;
const float LineRenderer::m_fontPosP2L2 = 115.0f;
const float LineRenderer::m_fontPosP2L1 = 70.0f;
}

namespace SongRenderer
{
/*
================
Line::~Line

Clears the line's syllables and releases the vector's memory
================
*/
Line::~Line()
{
    m_syllables.clear();
    std::vector<Syllable>(m_syllables).swap(m_syllables);
}

/*
================
Line::PreBuildText

Joins all syllables of the line into the cached lyric string
================
*/
void Line::PreBuildText()
{
    m_PreBuiltText = GenerateStringToIndex(m_syllables.size());
}

/*
================
Line::GenerateStringToIndex

Concatenates the first idx syllables, each preceded by a space, and returns the resulting string
================
*/
const std::string Line::GenerateStringToIndex(const unsigned int idx) const
{
    ASSERT(40, idx < m_syllables.size() + 1);
    std::string out("");

    for (unsigned int i = 0; i < idx; i++)
    {
        out += " ";
        out += m_syllables[i].GetText();
    }

    return out;
}

/*
================
LineRenderer::LineRenderer

Initialises the lyric line renderer with the default font
================
*/
LineRenderer::LineRenderer()
{
}

/*
================
LineRenderer::SetupFontSize

Uses the large font for line 1 and the small font for any other line number
================
*/
void LineRenderer::SetupFontSize(const unsigned int LineNumber, const bool textOverlay)
{
    float size = LineNumber == 1 ? m_fontSizeBig : m_fontSizeSmall;
    m_font.SetSize(size);
}

/*
================
LineRenderer::Render

Draws the given lyric lines centred for the player and line slot, either as the base text or as the coloured highlight overlay.
Does nothing while On Your Own challenge mode is hiding the lyrics.
================
*/
void LineRenderer::Render(const std::vector<Line> &lines, const unsigned int PlayerNumber, unsigned int LineNumber, const bool textOverlay)
{
    if (SingItLogic::OnYourOwn() == true)
    {
        return;
    }

    SetupFontSize(LineNumber, textOverlay);

    GameSkin *skin = Frontend::g_FE->GetGameSkin();
    unsigned int col = m_fontColStandard;

    if (textOverlay)
    {
        if (getLogic()->GetDuetMode() == SingItLogic::DuetMode_SingleMicrophone)
        {
            switch (getLogic()->GetMicHolder())
            {
            case Player::PlayerMicHolder_Player1:
                col = skin->GetLyricFillColor(0);
                break;
            case Player::PlayerMicHolder_Player2:
                col = skin->GetLyricFillColor(1);
                break;
            case Player::PlayerMicHolder_Together:
                col = skin->GetLyricFillColor(2);
                break;
            default:
                col = skin->GetLyricFillColor(PlayerNumber);
                break;
            }
        }
        else
        {
            col = skin->GetLyricFillColor(PlayerNumber);
        }
    }

    unsigned int alpha = LineNumber == 1 ? m_fontAlphaFull : m_fontAlphaFaded;
    m_font.SetColor(col | alpha);

    float pos_y = 0.0f;
    if (PlayerNumber != 0)
    {
        pos_y = LineNumber == 1 ? m_fontPosP2L1 : m_fontPosP2L2;
    }
    else
    {
        pos_y = LineNumber == 1 ? m_fontPosP1L1 : m_fontPosP1L2;
    }

    for (unsigned int num = 0; num < lines.size(); num++)
    {
        zoeFont::PrintText(0.0f, pos_y, 0.0f, g_kGameWidth, 40.0f, lines[num].GetPreBuiltText().c_str(), &m_font, zoeFont::CENTER_X_ALIGN);
    }
}

/*
================
LineRenderer::GetXPosAtStartOfWord

Returns the left edge of the centred line plus the width of the first idx syllables and their leading spaces
================
*/
const float LineRenderer::GetXPosAtStartOfWord(const Line &line, const unsigned int idx)
{
    SetupFontSize(1, false);
    const std::string fullLine(line.GetPreBuiltText());
    const float fullLineWidth = zoeFont::GetStringWidth(m_font, fullLine.c_str());
    const float screenCentre = g_kGameWidth * 0.5f;
    const float startPointOfLine = screenCentre - fullLineWidth * 0.5f;
    if (idx == 0)
    {
        return startPointOfLine;
    }
    const std::string partialLine = line.GenerateStringToIndex(idx);
    const float partLineWidth = zoeFont::GetStringWidth(m_font, partialLine.c_str());
    return startPointOfLine + partLineWidth;
}

/*
================
LineRenderer::GetXPosAtEndOfWord

Adds the syllable width to the prefix position, without counting the space before this syllable
================
*/
const float LineRenderer::GetXPosAtEndOfWord(const Line &line, const unsigned int idx)
{
    const float startOfWord = GetXPosAtStartOfWord(line, idx);
    const std::string word = line.m_syllables[idx].GetText();
    return startOfWord + zoeFont::GetStringWidth(m_font, word.c_str());
}
}
