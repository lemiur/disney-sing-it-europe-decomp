// Credits.h -- groups of entries on the credits screen: position, type, heading and text descriptions

#include "game.h"

namespace Frontend
{
/*
================
ICreditGroup::ICreditGroup
================
*/
inline ICreditGroup::ICreditGroup()
{
}

/*
================
ICreditGroup::~ICreditGroup
================
*/
inline ICreditGroup::~ICreditGroup()
{
}

/*
================
ICreditGroup::SetPosition
================
*/
inline void ICreditGroup::SetPosition(zoeMath::vector3 pos)
{
    m_position = pos;
}

/*
================
ICreditGroup::GetPosition
================
*/
inline zoeMath::vector3 ICreditGroup::GetPosition() const
{
    return m_position;
}

/*
================
ICreditGroup::GetType
================
*/
inline int ICreditGroup::GetType() const
{
    return m_type;
}

/*
================
CreditGroupHeadingText::SetHeading
================
*/
inline void CreditGroupHeadingText::SetHeading(const std::string &heading)
{
    m_heading = heading;
}

/*
================
CreditGroupHeadingText::GetNumTextDescriptions
================
*/
inline int CreditGroupHeadingText::GetNumTextDescriptions()
{
    return m_texts.size();
}
}
