// Loading.cpp -- collects, sorts, and loads disk resources for a scene's components

#include "game.h"
#include "zoeMath.h"

static void PopulateList(std::list<glScene::Component*> &components, std::list<glScene::Resource::LoadRequest> &l);
static bool cmp(glScene::Resource::LoadRequest a, glScene::Resource::LoadRequest b);
static void SortList(std::list<glScene::Resource::LoadRequest> &l);
static void LoadList(std::list<glScene::Resource::LoadRequest> &l, const std::string &dir);
static void LoadOneRequest(glScene::Resource::LoadRequest &req, const std::string &dir, unsigned int &total);

/*
================
LoadWorldResources

Loads every disk resource required by the components of a scene world
================
*/
void LoadWorldResources(glScene::World &world, const std::string &dir)
{
    LoadListResources(world.m_components, dir);
}

/*
================
LoadListResources

Collects, sorts, and loads the disk resources required by a list of scene components from dir
================
*/
void LoadListResources(std::list<glScene::Component*> &components, const std::string &dir)
{
    std::list<glScene::Resource::LoadRequest> l;
    PopulateList(components, l);
    SortList(l);
    LoadList(l, dir);
}

/*
================
PopulateList

Asks each component that is a scene resource to append its load requests to the list
================
*/
static void PopulateList(std::list<glScene::Component*> &components, std::list<glScene::Resource::LoadRequest> &l)
{
    std::list<glScene::Component*>::iterator it = components.begin();
    while (it != components.end())
    {
        glScene::Component *cmp = *it;
        glScene::Resource *res = dynamic_cast<glScene::Resource *>(cmp);
        if (res != NULL)
        {
            res->AddLoadRequests(l);
        }
        ++it;
    }
}

/*
================
cmp

Orders load requests alphabetically by filename
================
*/
static bool cmp(glScene::Resource::LoadRequest a, glScene::Resource::LoadRequest b)
{
    bool earlier = a.m_filename < b.m_filename;
    return earlier;
}

/*
================
SortList

Sorts the load request list by filename
================
*/
static void SortList(std::list<glScene::Resource::LoadRequest> &l)
{
    l.sort(cmp);
}

/*
================
LoadList

Loads each requested resource from dir and logs the bytes read and heap memory used
================
*/
static void LoadList(std::list<glScene::Resource::LoadRequest> &l, const std::string &dir)
{
    unsigned int total = 0;
    unsigned int heapBefore = AllocatedMemory();
    unsigned int size = l.size();
    zoePrintf("Loading %d resources\n", size);
    HeapReport();
    std::list<glScene::Resource::LoadRequest>::iterator it;
    for (it = l.begin(); it != l.end(); ++it)
    {
        LoadOneRequest(*it, dir, total);
    }
    zoePrintf("Total Resource Loading: %d bytes\n", total);
    HeapReport();
    unsigned int heapAfter = AllocatedMemory();
    unsigned int diff = heapAfter - heapBefore;
    zoePrintf("Resource loading used %d bytes of heap memory\n", diff);
}

/*
================
LoadOneRequest

Reads a single resource file from dir into a temporary buffer, adds its size to total, and passes the data to its loader callback
================
*/
static void LoadOneRequest(glScene::Resource::LoadRequest &req, const std::string &dir, unsigned int &total)
{
    ASSERT(108, ! req.m_filename.empty());
    std::string filename = dir + "/" + req.m_filename;
    zoeDisk::Loader l(filename);
    unsigned int size = l.Remaining();
    total += size;
    char *buf = new char[size];
    ASSERT(114, buf);
    l.Read(buf, size);
    if (size == 0)
    {
        zoePrintf("Zero size file: %s in %s\n", filename.c_str(), dir.c_str());
    }
    ASSERT(120, req.m_func);
    req.m_func(buf, size, req.m_data);
    delete[] buf;
}
