// Factory.cpp -- loads a ContentPack and its tables of artists, songs, skins, settings, and leaderboards from XML

#include "game.h"
#include "zoeMath.h"

#include <iostream.inl>

namespace Data
{
static void LoadArtists(const TiXmlElement &xmlList, ContentPack &content);
static Artist LoadArtist(const TiXmlElement &element);
static bool ArtistExists(ContentPack &content, Artist &artist);
static void LoadSongDataList(const TiXmlElement &xmlList, ContentPack &content);
static SongData LoadSongData(const TiXmlElement &element, ContentPack &content);
static void LoadAVList(const TiXmlElement &xmlList, ContentPack &content);
static AudioVisual LoadAV(const TiXmlElement &element);
static void LoadSongList(const TiXmlElement &xmlList, ContentPack &content);
static Song *LoadSong(const TiXmlElement &songElement, ContentPack &content);
static void AssertNoDuplicateSongIds(std::vector<Song*> &songs);
static void LoadSongGroupList(const TiXmlElement &xmlList, ContentPack &content);
static SongGroup LoadSongGroup(const TiXmlElement &element, ContentPack &content);
static void LoadFrontendSkinList(const TiXmlElement &xmlList, ContentPack &content);
static FrontendSkin LoadFrontendSkin(const TiXmlElement &xmlList, ContentPack &content);
static void LoadGameSkinList(const TiXmlElement &xmlList, ContentPack &content);
static GameSkin LoadGameSkin(const TiXmlElement &xmlList, ContentPack &content);
static void LoadGameSettings(const TiXmlElement &xmlList, ContentPack &content);
static void LoadGameSetting(const TiXmlElement &element, ContentPack &content);
static void AssertFESkinExists(ContentPack &content, const std::string &name);
static void LoadAttrackModeSongList(const TiXmlElement &xmlList, ContentPack &content);
static std::string LoadAttrackModeSongId(const TiXmlElement &songElement, ContentPack &content);
static void LoadLeaderboardDataList(const TiXmlElement &xmlList, ContentPack &content);
static void LoadLeaderboardDataMappings(const TiXmlElement &xmlList, ContentPack &content);
static void LoadLeaderboardDataMapping(const TiXmlElement &xmlList, ContentPack &content);

/*
================
LoadContentPack

Loads a full content pack from XML into content, including settings, attract-mode songs, and leaderboard mappings
================
*/
void LoadContentPack(ContentPack &content, const TiXmlNode &root)
{
    LoadDownloadContentPack(content, root);
    const TiXmlNode *game_settings = root.FirstChild("Game_settings");
    ASSERT(67, game_settings);
    const TiXmlElement *game_settingsE = game_settings->ToElement();
    ASSERT(69, game_settingsE);
    LoadGameSettings(*game_settingsE, content);
    const TiXmlNode *attractSongs = root.FirstChild("AttractModeSong_table");
    ASSERT(74, attractSongs);
    const TiXmlElement *attractSongsE = attractSongs->ToElement();
    ASSERT(76, attractSongsE);
    LoadAttrackModeSongList(*attractSongsE, content);
    const TiXmlNode *leaderboardData = root.FirstChild("Leaderboard_table");
    ASSERT(81, leaderboardData);
    const TiXmlElement *leaderboardDataE = leaderboardData->ToElement();
    ASSERT(83, leaderboardDataE);
    LoadLeaderboardDataList(*leaderboardDataE, content);
}

/*
================
LoadDownloadContentPack

Loads artists, songs, audio-visual entries, song groups, and skins from a content pack XML node
================
*/
void LoadDownloadContentPack(ContentPack &content, const TiXmlNode &root)
{
    const TiXmlNode *artists = root.FirstChild("Artist_table");
    ASSERT(94, artists);
    const TiXmlElement *artistsE = artists->ToElement();
    ASSERT(96, artistsE);
    LoadArtists(*artistsE, content);
    const TiXmlNode *songDatas = root.FirstChild("SongData_table");
    ASSERT(101, songDatas);
    const TiXmlElement *songDatasE = songDatas->ToElement();
    ASSERT(103, songDatasE);
    LoadSongDataList(*songDatasE, content);
    const TiXmlNode *AVs = root.FirstChild("AV_table");
    ASSERT(108, AVs);
    const TiXmlElement *AVsE = AVs->ToElement();
    ASSERT(110, AVsE);
    LoadAVList(*AVsE, content);
    const TiXmlNode *songs = root.FirstChild("Song_table");
    ASSERT(115, songs);
    const TiXmlElement *songsE = songs->ToElement();
    ASSERT(117, songsE);
    LoadSongList(*songsE, content);
    const TiXmlNode *songGroups = root.FirstChild("SongGroup_table");
    ASSERT(122, songGroups);
    const TiXmlElement *songGroupsE = songGroups->ToElement();
    ASSERT(124, songGroupsE);
    LoadSongGroupList(*songGroupsE, content);
    const TiXmlNode *frontend_skin = root.FirstChild("Frontend_skins");
    ASSERT(129, frontend_skin);
    const TiXmlElement *fronetndE = frontend_skin->ToElement();
    ASSERT(131, fronetndE);
    LoadFrontendSkinList(*fronetndE, content);
    const TiXmlNode *game_skins = root.FirstChild("Game_skins");
    ASSERT(136, game_skins);
    const TiXmlElement *game_skinsE = game_skins->ToElement();
    ASSERT(138, game_skinsE);
    LoadGameSkinList(*game_skinsE, content);
}

/*
================
LoadArtists

Reads each artist element from the table and appends artists not already in content
================
*/
static void LoadArtists(const TiXmlElement &xmlList, ContentPack &content)
{
    const char *elementName = "Artist";
    const TiXmlNode *xmlArtist = xmlList.FirstChild(elementName);
    while (xmlArtist != NULL)
    {
        const TiXmlElement *element = xmlArtist->ToElement();
        ASSERT(154, element);
        Artist a = LoadArtist(*element);
        bool artistExists = ArtistExists(content, a);
        if (!artistExists)
        {
            content.m_artists.push_back(a);
        }
        xmlArtist = xmlArtist->NextSibling(elementName);
    }
}

/*
================
LoadArtist

Constructs an Artist from the id, name, and gender attributes of an XML element
================
*/
static Artist LoadArtist(const TiXmlElement &element)
{
    const char *id = element.Attribute("id");
    ASSERT(169, id);
    const char *name = element.Attribute("name");
    ASSERT(171, name);
    std::string gender(element.Attribute("gender"));
    int ArtistGender = gender == "male" ? ARTIST_GENDER_MALE : ARTIST_GENDER_FEMALE;
    Artist a(id, name, ArtistGender);
    return a;
}

/*
================
ArtistExists

Returns true if content already contains an artist with the same ID
================
*/
static bool ArtistExists(ContentPack &content, Artist &artist)
{
    std::vector<Artist>::iterator it;
    for (it = content.m_artists.begin(); it != content.m_artists.end(); ++it)
    {
        if (it->GetID() == artist.GetID())
        {
            return true;
        }
    }
    return false;
}

/*
================
LoadSongDataList

Reads each SongData element from the table and appends it to content
================
*/
static void LoadSongDataList(const TiXmlElement &xmlList, ContentPack &content)
{
    const char *elementName = "SongData";
    const TiXmlNode *xmlSongData = xmlList.FirstChild(elementName);
    while (xmlSongData != NULL)
    {
        const TiXmlElement *element = xmlSongData->ToElement();
        ASSERT(210, element);
        SongData a = LoadSongData(*element, content);
        content.m_songData.push_back(a);
        xmlSongData = xmlSongData->NextSibling(elementName);
    }
}

/*
================
LoadSongData

Constructs a SongData entry from the id, name, and filename attributes of an XML element
================
*/
static SongData LoadSongData(const TiXmlElement &element, ContentPack &content)
{
    const char *id = element.Attribute("id");
    ASSERT(223, id);
    const char *name = element.Attribute("name");
    ASSERT(226, name);
    const char *filename = element.Attribute("filename");
    ASSERT(229, filename);
    SongData a(id, name, filename);
    return a;
}

/*
================
LoadAVList

Reads each AV element from the table and appends the audio-visual entry to content
================
*/
static void LoadAVList(const TiXmlElement &xmlList, ContentPack &content)
{
    const char *elementName = "AV";
    const TiXmlNode *xmlAV = xmlList.FirstChild(elementName);
    while (xmlAV != NULL)
    {
        const TiXmlElement *element = xmlAV->ToElement();
        ASSERT(247, element);
        AudioVisual a = LoadAV(*element);
        content.m_audioVisual.push_back(a);
        xmlAV = xmlAV->NextSibling(elementName);
    }
}

/*
================
LoadAV

Constructs an AudioVisual entry from the id, video_filename, and thumb_filename attributes of an XML element
================
*/
static AudioVisual LoadAV(const TiXmlElement &element)
{
    const char *id = element.Attribute("id");
    ASSERT(259, id);
    const char *vid_name = element.Attribute("video_filename");
    ASSERT(261, vid_name);
    const char *thumb_name = element.Attribute("thumb_filename");
    ASSERT(263, thumb_name);
    AudioVisual a(id, vid_name, thumb_name);
    return a;
}

/*
================
LoadSongList

Reads each Song element from the table into content and verifies that all song IDs are unique
================
*/
static void LoadSongList(const TiXmlElement &xmlList, ContentPack &content)
{
    const char *elementName = "Song";
    const TiXmlNode *xmlSong = xmlList.FirstChild(elementName);
    while (xmlSong != NULL)
    {
        const TiXmlElement *element = xmlSong->ToElement();
        ASSERT(281, element);
        Song *s = LoadSong(*element, content);
        content.m_songs.push_back(s);
        xmlSong = xmlSong->NextSibling(elementName);
    }
    AssertNoDuplicateSongIds(content.m_songs);
}

/*
================
LoadSong

Creates a Song from an XML element, resolves its audio-visual and artist references, and attaches its vocal part data
================
*/
static Song *LoadSong(const TiXmlElement &songElement, ContentPack &content)
{
    const char *id = songElement.Attribute("id");
    const char *name = songElement.Attribute("name");
    std::string av_id(songElement.Attribute("av_id"));
    AudioVisual *av = content.GetAudioVisual(av_id);
    const char *artist_id = songElement.Attribute("artist_id");
    Artist *artist = content.GetArtist(artist_id);
    const char *lenience_str = songElement.Attribute("lenience");
    float lenience = (float) atof(lenience_str);
    Song *s = new Song(id, name, av, artist, lenience);
    const char *elementName = "SongData";
    const TiXmlNode *xmlData = songElement.FirstChild(elementName);
    while (xmlData != NULL)
    {
        const TiXmlElement *element = xmlData->ToElement();
        ASSERT(329, element);
        const char *id = element->Attribute("id");
        int song_part = SONG_PART_SOLO;
        std::string part(element->Attribute("part"));
        if (part == "solo")
        {
            song_part = SONG_PART_SOLO;
        }
        else if (part == "part1")
        {
            song_part = SONG_PART_1;
        }
        else if (part == "part2")
        {
            song_part = SONG_PART_2;
        }
        else
        {
            ASSERT(349, false);
        }
        SongData *sd = content.GetSongData(id);
        s->SetSongPartData(song_part, sd);
        xmlData = xmlData->NextSibling(elementName);
    }
    return s;
}

/*
================
AssertNoDuplicateSongIds

Checks every pair of songs for matching IDs, logs any duplicate song names, and asserts that none exist
================
*/
static void AssertNoDuplicateSongIds(std::vector<Song*> &songs)
{
    unsigned int num = songs.size();
    for (unsigned int i = 0; i < num; i++)
    {
        Song *a = songs.at(i);
        for (unsigned int j = 0; j < num; j++)
        {
            Song *b = songs.at(j);
            if (i == j)
            {
                continue;
            }
            bool dupe = a->GetID() == b->GetID();
            if (dupe)
            {
                zoePrintf("Duplicate song ids:\n");
                zoePrintf("%s\n", a->GetName().c_str());
                zoePrintf("%s\n", b->GetName().c_str());
            }
            ASSERT(380, !dupe);
        }
    }
}

/*
================
LoadSongGroupList

Reads each Group element from the table and appends the loaded SongGroup to content
================
*/
static void LoadSongGroupList(const TiXmlElement &xmlList, ContentPack &content)
{
    const char *elementName = "Group";
    const TiXmlNode *xmlSongGroup = xmlList.FirstChild(elementName);
    while (xmlSongGroup != NULL)
    {
        const TiXmlElement *element = xmlSongGroup->ToElement();
        ASSERT(397, element);
        SongGroup a = LoadSongGroup(*element, content);
        content.m_songsGroup.push_back(a);
        xmlSongGroup = xmlSongGroup->NextSibling(elementName);
    }
}

/*
================
LoadSongGroup

Creates a SongGroup from an XML element and populates it with the songs referenced by its child Song elements
================
*/
static SongGroup LoadSongGroup(const TiXmlElement &element, ContentPack &content)
{
    const char *id = element.Attribute("id");
    ASSERT(408, id);
    const char *name = element.Attribute("name");
    ASSERT(410, name);
    SongGroup a(id, name);
    const char *elementName = "Song";
    const TiXmlNode *xmlData = element.FirstChild(elementName);
    while (xmlData != NULL)
    {
        const TiXmlElement *element = xmlData->ToElement();
        ASSERT(422, element);
        const char *id = element->Attribute("id");
        Song *s = content.GetSong(id);
        a.m_songs.push_back(s);
        xmlData = xmlData->NextSibling(elementName);
    }
    return a;
}

/*
================
LoadFrontendSkinList

Reads each Skin element from the table and appends the loaded FrontendSkin to content
================
*/
static void LoadFrontendSkinList(const TiXmlElement &xmlList, ContentPack &content)
{
    const char *elementName = "Skin";
    const TiXmlNode *xmlSkin = xmlList.FirstChild(elementName);
    while (xmlSkin != NULL)
    {
        const TiXmlElement *element = xmlSkin->ToElement();
        ASSERT(445, element);
        FrontendSkin s = LoadFrontendSkin(*element, content);
        content.m_feSkins.push_back(s);
        xmlSkin = xmlSkin->NextSibling(elementName);
    }
}

/*
================
LoadFrontendSkin

Constructs a FrontendSkin from the id, root, name, icon, and banner attributes of an XML element
================
*/
static FrontendSkin LoadFrontendSkin(const TiXmlElement &xmlList, ContentPack &content)
{
    const char *id = xmlList.Attribute("id");
    ASSERT(456, id);
    const char *root = xmlList.Attribute("root");
    ASSERT(459, root);
    const char *name = xmlList.Attribute("name");
    ASSERT(462, name);
    const char *icon = xmlList.Attribute("icon");
    ASSERT(465, icon);
    const char *banner = xmlList.Attribute("banner");
    ASSERT(468, banner);
    FrontendSkin s(id, root, name, icon, banner);
    return s;
}

/*
================
LoadGameSkinList

Reads each Skin element from the table and appends the loaded GameSkin to content
================
*/
static void LoadGameSkinList(const TiXmlElement &xmlList, ContentPack &content)
{
    const char *elementName = "Skin";
    const TiXmlNode *xmlSkin = xmlList.FirstChild(elementName);
    while (xmlSkin != NULL)
    {
        const TiXmlElement *element = xmlSkin->ToElement();
        ASSERT(486, element);
        GameSkin s = LoadGameSkin(*element, content);
        content.m_gameSkins.push_back(s);
        xmlSkin = xmlSkin->NextSibling(elementName);
    }
}

/*
================
LoadGameSkin

Constructs a GameSkin from the id attribute of an XML element
================
*/
static GameSkin LoadGameSkin(const TiXmlElement &xmlList, ContentPack &content)
{
    const char *id = xmlList.Attribute("id");
    GameSkin s(id);
    return s;
}

/*
================
LoadGameSettings

Reads each Setting element from the table and applies it to content
================
*/
static void LoadGameSettings(const TiXmlElement &xmlList, ContentPack &content)
{
    const char *elementName = "Setting";
    const TiXmlNode *xmlSetting = xmlList.FirstChild(elementName);
    while (xmlSetting != NULL)
    {
        const TiXmlElement *element = xmlSetting->ToElement();
        ASSERT(513, element);
        LoadGameSetting(*element, content);
        xmlSetting = xmlSetting->NextSibling(elementName);
    }
}

/*
================
LoadGameSetting

Applies a single game_name, frontend_Skin, or game_skin setting from an XML element to content
================
*/
static void LoadGameSetting(const TiXmlElement &element, ContentPack &content)
{
    const char *name = element.Attribute("name");
    ASSERT(523, name);
    const char *value = element.Attribute("value");
    // BUG: checks name a second time instead of value; a missing value attribute passes NULL to std::string
    ASSERT(525, name);
    std::string strName(name);
    if (strName == "game_name")
    {
        content.m_gameName = value;
    }
    if (strName == "frontend_Skin")
    {
        AssertFESkinExists(content, value);
        content.m_selectedFrontendSkinID = value;
    }
    if (strName == "game_skin")
    {
        content.m_selectedGameSkinID = value;
    }
}

/*
================
AssertFESkinExists

Asserts that content contains a front-end skin with the given ID, logging a message if none matches
================
*/
static void AssertFESkinExists(ContentPack &content, const std::string &name)
{
    bool found = false;
    std::vector<FrontendSkin> skins(content.m_feSkins);
    std::vector<FrontendSkin>::iterator it = skins.begin();
    while (it != skins.end())
    {
        FrontendSkin &skin = *it;
        ++it;
        bool match = skin.GetID() == name;
        if (match)
        {
            found = true;
            break;
        }
    }
    if (!found)
    {
        zoePrintf("Could not find a Frontend Skin called '%s'\n", name.c_str());
        zoePrintf("Check your capitalisation\n");
    }
    ASSERT(569, found);
}

/*
================
LoadAttrackModeSongList

Loads the attract-mode song IDs from the XML table that match loaded songs, falling back to all songs with numeric IDs below 1000 if none match
================
*/
static void LoadAttrackModeSongList(const TiXmlElement &xmlList, ContentPack &content)
{
    const char *elmName = "Song";
    const TiXmlNode *xmlSong = xmlList.FirstChild(elmName);
    unsigned int i;
    std::string songId;
    const unsigned int songsNum = content.m_songs.size();
    while (xmlSong != NULL)
    {
        const TiXmlElement *element = xmlSong->ToElement();
        ASSERT(591, element != NULL);
        songId = LoadAttrackModeSongId(*element, content);
        for (i = 0; i < songsNum; i++)
        {
            if (content.m_songs[i]->GetID() == songId)
            {
                content.m_attractModeSongs.push_back(songId);
            }
        }
        xmlSong = xmlSong->NextSibling(elmName);
    }
    if (content.m_attractModeSongs.empty())
    {
        for (i = 0; i < songsNum; i++)
        {
            int id = atoi(content.m_songs[i]->GetID().c_str());
            if (id < 1000)
            {
                content.m_attractModeSongs.push_back(content.m_songs[i]->GetID());
            }
        }
        ASSERT(620, !content.m_attractModeSongs.empty());
    }
}

/*
================
LoadAttrackModeSongId

Returns the song ID from an attract-mode Song XML element
================
*/
static std::string LoadAttrackModeSongId(const TiXmlElement &songElement, ContentPack &content)
{
    const char *songId = songElement.Attribute("id");
    ASSERT(629, songId != NULL);
    return songId;
}

/*
================
LoadLeaderboardDataList

Finds the Mappings child of the leaderboard table and loads its song-to-leaderboard mappings into content
================
*/
static void LoadLeaderboardDataList(const TiXmlElement &xmlList, ContentPack &content)
{
    const TiXmlNode *leaderboardMappings = xmlList.FirstChild("Mappings");
    ASSERT(642, leaderboardMappings);
    const TiXmlElement *leaderboardMappingsE = leaderboardMappings->ToElement();
    ASSERT(644, leaderboardMappingsE);
    LoadLeaderboardDataMappings(*leaderboardMappingsE, content);
}

/*
================
LoadLeaderboardDataMappings

Reads each Map element from the Mappings table and loads its song-to-leaderboard mapping into content
================
*/
static void LoadLeaderboardDataMappings(const TiXmlElement &xmlList, ContentPack &content)
{
    const char *elementName = "Map";
    const TiXmlNode *xmlSkin = xmlList.FirstChild(elementName);
    while (xmlSkin != NULL)
    {
        const TiXmlElement *element = xmlSkin->ToElement();
        ASSERT(657, element);
        LoadLeaderboardDataMapping(*element, content);
        xmlSkin = xmlSkin->NextSibling(elementName);
    }
}

/*
================
LoadLeaderboardDataMapping

Adds a song-to-leaderboard ID mapping from a Map XML element to content's leaderboard data
================
*/
static void LoadLeaderboardDataMapping(const TiXmlElement &xmlList, ContentPack &content)
{
    const char *song_id = xmlList.Attribute("song");
    const char *leaderboard_id = xmlList.Attribute("leaderboard");
    content.m_leaderboardData.AddSongMapping(song_id, leaderboard_id);
}
}
