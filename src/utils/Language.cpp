// Language.cpp -- loads binary string tables, selects the active language, and resolves localised strings and scene text

#include "game.h"
#include "zoeMath.h"

namespace Language
{
static bool g_Initialised = false;
static E_Language g_CurrLanguage = LANGUAGE_ENGLISH;
static const char *g_UndefString = "error: undefined string";
static LuaWrapper *g_LuaWrapper = NULL;
static const char *g_Path = "strings/LangFiles/";
static const char *g_LuaFilename = "strings/TextEnum/LanguageStrings.lua";
}

static Language::S_LangData g_LangData[Language::NUMBER_OF_LANGUAGES];
static char *g_StringTable[1135];

namespace Language
{
/*
================
S_LangData::S_LangData

An entry of the language table starts with no string data
================
*/
inline S_LangData::S_LangData()
    : m_Data(NULL), m_DataSize(0)
{
}

static void LoadLanguages();
static void LoadLang(const std::string &name, const E_Language lang);

/*
================
Init

Loads all language string tables, selects the system language, and opens the string-ID lookup table
================
*/
void Init()
{
    ASSERT(64, !g_Initialised);
    LoadLanguages();
    g_CurrLanguage = GetSystemLanguage();
    SetLanguage(g_CurrLanguage);
    g_LuaWrapper = new LuaWrapper;
    LoadLua(g_LuaWrapper, g_LuaFilename);
    g_Initialised = true;
}

/*
================
LoadLanguages

Loads the binary string files for the six supported European languages into memory
================
*/
static void LoadLanguages()
{
    LoadLang("Dutch", LANGUAGE_DUTCH);
    LoadLang("European_French", LANGUAGE_FRENCH);
    LoadLang("European_Spanish", LANGUAGE_SPANISH);
    LoadLang("German", LANGUAGE_GERMAN);
    LoadLang("Italian", LANGUAGE_ITALIAN);
    LoadLang("UK_English", LANGUAGE_ENGLISH);
}

/*
================
LoadLang

Reads one language's packed string binary from disc into its entry in the language table
================
*/
static void LoadLang(const std::string &name, const E_Language lang)
{
    std::string filename = g_Path + name + "_Strings.bin";
    zoeDisk::Loader loader(filename);
    unsigned int size = loader.Remaining();
    S_LangData &data = g_LangData[lang];
    data.m_DataSize = size;
    data.m_Data = new char[size];
    loader.Read(data.m_Data, size);
}

/*
================
Exit

Frees all loaded language buffers and the string-ID Lua state
================
*/
void Exit()
{
    ASSERT(163, g_Initialised);
    for (int i = 0; i < NUMBER_OF_LANGUAGES; i++)
    {
        delete[] g_LangData[i].m_Data;
        g_LangData[i].m_Data = NULL;
        g_LangData[i].m_DataSize = 0;
    }
    delete g_LuaWrapper;
    g_LuaWrapper = NULL;
    g_Initialised = false;
}

/*
================
SetLanguage

Switches the active language, indexes its null-terminated strings into the string table, and converts escaped newlines in place.
Logs a warning if the number of strings found isn't the 1135 expected.
================
*/
void SetLanguage(E_Language lang)
{
    ASSERT(191, (lang >= 0) && (lang < NUMBER_OF_LANGUAGES));
    ASSERT(192, g_LangData[lang].m_Data != NULL);
    g_CurrLanguage = lang;
    S_LangData *langData = &g_LangData[g_CurrLanguage];
    char *strData = langData->m_Data;
    unsigned int chNum = langData->m_DataSize;
    unsigned int strNum = 1;
    g_StringTable[0] = strData;
    while (chNum >= 2)
    {
        if (*strData == '\0')
        {
            g_StringTable[strNum++] = strData + 1;
        }
        strData++;
        chNum--;
    }
    if (strNum != 1135)
    {
        zoePrintf("\n\n\n");
        zoePrintf("==================================\n");
        zoePrintf("= !!ACHTUNG!!                    =\n");
        zoePrintf("= Executable is not in sync with =\n");
        zoePrintf("= language.lua. This WILL cause  =\n");
        zoePrintf("= crashes when trying to use     =\n");
        zoePrintf("= undefined strings!             =\n");
        zoePrintf("==================================\n");
        zoePrintf("\n\n");
    }
    strData = langData->m_Data;
    for (unsigned int i = 1; i < langData->m_DataSize; i++)
    {
        if (strData[i] == 'n' && strData[i - 1] == '\\')
        {
            strData[i - 1] = ' ';
            strData[i] = '\n';
        }
    }
}

/*
================
GetLanguage

Returns the currently active language
================
*/
E_Language GetLanguage()
{
    ASSERT(246, g_Initialised);
    return g_CurrLanguage;
}

/*
================
GetLanguageCode

Returns the two-letter code for the active language, or an empty string if the language is unknown
================
*/
const std::string GetLanguageCode()
{
    switch (g_CurrLanguage)
    {
    case LANGUAGE_ENGLISH:
        return "en";
    case LANGUAGE_FRENCH:
        return "fr";
    case LANGUAGE_SPANISH:
        return "es";
    case LANGUAGE_DUTCH:
        return "nl";
    case LANGUAGE_GERMAN:
        return "de";
    case LANGUAGE_ITALIAN:
        return "it";
    case LANGUAGE_DANISH:
        return "dk";
    case LANGUAGE_NORWEGIAN:
        return "no";
    case LANGUAGE_RUSSIAN:
        return "ru";
    case LANGUAGE_SWEDISH:
        return "se";
    case LANGUAGE_POLISH:
        return "pl";
    case LANGUAGE_BRAZILIAN:
        return "br";
    default:
        return "";
    }
}

/*
================
GetString

Returns the localised string for the given ID, or an error placeholder if the ID is out of range (0 to 1134)
================
*/
const char *GetString(int strId)
{
    ASSERT(279, g_Initialised);
    if (strId < 0 || strId >= 1135)
    {
        ASSERT(283, 0);
        return g_UndefString;
    }
    else
    {
        return g_StringTable[strId];
    }
}

/*
================
GetStringId

Looks up a string's numeric ID by its label in the Lua String table, returning -1 if not found
================
*/
int GetStringId(const char *strLabel)
{
    g_LuaWrapper->PushGlobalTable("String");
    int id = -1;
    if (g_LuaWrapper->FieldExists(strLabel))
    {
        id = (int) g_LuaWrapper->GetNumberField(strLabel);
    }
    g_LuaWrapper->Pop();
    return id;
}

/*
================
SetupComponentsString

Puts localised text into each text component of the list. A component with a word list gets its words appended to its text,
joined with spaces, each replaced by its string if it is a label; otherwise its text is replaced if it is a label.
================
*/
void SetupComponentsString(std::list<glScene::Component *> &components)
{
    for (std::list<glScene::Component *>::iterator it = components.begin(); it != components.end(); ++it)
    {
        glScene::Text *c = dynamic_cast<glScene::Text *>(*it);
        if (c != NULL)
        {
            if (c->m_words.size() != 0)
            {
                for (unsigned int i = 0; i < c->m_words.size() - 1; i++)
                {
                    int id = GetStringId(c->m_words.at(i).c_str());
                    if (id != -1)
                    {
                        c->m_text += std::string(GetString(id)) + " ";
                    }
                    else
                    {
                        c->m_text += c->m_words.at(i) + " ";
                    }
                }
                int id = GetStringId(c->m_words.back().c_str());
                if (id != -1)
                {
                    c->m_text += std::string(GetString(id));
                }
                else
                {
                    c->m_text += c->m_words.back();
                }
            }
            else
            {
                int id = GetStringId(c->m_text.c_str());
                if (id != -1)
                {
                    c->m_text = GetString(id);
                }
            }
        }
    }
}
}
