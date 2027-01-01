// LanguageUtils.cpp -- PS2 system language detection and platform-specific localised string lookup

#include "game.h"

namespace Language
{
/*
================
GetSystemLanguage

Reads the console's language setting from the PS2 system configuration and maps its code to the game's language.
Returns English when the console is set to a language the game does not support.
================
*/
E_Language GetSystemLanguage()
{
    sceScfInit();
    switch (sceScfGetLanguage())
    {
    case 1:
        return LANGUAGE_ENGLISH;
    case 2:
        return LANGUAGE_FRENCH;
    case 5:
        return LANGUAGE_ITALIAN;
    case 4:
        return LANGUAGE_GERMAN;
    case 3:
        return LANGUAGE_SPANISH;
    case 6:
        return LANGUAGE_DUTCH;
    default:
        return LANGUAGE_ENGLISH;
    }
}

/*
================
GetPlatformPostfix

Returns the "_PS2" suffix used to form platform-specific string keys
================
*/
const char *GetPlatformPostfix()
{
    static char *retVal = "_PS2";
    return retVal;
}

/*
================
GetStringPlatform

Looks up the localised string for a key with the platform suffix appended, for text that varies by console
================
*/
const char *GetStringPlatform(const char *name)
{
    const char *postfix = GetPlatformPostfix();
    char *combined = new char[strlen(name) + 5]; // room for "_PS2" and the null terminator
    strcpy(combined, name);
    strcat(combined, postfix);
    int id = GetStringId(combined);
    const char *retVal = GetString(id);
    delete[] combined;
    return retVal;
}
}
