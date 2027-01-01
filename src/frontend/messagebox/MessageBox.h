// MessageBox.h -- front-end message box and its text options

#include "game.h"

namespace Frontend
{
/*
================
TextOption::GetLabel
================
*/
inline std::string TextOption::GetLabel() const
{
    return m_label;
}

/*
================
TextOption::SetLabel
================
*/
inline void TextOption::SetLabel(std::string val)
{
    m_label = val;
}

/*
================
MessageBox::IsActive
================
*/
inline bool MessageBox::IsActive() const
{
    return m_bActive;
}

/*
================
MessageBox::GetNumOptions
================
*/
inline const int MessageBox::GetNumOptions() const
{
    return m_nOptions;
}
}
