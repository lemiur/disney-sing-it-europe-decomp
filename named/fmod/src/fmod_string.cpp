// fmod_string.cpp -- FMOD's own handling of texts and memory.
#include "fmod_memory.h"
#include "fmod_string.h"

/*
================
FMOD_strlen

How many characters stand before the ending zero
================
*/
extern "C" int FMOD_strlen(const char *string)
{
    const char *end = string;
    while (*end)
    {
        end++;
    }
    return end - string;
}

/*
================
FMOD_strcpy

Copies the text and its ending zero
================
*/
extern "C" char *FMOD_strcpy(char *destination, const char *source)
{
    char *start = destination;
    char c;
    do
    {
        c = *source++;
        *destination++ = c;
    } while (c);
    return start;
}

/*
================
FMOD_strncpy

Copies at most count characters; the zero is copied only if it is among them
================
*/
extern "C" char *FMOD_strncpy(char *destination, const char *source, int count)
{
    char *start = destination;
    while (count-- && (*destination++ = *source++))
    {
    }
    return start;
}

/*
================
FMOD_strcat

Appends the second text to the first
================
*/
extern "C" char *FMOD_strcat(char *destination, const char *source)
{
    char *start = destination;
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
FMOD_strncat

Appends at most count characters of the second text and ends the result with a zero
================
*/
extern "C" char *FMOD_strncat(char *destination, const char *source, int count)
{
    char *start = destination;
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
FMOD_tolower

The small letter of a capital one, any other character as it is
================
*/
extern "C" char FMOD_tolower(char c)
{
    if (c >= 'A' && c <= 'Z')
    {
        c += 'a' - 'A';
    }
    return c;
}

/*
================
FMOD_strupr

Turns the small letters of the text into capital ones
================
*/
extern "C" char *FMOD_strupr(char *string)
{
    // OPEN: the original loads the character without its sign and extends it for each test
    char *place = string; // our names
    char c = *place;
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
FMOD_strcmp

The difference of the first characters that differ, 0 for equal texts
================
*/
extern "C" int FMOD_strcmp(const char *string1, const char *string2)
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
FMOD_strncmp

Compares at most count characters
================
*/
extern "C" int FMOD_strncmp(const char *string1, const char *string2, int count)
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
FMOD_stricmp

Compares two texts without regard to capital letters
================
*/
extern "C" int FMOD_stricmp(const char *string1, const char *string2)
{
    int c1, c2;
    do
    {
        c1 = FMOD_tolower(*string1++);
        c2 = FMOD_tolower(*string2++);
    } while (c1 && c1 == c2);
    return c1 - c2;
}

/*
================
FMOD_strnicmp

Compares at most count characters without regard to capital letters
================
*/
extern "C" int FMOD_strnicmp(const char *string1, const char *string2, int count)
{
    int compared = 0;
    int c1, c2;
    do
    {
        c1 = FMOD_tolower(*string1++);
        c2 = FMOD_tolower(*string2++);
        compared++;
    } while (c1 && c1 == c2 && compared < count);
    return c1 - c2;
}

/*
================
FMOD_strchr

The first place of the character in the text, or 0
================
*/
extern "C" char *FMOD_strchr(char *string, int c)
{
    // OPEN: the original counts the length down before it compares the character
    int length = FMOD_strlen(string);
    if (length)
    {
        do
        {
            length--;
            if (*string++ == c)
            {
                return string - 1;
            }
        } while (length);
    }
    return 0;
}

/*
================
FMOD_strstr

The first place where the second text stands within the first, or 0
================
*/
extern "C" char *FMOD_strstr(char *string, const char *part)
{
    int partlength = FMOD_strlen(part);
    if (!partlength)
    {
        return string;
    }

    int length = FMOD_strlen(string);
    while (length >= partlength)
    {
        length--;

        int count = partlength;
        char difference = 0;
        const char *a = string;
        const char *b = part;
        while (count > 0)
        {
            difference = *a++ - *b++;
            if (difference)
            {
                break;
            }
            count--;
        }
        if (!difference)
        {
            return string;
        }
        string++;
    }
    return 0;
}

/*
================
FMOD_memcmp

The difference of the first bytes that differ, as a signed byte
================
*/
extern "C" int FMOD_memcmp(const void *memory1, const void *memory2, int count)
{
    const unsigned char *a = (const unsigned char *)memory1;
    const unsigned char *b = (const unsigned char *)memory2;
    char difference = 0;
    while (count > 0)
    {
        difference = *a++ - *b++;
        if (difference)
        {
            break;
        }
        count--;
    }
    return difference;
}

/*
================
FMOD_memmove

Copies bytes between places that may overlap
================
*/
extern "C" void *FMOD_memmove(void *destination, const void *source, int count)
{
    if (source >= destination)
    {
        unsigned char *to = (unsigned char *)destination;
        const unsigned char *from = (const unsigned char *)source;
        while (count--)
        {
            *to++ = *from++;
        }
    }
    else
    {
        unsigned char *to = (unsigned char *)destination + count;
        const unsigned char *from = (const unsigned char *)source + count;
        while (count--)
        {
            *--to = *--from;
        }
    }
    return destination;
}

/*
================
FMOD_strdup

A copy of the text in memory from FMOD's pool, or 0
================
*/
extern "C" char *FMOD_strdup(const char *string)
{
    char *copy = (char *)FMOD::gGlobal->mMemPool->alloc(FMOD_strlen(string) + 1, __FILE__, 225, 0, false);
    if (copy)
    {
        FMOD_strcpy(copy, string);
    }
    return copy;
}

/*
================
FMOD_eatwhite

The first character that is no blank, tab or new line
================
*/
extern "C" char *FMOD_eatwhite(char *string)
{
    while (*string && (*string == ' ' || *string == '\t' || *string == '\n'))
    {
        string++;
    }
    return string;
}

/*
================
FMOD_atoi

The number that a text of decimal digits stands for; it has no sign
================
*/
extern "C" int FMOD_atoi(const char *string)
{
    int value = 0;
    if (string)
    {
        const char *digit = string;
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
