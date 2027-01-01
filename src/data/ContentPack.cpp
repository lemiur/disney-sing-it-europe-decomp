// ContentPack.cpp -- content pack storage, lookup by ID and XML loading

#include "game.h"
#include "zoeMath.h"

#include <iostream.inl>

namespace Data
{
/*
================
ContentPack::ContentPack

Reserves room for 200 entries in each of the pack's main content lists
================
*/
ContentPack::ContentPack()
{
    m_artists.reserve(200);
    m_songData.reserve(200);
    m_audioVisual.reserve(200);
    m_songs.reserve(200);
    m_songsGroup.reserve(200);
    m_feSkins.reserve(200);
    m_gameSkins.reserve(200);
}

/*
================
ContentPack::~ContentPack

Frees every song owned by the content pack
================
*/
ContentPack::~ContentPack()
{
    while (!m_songs.empty())
    {
        Song *s = m_songs.back();
        delete s;
        s = NULL;
        m_songs.pop_back();
    }
}

/*
================
ContentPack::GetArtist

Finds an artist in the pack by ID. Logs a warning and returns NULL if no match is found.
================
*/
Artist *ContentPack::GetArtist(const std::string &id)
{
    Artist *a = NULL;
    std::vector<Artist>::iterator it;
    for (it = m_artists.begin(); it != m_artists.end(); ++it)
    {
        if (it->GetID() == id)
        {
            a = &*it;
            break;
        }
    }
    if (a == NULL)
    {
        zoePrintf("Cannot find artist for id '%s'\n", id.c_str());
        zoePrintf("Returning null.  Possible crash ahead.\n");
    }
    return a;
}

/*
================
ContentPack::GetSongData

Finds a song data entry in the pack by ID. Asserts and returns NULL if no match is found.
================
*/
SongData *ContentPack::GetSongData(const std::string &id)
{
    std::vector<SongData>::iterator it;
    for (it = m_songData.begin(); it != m_songData.end(); ++it)
    {
        if (it->GetID() == id)
        {
            SongData *sd = &*it;
            return sd;
        }
    }
    ASSERT(87, false);
    return NULL;
}

/*
================
ContentPack::GetAudioVisual

Finds an audio-visual entry in the pack by ID. Asserts and returns NULL if no match is found.
================
*/
AudioVisual *ContentPack::GetAudioVisual(const std::string &id)
{
    std::vector<AudioVisual>::iterator it;
    for (it = m_audioVisual.begin(); it != m_audioVisual.end(); ++it)
    {
        if (it->GetID() == id)
        {
            AudioVisual *a = &*it;
            return a;
        }
    }
    ASSERT(108, false);
    return NULL;
}

/*
================
ContentPack::GetSong

Finds a song in the pack by ID. Logs an error, asserts and returns NULL if no match is found.
================
*/
Song *ContentPack::GetSong(const std::string &id)
{
    unsigned int num = m_songs.size();
    for (unsigned int i = 0; i < num; i++)
    {
        Song *s = m_songs[i];
        if (s->GetID() == id)
        {
            return s;
        }
    }
    zoePrintf("\n\nError\n");
    zoePrintf("Can't find song id '%s'\n", id.c_str());
    ASSERT(130, false);
    return NULL;
}

/*
================
ContentPack::GetSongGroup

Finds a song group in the pack by ID. Asserts and returns NULL if no match is found.
================
*/
SongGroup *ContentPack::GetSongGroup(const std::string &id)
{
    std::vector<SongGroup>::iterator it;
    for (it = m_songsGroup.begin(); it != m_songsGroup.end(); ++it)
    {
        if (it->GetID() == id)
        {
            SongGroup *s = &*it;
            return s;
        }
    }
    ASSERT(151, false);
    return NULL;
}

/*
================
ContentPack::GetFESkin

Finds a front-end skin in the pack by ID. Logs an error, asserts and returns NULL if no match is found.
================
*/
FrontendSkin *ContentPack::GetFESkin(const std::string &id)
{
    std::vector<FrontendSkin>::iterator it;
    for (it = m_feSkins.begin(); it != m_feSkins.end(); ++it)
    {
        if (it->GetID() == id)
        {
            FrontendSkin *fe = &*it;
            return fe;
        }
    }
    zoePrintf("Cannot find frontend skin '%s'\n", id.c_str());
    ASSERT(173, false);
    return NULL;
}

/*
================
ContentPack::GetGameSkin

Finds a game skin in the pack by ID. Asserts and returns NULL if no match is found.
================
*/
GameSkin *ContentPack::GetGameSkin(const std::string &id)
{
    std::vector<GameSkin>::iterator it;
    for (it = m_gameSkins.begin(); it != m_gameSkins.end(); ++it)
    {
        if (it->GetID() == id)
        {
            GameSkin *gs = &*it;
            return gs;
        }
    }
    ASSERT(194, false);
    return NULL;
}

/*
================
LoadAllContentPacks

Loads the main content pack from content.xml and merges in any downloadable content pack XML files that are present
================
*/
void LoadAllContentPacks(ContentPack &cont)
{
    TiXmlDocument doc;
    LoadXML("content.xml", &doc);
    const TiXmlNode *root = doc.RootElement();
    ASSERT(229, root);
    LoadContentPack(cont, *root);
    std::vector<std::string> download_packs;
    download_packs.push_back("download_CR2.xml");
    download_packs.push_back("download_HM2.xml");
    download_packs.push_back("download_test.xml");
    download_packs.push_back("content_HSM.xml");
    for (std::vector<std::string>::iterator it = download_packs.begin(); it != download_packs.end(); ++it)
    {
        if (!FileExists(*it))
        {
            continue;
        }
        TiXmlDocument content_doc;
        LoadXML(*it, &content_doc);
        const TiXmlNode *content_root = content_doc.RootElement();
        LoadDownloadContentPack(cont, *content_root);
    }
    download_packs.clear();
}

/*
================
CombineContentPacks

Stub that does nothing
================
*/
void CombineContentPacks(ContentPack &a, const ContentPack &b)
{
}
}
