// fmod_stringW.cpp -- The same for texts of 16-bit characters.
#include "fmod_memory.h"
#include "fmod_string.h"

/*
================
FMOD_strlenW

How many characters stand before the ending zero
================
*/
extern "C" int FMOD_strlenW(const short *string)
{
    const short *end = string;
    while (*end)
    {
        end++;
    }
    return end - string;
}

/*
================
FMOD_strcpyW

Copies the text and its ending zero
================
*/
extern "C" short *FMOD_strcpyW(short *destination, const short *source)
{
    short *start = destination;
    short c;
    do
    {
        c = *source++;
        *destination++ = c;
    } while (c);
    return start;
}

/*
================
FMOD_strncpyW

Copies at most count characters; the zero is copied only if it is among them
================
*/
extern "C" short *FMOD_strncpyW(short *destination, const short *source, int count)
{
    short *start = destination;
    while (count-- && (*destination++ = *source++))
    {
    }
    return start;
}

/*
================
FMOD_strcatW

Appends the second text to the first
================
*/
extern "C" short *FMOD_strcatW(short *destination, const short *source)
{
    short *start = destination;
    while (*destination)
    {
        destination++;
    }
    while ((*destination++ = *source++))
    {
    }
    return start;
}

/*
================
FMOD_strncatW

Appends at most count characters of the second text and ends the result with a zero
================
*/
extern "C" short *FMOD_strncatW(short *destination, const short *source, int count)
{
    short *start = destination;
    if (count)
    {
        while (*destination)
        {
            destination++;
        }
        while ((*destination++ = *source++))
        {
            if (!--count)
            {
                *destination = 0;
                break;
            }
        }
    }
    return start;
}

/*
================
FMOD_tolowerW

The small letter of a capital one, any other character as it is
================
*/
extern "C" short FMOD_tolowerW(short c)
{
    if (c >= 'A' && c <= 'Z')
    {
        c += 'a' - 'A';
    }
    return c;
}

/*
================
FMOD_struprW

Turns the small letters of the text into capital ones
================
*/
extern "C" short *FMOD_struprW(short *string)
{
    // OPEN: the original loads the character without its sign and extends it for each test
    short *place = string; // our names
    short c = *place;
    while (c)
    {
        if (c >= 'a' && c <= 'z')
        {
            *place = c - 'a' + 'A';
        }
        c = *++place;
    }
    return string;
}

/*
================
FMOD_strcmpW

The difference of the first characters that differ, 0 for equal texts
================
*/
extern "C" int FMOD_strcmpW(const short *string1, const short *string2)
{
    int c1, c2;
    do
    {
        c1 = *string1++;
        c2 = *string2++;
    } while (c1 && c1 == c2);
    return c1 - c2;
}

/*
================
FMOD_strncmpW

Compares at most count characters
================
*/
extern "C" int FMOD_strncmpW(const short *string1, const short *string2, int count)
{
    int compared = 0;
    int c1, c2;
    do
    {
        c1 = *string1++;
        c2 = *string2++;
        compared++;
    } while (c1 && c1 == c2 && compared < count);
    return c1 - c2;
}

/*
================
FMOD_stricmpW

Compares two texts without regard to capital letters
================
*/
extern "C" int FMOD_stricmpW(const short *string1, const short *string2)
{
    int c1, c2;
    do
    {
        c1 = FMOD_tolowerW(*string1++);
        c2 = FMOD_tolowerW(*string2++);
    } while (c1 && c1 == c2);
    return c1 - c2;
}

/*
================
FMOD_strnicmpW

Compares at most count characters without regard to capital letters
================
*/
extern "C" int FMOD_strnicmpW(const short *string1, const short *string2, int count)
{
    int compared = 0;
    int c1, c2;
    do
    {
        c1 = FMOD_tolowerW(*string1++);
        c2 = FMOD_tolowerW(*string2++);
        compared++;
    } while (c1 && c1 == c2 && compared < count);
    return c1 - c2;
}

/*
================
FMOD_strdupW

A copy of the text in memory from FMOD's pool, or 0
================
*/
extern "C" short *FMOD_strdupW(const short *string)
{
    // BUG: the size is in bytes, but two more than the count of characters: a longer text does not fit. Meant: (length + 1) * 2
    short *copy = (short *)FMOD::gGlobal->mMemPool->alloc(FMOD_strlenW(string) + 2, __FILE__, 172, 0, false);
    if (copy)
    {
        FMOD_strcpyW(copy, string);
    }
    return copy;
}

/*
================
FMOD_strstrW

The first place where the second text stands within the first, or 0
================
*/
extern "C" short *FMOD_strstrW(short *string, const short *part)
{
    int partlength = FMOD_strlenW(part);
    if (!partlength)
    {
        return string;
    }

    int length = FMOD_strlenW(string);
    while (length >= partlength)
    {
        length--;
        if (!FMOD_memcmp(string, part, partlength))
        {
            return string;
        }
        string++;
    }
    return 0;
}

/*
================
FMOD_eatwhiteW

The first character that is no blank, tab or new line
================
*/
extern "C" short *FMOD_eatwhiteW(short *string)
{
    while (*string && (*string == ' ' || *string == '\t' || *string == '\n'))
    {
        string++;
    }
    return string;
}

/*
================
FMOD_atoiW

The number that a text of decimal digits stands for; it has no sign
================
*/
extern "C" int FMOD_atoiW(const short *string)
{
    int value = 0;
    if (string)
    {
        const short *digit = string;
        while (*digit)
        {
            digit++;
        }
        digit--;
        int weight = 1;
        while (digit >= string)
        {
            value += (*digit-- - '0') * weight;
            weight *= 10;
        }
    }
    return value;
}
