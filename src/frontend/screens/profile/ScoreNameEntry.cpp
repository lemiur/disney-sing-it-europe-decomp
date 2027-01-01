// ScoreNameEntry.cpp -- high-score name entry control and UTF-8 character helpers

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
const unsigned int ScoreNameEntry::m_charPool[95] = {
    32, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 97, 98, 99, 100, 101, 102, 103,
    104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 33, 34, 35, 36, 37, 38,
    39, 40, 41, 42, 43, 44, 45, 46, 47, 58, 59, 60, 61, 62, 63, 64, 91, 92, 93, 94, 95, 96, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57
};
}

namespace Frontend
{
/*
================
ScoreNameEntry::ScoreNameEntry

Allocates the buffers for a name of up to 16 characters and starts disabled at the first slot
================
*/
ScoreNameEntry::ScoreNameEntry()
{
    m_maxLength = 16;
    m_currentLength = 1;
    m_index = 0;
    m_enabled = false;
    m_nameText = NULL;
    m_activeText = NULL;
    m_buffer = new unsigned char[m_maxLength * 4 + 4];
    m_name = new int[m_maxLength];
    // BUG: this clears one element. All of them were meant, but operator new has cleared the memory already.
    memset(m_name, 0, sizeof(*m_name));
    m_finishedInput = false;
}

/*
================
ScoreNameEntry::~ScoreNameEntry

Releases the character index array and UTF-8 output buffer
================
*/
ScoreNameEntry::~ScoreNameEntry()
{
    delete[] m_name;
    delete[] m_buffer;
}

/*
================
ScoreNameEntry::UpdateInput

Up and down cycle characters. Left erases and retreats unless already at the start, while right copies the character into the next slot if it fits.
Go and back both finish entry.
================
*/
void ScoreNameEntry::UpdateInput()
{
    if (m_enabled)
    {
        zoePad::Pad *pad = g_FE->GetController(0);
        if (pad != NULL)
        {
            if (pad->IsHeld(zoePad::Pad::kUp))
            {
                m_arrows[0][0]->m_color = 0xFFFFFFFF;
                m_arrows[1][0]->m_color = 0xFFFFFF00;
            }
            else if (pad->IsHeld(zoePad::Pad::kDown))
            {
                m_arrows[0][0]->m_color = 0xFFFFFF00;
                m_arrows[1][0]->m_color = 0xFFFFFFFF;
            }
            else
            {
                m_arrows[0][0]->m_color = 0xFFFFFF00;
                m_arrows[1][0]->m_color = 0xFFFFFF00;
            }
            if (pad->IsPressed(zoePad::Pad::kUp, 0))
            {
                int current = m_name[m_index];
                if (++current == m_charPoolSize)
                {
                    current = 0;
                }
                m_name[m_index] = current;
            }
            else if (pad->IsPressed(zoePad::Pad::kDown, 0))
            {
                int current = m_name[m_index];
                if (--current == -1)
                {
                    current = m_charPoolSize - 1;
                }
                m_name[m_index] = current;
            }
            else if (pad->IsHeld(zoePad::Pad::kUp))
            {
                if (m_padHeldDuration[0] > m_padHeldThreshold[0])
                {
                    m_padHeldDuration[0] = 0.0f;
                    int current = m_name[m_index];
                    if (++current == m_charPoolSize)
                    {
                        current = 0;
                    }
                    m_name[m_index] = current;
                }
            }
            else if (pad->IsHeld(zoePad::Pad::kDown))
            {
                if (m_padHeldDuration[1] > m_padHeldThreshold[1])
                {
                    m_padHeldDuration[1] = 0.0f;
                    int current = m_name[m_index];
                    if (--current == -1)
                    {
                        current = m_charPoolSize - 1;
                    }
                    m_name[m_index] = current;
                }
            }
            else if (pad->IsPressed(zoePad::Pad::kLeft, 0))
            {
                if (m_index > 0)
                {
                    m_name[m_index] = 0;
                    m_index--;
                }
            }
            else if (pad->IsPressed(zoePad::Pad::kRight, 0))
            {
                if (m_index < m_maxLength - 1)
                {
                    m_index++;
                    m_name[m_index] = m_name[m_index - 1];
                }
            }
            else if (pad->IsPressed(zoePad::Pad::kGo, 0))
            {
                Disable();
            }
            else if (pad->IsPressed(zoePad::Pad::kBack, 0))
            {
                Disable();
            }
        }
    }
}

/*
================
ScoreNameEntry::UpdateActive

Updates the displayed name text, aligns the arrow sprites to the active character, and accelerates auto-repeat while up or down is held
================
*/
void ScoreNameEntry::UpdateActive(const float elapsed)
{
    if (m_nameText != NULL)
    {
        for (int i = 0; i < 2; i++)
        {
            for (int j = 0; j < 2; j++)
            {
                ASSERT(452, m_arrows[i][j]);
            }
        }
        const char *text = (const char *) GetName();
        m_nameText->m_text.assign(text);
        m_nameText->m_size = 45.0f;
        m_nameText->m_flags |= zoeFont::CENTER_Y_ALIGN;
        float offset = CalculateOffset(text);
        float x = m_nameText->m_position.GetX();
        for (int i = 0; i < 2; i++)
        {
            for (int j = 0; j < 2; j++)
            {
                m_arrows[i][j]->m_position.SetX(x + offset);
            }
        }
    }
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        if (pad->IsHeld(zoePad::Pad::kUp))
        {
            m_padHeldDuration[0] += elapsed;
            m_padHeldThreshold[0] -= elapsed * 0.1f;
            if (m_padHeldThreshold[0] < 0.1f)
            {
                m_padHeldThreshold[0] = 0.1f;
            }
        }
        else
        {
            m_padHeldDuration[0] = 0.0f;
            m_padHeldThreshold[0] = 0.3f;
        }
        if (pad->IsHeld(zoePad::Pad::kDown))
        {
            m_padHeldDuration[1] += elapsed;
            m_padHeldThreshold[1] -= elapsed * 0.1f;
            if (m_padHeldThreshold[1] < 0.1f)
            {
                m_padHeldThreshold[1] = 0.1f;
            }
        }
        else
        {
            m_padHeldDuration[1] = 0.0f;
            m_padHeldThreshold[1] = 0.3f;
        }
    }
}

/*
================
ScoreNameEntry::CalculateOffset

Returns zero at the first slot. Later slots shift the arrows back from the end of the displayed name.
================
*/
float ScoreNameEntry::CalculateOffset(const char *text)
{
    zoeFont::Typeface *typeface;
    if (m_nameText->m_font != NULL)
    {
        typeface = m_nameText->m_font->m_typeface;
    }
    else
    {
        typeface = const_cast<zoeFont::Typeface *>(&zoeFont::DefaultTypeface());
    }
    zoeFont::Font font(*typeface, m_nameText->m_size);
    float stringWidth = zoeFont::GetStringWidth(font, text);
    float offset = 0.0f;
    if (m_index > 0)
    {
        unsigned char buffer[5];
        unsigned char *ptr = buffer;
        unsigned int character = m_charPool[m_name[m_index]];
        unsigned int bytes = ::UTF8Encode(character, buffer);
        ptr += bytes;
        *ptr = 0;
        float lastCharWidth = zoeFont::GetStringWidth(font, (const char *) buffer) / 2.0f;
        float centeringOffset = m_arrows[0][0]->m_texture->Width();
        offset = lastCharWidth + centeringOffset;
    }
    else
    {
        offset = stringWidth;
    }
    return stringWidth - offset;
}

/*
================
ScoreNameEntry::GetName

Returns the internal UTF-8 buffer with the name through the current slot, including any spaces
================
*/
unsigned char *ScoreNameEntry::GetName()
{
    ASSERT(564, m_currentLength <= m_maxLength);
    unsigned char *ptr = m_buffer;
    for (int i = 0; i < m_index + 1; i++)
    {
        int index = m_name[i];
        unsigned int currentChar = m_charPool[index];
        unsigned int numBytes = ::UTF8Encode(currentChar, ptr);
        ptr += numBytes;
    }
    *ptr = 0;
    return m_buffer;
}

/*
================
ScoreNameEntry::Enable

Enables name entry input, clears the finished flag, and shows the unselected arrow sprites
================
*/
void ScoreNameEntry::Enable()
{
    m_enabled = true;
    m_finishedInput = false;
    for (int i = 0; i < 2; i++)
    {
        m_arrows[i][1]->m_color = 0xFFFFFFFF;
    }
}

/*
================
ScoreNameEntry::Disable

Disables name entry input, marks input as finished, and hides all arrow sprites
================
*/
void ScoreNameEntry::Disable()
{
    m_enabled = false;
    m_finishedInput = true;
    for (int i = 0; i < 2; i++)
    {
        for (int j = 0; j < 2; j++)
        {
            m_arrows[i][j]->m_color = 0xFFFFFF00;
        }
    }
}

/*
================
ScoreNameEntry::SetName

Stores up to 16 characters. The caller must check the length. Unsupported characters become hyphens.
================
*/
void ScoreNameEntry::SetName(const unsigned char *name)
{
    for (int h = 0; h < m_maxLength; h++)
    {
        m_name[h] = 0;
    }
    int i = 0;
    while (true)
    {
        unsigned int c = ::GetNextCharacter(&name);
        if (c == 0)
        {
            break;
        }
        else
        {
            bool bInvalidCharacterInName = true;
            for (int j = 0; j < (int) m_charPoolSize; j++)
            {
                unsigned int comparison = m_charPool[j];
                if (comparison == c)
                {
                    m_name[i] = j;
                    bInvalidCharacterInName = false;
                    break;
                }
            }
            if (bInvalidCharacterInName == true)
            {
                static int charIndex = 69;
                ASSERT(650, m_charPool[charIndex] == 0x002D);
                m_name[i] = charIndex;
                bInvalidCharacterInName = false;
            }
            ASSERT(656, !bInvalidCharacterInName);
        }
        i++;
    }
    m_index = FindEnd();
}

/*
================
ScoreNameEntry::FindEnd

Returns the index of the last non-space character in the name, or 0 if all slots are spaces
================
*/
int ScoreNameEntry::FindEnd()
{
    int lastFound = 0;
    for (int i = 0; i < m_maxLength; i++)
    {
        if (m_name[i] != 0)
        {
            lastFound = i;
        }
    }
    return lastFound;
}
}

/*
================
BytesRequiredFor

Returns the UTF-8 byte count for values through 0x10FFFE and asserts on larger values
================
*/
unsigned int BytesRequiredFor(unsigned int c)
{
    unsigned int req = 0;
    if (c < 0x80)
    {
        req = 1;
    }
    else if (c < 0x800)
    {
        req = 2;
    }
    else if (c <= 0xFFFF)
    {
        req = 3;
    }
    else if (c <= 0x10FFFE)
    {
        req = 4;
    }
    ASSERT(697, req != 0);
    ASSERT(698, req <= 4);
    return req;
}

/*
================
BitsRequiredFor

Returns the total payload bit count used to encode multi-byte UTF-8 code point u
================
*/
unsigned int BitsRequiredFor(unsigned int u)
{
    unsigned int bytes = BytesRequiredFor(u);
    unsigned int bits = 0;
    switch (bytes)
    {
    case 2:
        bits = 11;
        break;
    case 3:
        bits = 14; // BUG: 3-byte UTF-8 carries 16 payload bits (4 + 6 + 6), not 14; UTF8Encode asserts on bitsRemain >= bitsInChar
        break;
    case 4:
        bits = 21;
        break;
    }
    ASSERT(725, bits != 0);
    return bits;
}

/*
================
WriteFirstByteHeader

Starts a UTF-8 lead byte with one high bit set for each byte in the sequence
================
*/
void WriteFirstByteHeader(unsigned int bytes, unsigned char *buf)
{
    *buf = 0;
    for (unsigned int u = 0; u < bytes; u++)
    {
        *buf >>= 1;
        unsigned char TOP_BIT = 0x80;
        *buf |= TOP_BIT;
    }
}

/*
================
WriteSecondaryByteHeader

Writes the 0x80 continuation prefix into a trailing UTF-8 byte
================
*/
void WriteSecondaryByteHeader(unsigned char *c)
{
    *c = 0x80;
}

/*
================
WriteBitsInChar

Writes the most significant bits of from, specified by bits, into the low bits of *c
================
*/
void WriteBitsInChar(unsigned char *c, unsigned int bits, unsigned int from)
{
    unsigned int right = 32 - bits;
    from >>= right;
    unsigned char chopped = from;
    *c |= chopped;
}

/*
================
Simple

Writes a single-byte ASCII code point directly into *buf
================
*/
void Simple(unsigned int u, unsigned char *buf)
{
    *buf = u;
}

/*
================
UTF8Encode

Writes a UTF-8 character and returns its byte count. Three-byte characters trip the bit count assertion.
================
*/
unsigned int UTF8Encode(unsigned int u, unsigned char *buf)
{
    unsigned int bytes = BytesRequiredFor(u);
    if (bytes == 1)
    {
        Simple(u, buf);
    }
    else
    {
        unsigned char *header = buf;
        WriteFirstByteHeader(bytes, header);
        const unsigned int bitsTotal = BitsRequiredFor(u);
        unsigned int initialLeftShift = 32 - bitsTotal;
        u <<= initialLeftShift;
        unsigned int bitsRemain = bitsTotal;
        unsigned int bitsInChar = 7 - bytes;
        unsigned char *c = buf;
        while (true)
        {
            WriteBitsInChar(c, bitsInChar, u);
            u <<= bitsInChar;
            ASSERT(808, bitsRemain >= bitsInChar);
            bitsRemain -= bitsInChar;
            bitsInChar = 6;
            if (bitsRemain == 0)
            {
                break;
            }
            c++;
            WriteSecondaryByteHeader(c);
        }
    }
    return bytes;
}

/*
================
GetNextCharacter

Advances past one character without validating continuation bytes. An unrecognised lead byte consumes four bytes and returns zero.
================
*/
unsigned int GetNextCharacter(const unsigned char **string)
{
    unsigned int c1;
    unsigned int c2;
    unsigned int c3;
    unsigned int c4;
    unsigned int final;

    c1 = **string;
    *string += 1;
    if ((c1 & 0x80) == 0)
    {
        final = c1;
    }
    else
    {
        c2 = **string;
        *string += 1;
        if ((c1 & 0xE0) == 0xC0)
        {
            final = ((c1 & 0x1F) << 6) | (c2 & 0x3F);
        }
        else
        {
            c3 = **string;
            *string += 1;
            if ((c1 & 0xF0) == 0xE0)
            {
                final = ((c1 & 0x0F) << 12) | ((c2 & 0x3F) << 6) | (c3 & 0x3F);
            }
            else
            {
                c4 = **string;
                *string += 1;
                if ((c1 & 0xF8) == 0xF0)
                {
                    final = ((c1 & 0x07) << 18) | ((c2 & 0x3F) << 12) | ((c3 & 0x3F) << 6) | (c4 & 0x3F);
                }
                else
                {
                    final = 0;
                }
            }
        }
    }
    return final;
}

/*
================
UTF8Strlen

Returns the number of UTF-8 characters in the null-terminated string
================
*/
unsigned int UTF8Strlen(const unsigned char *string)
{
    unsigned int len = 0;
    while (true)
    {
        unsigned int c = GetNextCharacter(&string);
        if (c == 0)
        {
            break;
        }
        len++;
    }
    return len;
}
