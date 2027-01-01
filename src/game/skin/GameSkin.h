// GameSkin.h -- inline accessors for a gameplay skin's visual components

#include "game.h"

/*
================
GameSkin::GetLetterboxTop
================
*/
inline const std::string &GameSkin::GetLetterboxTop() const
{
    return m_letterbox_top;
}

/*
================
GameSkin::GetLetterboxBottom
================
*/
inline const std::string &GameSkin::GetLetterboxBottom() const
{
    return m_letterbox_bottom;
}

/*
================
GameSkin::GetProgressBar
================
*/
inline const GameSkin::ProgressBarComponents &GameSkin::GetProgressBar() const
{
    return m_progressbar;
}

/*
================
GameSkin::GetTheBugComponents
================
*/
inline const GameSkin::TheBugComponents &GameSkin::GetTheBugComponents() const
{
    return m_bugComponents;
}
