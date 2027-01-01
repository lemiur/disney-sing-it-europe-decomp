// Asset.cpp -- loading binary assets from an index file and creating textures from them

#include "game.h"

namespace Data
{
static void Init(Asset &a);
static void ReadIndex(const std::string &filename, std::list<std::string> &lines);
static void LoadAssets(std::list<std::string> &lines, const std::string &path, std::map<std::string, Asset> &set);
static void LoadSingleAsset(const std::string &filename, const std::string &path, Asset &a);

/*
================
Asset::Asset

Creates an empty asset with no name or loaded data
================
*/
Asset::Asset()
{
    Init(*this);
}

/*
================
Asset::Asset

Copies an asset's name and checks that the source holds no loaded data yet
================
*/
Asset::Asset(const Asset &other)
    : m_name(other.m_name)
{
    Init(*this);
    ASSERT(24, ! (other.m_bytes || other.m_size));
}

/*
================
Asset::Asset

Creates an unloaded asset with the given name
================
*/
Asset::Asset(std::string &name)
    : m_name(name)
{
    Init(*this);
}

/*
================
Init

Clears an asset's data pointer and size
================
*/
static void Init(Asset &a)
{
    a.m_bytes = NULL;
    a.m_size = 0;
}

/*
================
Asset::~Asset

Frees the asset's loaded buffer if present and resets its size
================
*/
Asset::~Asset()
{
    if (m_bytes != NULL)
    {
        // BUG: LoadSingleAsset allocates with new[], so this should be delete[]
        delete m_bytes;
        m_bytes = NULL;
    }
    m_size = 0;
}

/*
================
LoadAssetsFromIndex

Reads a list of asset filenames from an index file and loads each asset from the index's directory into the map
================
*/
void LoadAssetsFromIndex(const std::string &index, std::map<std::string, Asset> &set)
{
    std::string path("");
    unsigned int LastForwardSlash = std::string::npos;
    LastForwardSlash = index.find_last_of("/");
    path = index.substr(0, LastForwardSlash);
    path += "/";
    std::list<std::string> lines;
    ReadIndex(index, lines);
    LoadAssets(lines, path, set);
}

/*
================
ReadIndex

Reads the file names of an index file and appends them to the list
================
*/
static void ReadIndex(const std::string &filename, std::list<std::string> &lines)
{
    zoeDisk::Loader l(filename.c_str());
    while (l.Remaining() != 0)
    {
        std::string s = zoeDisk::ReadString(l);
        lines.push_back(s);
    }
}

/*
================
LoadAssets

Consumes filenames from the list and loads each file from the given directory into the asset map
================
*/
static void LoadAssets(std::list<std::string> &lines, const std::string &path, std::map<std::string, Asset> &set)
{
    std::list<std::string>::iterator it = lines.begin();
    while (!lines.empty())
    {
        std::string filename = *lines.begin();
        lines.pop_front();
        {
            Asset a(filename);
            set[filename] = a;
        }
        Asset &a = set[filename];
        LoadSingleAsset(filename, path, a);
    }
}

/*
================
LoadSingleAsset

Reads an entire file from disk into a newly allocated buffer and stores it in the asset
================
*/
static void LoadSingleAsset(const std::string &filename, const std::string &path, Asset &a)
{
    std::string full_filename = path + filename;
    zoeDisk::Loader l(full_filename);
    unsigned int size = l.Remaining();
    a.m_size = size;
    char *buf = new char[size];
    l.Read(buf, size);
    a.m_bytes = buf;
}

/*
================
GetTextureFromAssetSet

Looks up an asset by filename in the map and uploads its bytes as a texture, returning the texture handle
================
*/
unsigned int GetTextureFromAssetSet(const std::map<std::string, Asset> &assets, const char *filename)
{
    std::map<std::string, Asset>::const_iterator it = assets.find(filename);
    ASSERT(122, it != assets.end());
    const Asset &asset = it->second;
    unsigned int size = asset.m_size;
    ASSERT(125, size);
    const char *buf = asset.m_bytes;
    ASSERT(127, buf);
    unsigned int tex = zoeGlLoadTexture(buf, size);
    ASSERT(129, tex);
    return tex;
}
}
