// AcademyUnlockAction.cpp -- action that marks a finished Academy lesson done and unlocks the next

#include "game.h"
#include "zoeMath.h"

namespace Academy
{
/*
================
AcademyUnlockAction::AcademyUnlockAction

Records the lesson just completed and the lesson to unlock when the action runs
================
*/
AcademyUnlockAction::AcademyUnlockAction(AcademyUnlockAction::E_Lesson current, AcademyUnlockAction::E_Lesson toUnlock)
    : m_current(current), m_toUnlock(toUnlock)
{
}

/*
================
AcademyUnlockAction::~AcademyUnlockAction
================
*/
AcademyUnlockAction::~AcademyUnlockAction()
{
}

/*
================
AcademyUnlockAction::Perform

Applies the completion and unlock choices independently. Either may be NONE.
================
*/
void AcademyUnlockAction::Perform()
{
    SetCurrentLessonDone();
    UnlockNextLesson();
}

/*
================
AcademyUnlockAction::SetCurrentLessonDone

Marks the current lesson finished in the active player's Academy data.
Finishing Harmony also records Sing It Pro completion on the active profile.
================
*/
void AcademyUnlockAction::SetCurrentLessonDone() const
{
    PlayerData *pData = GetPlayerDataManager()->GetCurrPlayerData();

    switch (m_current)
    {
    case WARMUP:
        pData->WarmUp()->SetFinished();
        break;
    case PITCH:
        pData->Pitch()->SetDone();
        break;
    case ACCURACY:
        pData->Accuracy()->SetDone();
        break;
    case BREATHING:
        pData->Breathing()->SetDone();
        break;
    case HARMONY:
        pData->Harmony()->SetDone();
        Profile_Space::getProfile()->SetCompletedInSingItPro();
        break;
    default:
        break;
    }
}

/*
================
AcademyUnlockAction::UnlockNextLesson

Unlocks the chosen lesson from Pitch through Harmony. Warm-up and NONE leave the data unchanged.
================
*/
void AcademyUnlockAction::UnlockNextLesson() const
{
    PlayerData *pData = GetPlayerDataManager()->GetCurrPlayerData();

    switch (m_toUnlock)
    {
    case PITCH:
        pData->Pitch()->Unlock();
        break;
    case ACCURACY:
        pData->Accuracy()->Unlock();
        break;
    case BREATHING:
        pData->Breathing()->Unlock();
        break;
    case HARMONY:
        pData->Harmony()->Unlock();
        break;
    default:
        break;
    }
}
}
