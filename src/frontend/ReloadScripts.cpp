// ReloadScripts.cpp -- reloading the frontend skin's script resources on the fly

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
static void StripUDRs(std::list<glScene::Component*> &all, std::list<glScene::Component*> &userDatas);
static void DropAll(std::list<glScene::Component*> &l);

/*
================
ReloadScriptsOnButtonHold

Ignores held buttons in this build
================
*/
void ReloadScriptsOnButtonHold(Frontend &f)
{
    zoePad::Pad *pad;
    static unsigned int timer = 0;
    static const unsigned int threshold = 1;
    zoePad::Pad::ButtonId button;
}

/*
================
ReloadScripts

Unloads the skin world's user data, hides the background during the reload and then enables it
================
*/
static void ReloadScripts(Frontend &frontend)
{
    std::list<glScene::Component*> &components = frontend.GetSkinWorld()->m_components;
    std::list<glScene::Component*> UDRs;
    StripUDRs(components, UDRs);
    DropAll(UDRs);
    // BUG: the loader wants the folder of the skin, which is GetRoot(). Nothing calls this function.
    const std::string &dir = frontend.GetSkin()->GetID();
    frontend.SetDrawBackground(false);
    LoadListResources(UDRs, dir);
    frontend.SetDrawBackground(true);
}

/*
================
StripUDRs

Appends every UserDataResource component in all to userDatas without modifying all
================
*/
static void StripUDRs(std::list<glScene::Component*> &all, std::list<glScene::Component*> &userDatas)
{
    std::list<glScene::Component*>::iterator it = all.begin();
    while (it != all.end())
    {
        glScene::Component *c = *it;
        ++it;

        glScene::UserDataResource *udr = dynamic_cast<glScene::UserDataResource *>(c);
        if (udr == NULL)
        {
            continue;
        }

        userDatas.push_back(udr);
    }
}

/*
================
DropAll

Unloads each component in the list. Every entry must be a UserDataResource.
================
*/
static void DropAll(std::list<glScene::Component*> &l)
{
    std::list<glScene::Component*>::iterator it = l.begin();
    while (it != l.end())
    {
        glScene::Component *c = *it;
        ++it;

        glScene::UserDataResource *udf = dynamic_cast<glScene::UserDataResource *>(c);
        ASSERT(108, udf);

        udf->Unload();
    }
}
}
