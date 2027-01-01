// PlayerData.h -- a player's Academy progress across the warm-up and lessons

#include "game.h"

namespace Academy
{
/*
================
WarmUpData::SetFinished
================
*/
inline void WarmUpData::SetFinished()
{
    m_Finished = true;
}

/*
================
WarmUpData::WarmUpData

The warm-up starts unfinished
================
*/
inline WarmUpData::WarmUpData()
    : m_Finished(false)
{
}

/*
================
LessonData::SetDone
================
*/
inline void LessonData::SetDone()
{
    m_Done = true;
}

/*
================
LessonData::IsDone
================
*/
inline bool LessonData::IsDone() const
{
    return m_Done;
}

/*
================
LessonData::Unlock
================
*/
inline void LessonData::Unlock()
{
    m_Locked = false;
}

/*
================
LessonData::IsLocked
================
*/
inline bool LessonData::IsLocked() const
{
    return m_Locked;
}

/*
================
LessonData::LessonData

A lesson starts undone and unlocked. Nothing locks it later.
================
*/
inline LessonData::LessonData()
    : m_Done(false), m_Locked(false)
{
}

/*
================
PlayerData::WarmUp
================
*/
inline WarmUpData *PlayerData::WarmUp()
{
    return &m_WarmUp;
}

/*
================
PlayerData::Pitch
================
*/
inline LessonData *PlayerData::Pitch()
{
    return &m_Pitch;
}

/*
================
PlayerData::Accuracy
================
*/
inline LessonData *PlayerData::Accuracy()
{
    return &m_Accuracy;
}

/*
================
PlayerData::Breathing
================
*/
inline LessonData *PlayerData::Breathing()
{
    return &m_Breathing;
}

/*
================
PlayerData::Harmony
================
*/
inline LessonData *PlayerData::Harmony()
{
    return &m_Harmony;
}
}
