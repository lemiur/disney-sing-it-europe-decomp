// SingItLogic.h -- inline accessors and singleton lookup for the singing gameplay logic

#include "game.h"

/*
================
SingItLogic::InitParameters::InitParameters

Starts with no video pointer set
================
*/
inline SingItLogic::InitParameters::InitParameters()
    : m_video(NULL)
{
}

/*
================
SingItLogic::GetInstance

Returns the single SingItLogic instance, creating it on first call
================
*/
inline SingItLogic *SingItLogic::GetInstance()
{
    if (mp_Instance == NULL)
    {
        mp_Instance = new SingItLogic;
    }
    return mp_Instance;
}

/*
================
SingItLogic::GetTimer
================
*/
inline const float SingItLogic::GetTimer() const
{
    return m_timer;
}

/*
================
SingItLogic::GetPageLeadIn
================
*/
inline const float SingItLogic::GetPageLeadIn() const
{
    return m_pageLeadIn;
}

/*
================
SingItLogic::OnYourOwn
================
*/
inline bool SingItLogic::OnYourOwn()
{
    return m_OnYourOwn;
}

/*
================
SingItLogic::OnYourOwn
================
*/
inline void SingItLogic::OnYourOwn(const bool kValIn)
{
    m_OnYourOwn = kValIn;
}

/*
================
SingItLogic::GetCaretDampingRate
================
*/
inline const float SingItLogic::GetCaretDampingRate() const
{
    return m_caretDamping;
}
