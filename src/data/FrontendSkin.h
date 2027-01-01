// FrontendSkin.h -- a front-end skin: its identifier, root, name, icon, and banner

#include "game.h"

namespace Data
{
/*
================
FrontendSkin::FrontendSkin

Stores the identifier, root, display name, icon, and banner of a front-end skin
================
*/
inline FrontendSkin::FrontendSkin(const std::string &id, const std::string &root, const std::string &name, const std::string &icon, const std::string &banner)
    : m_id(id), m_root(root), m_name(name), m_icon(icon), m_banner(banner)
{
}

/*
================
FrontendSkin::GetID
================
*/
inline const std::string &FrontendSkin::GetID() const
{
    return m_id;
}

/*
================
FrontendSkin::GetRoot
================
*/
inline const std::string &FrontendSkin::GetRoot() const
{
    return m_root;
}

/*
================
FrontendSkin::GetName
================
*/
inline const std::string &FrontendSkin::GetName() const
{
    return m_name;
}

/*
================
FrontendSkin::GetIcon
================
*/
inline const std::string &FrontendSkin::GetIcon() const
{
    return m_icon;
}

/*
================
FrontendSkin::GetBanner
================
*/
inline const std::string &FrontendSkin::GetBanner() const
{
    return m_banner;
}
}
