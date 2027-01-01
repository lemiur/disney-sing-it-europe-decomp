// AcademyLesson.cpp -- academy lesson screen that plays voiceover videos through five lesson phases and unlocks the next lesson

#include "game.h"
#include "zoeMath.h"

enum LessonVO
{
    VO_INTRO,
    VO_FAILURE,
    VO_EASY_SUCCESS,
    VO_HARD_SUCCESS,
    VO_HARD_SUCCESS_FIRSTTIME,
    LESSON_VO_COUNT
};

const char *LessonVO[4][LESSON_VO_COUNT] =
{
    { "Pitch_Intro", "Pitch_Lose", "Pitch_Win", "Pitch_Outro", "Pitch_Outro_FirstTime" },
    { "Accuracy_Intro", "Accuracy_Lose", "Accuracy_Win", "Accuracy_Outro", "Accuracy_Outro_FirstTime" },
    { "Breathing_Intro", "Breathing_Lose", "Breathing_Win", "Breathing_Outro", "Breathing_Outro_FirstTime" },
    { "Harmony_Intro", "Harmony_Lose", "Harmony_Win", "Harmony_Outro", "Harmony_Outro_FirstTime" }
};
const char *Info[5] =
{
    "[ Phase: Introduction. ]", "[ Phase: Attempt on easy song. ]", "[ Phase: Outcome of easy song. ]", "[ Phase: Attempt on hard song. ]",
    "[ Phase: Outcome of hard song. ]"
};
static unsigned int RED = Frontend::RED_MASK | Frontend::ALPHA_MASK;

namespace Frontend
{
/*
================
LessonScreen::LessonScreen

Creates a lesson screen for the given lesson with instant transitions and no active video
================
*/
LessonScreen::LessonScreen(const std::string &name, LessonScreen::E_Lesson lesson)
    : m_Lesson(lesson)
{
    m_name = name;
    m_transitionOnTime = 0.0f;
    m_transitionOffTime = 0.0f;
    m_Video = NULL;
}

/*
================
LessonScreen::~LessonScreen
================
*/
LessonScreen::~LessonScreen()
{
}

/*
================
LessonScreen::Update

While active, waits for the intro, then plays the win video after the easy timer and the appropriate outro after the hard timer.
Once the outro stops or is absent, marks the lesson done, unlocks the next lesson if there is one and goes back.
================
*/
void LessonScreen::Update(const float elapsed)
{
    Screen::Update(elapsed);

    if (m_screenState != Screen_Active)
    {
        return;
    }

    switch (m_Phase)
    {
    case INTRO:
        if (m_Video == NULL || !m_Video->IsPlaying())
        {
            StopVideo();
            m_Timer = 0.0f;
            m_Phase = ATTEMPT_ON_EASY;
        }
        break;

    case ATTEMPT_ON_EASY:
        m_Timer += elapsed;
        if (m_Timer > 4.0f)
        {
            const Academy::VOTable::Record *rec = Academy::VOTable::GetInstance()->GetRecord(LessonVO[m_Lesson][VO_EASY_SUCCESS]);
            ASSERT(121, rec != NULL);
            m_Video = g_videoSystem->CreateVideo(rec->m_filename, VIDEO_USE_SOUND | VIDEO_STREAM_FROM_DISK);
            if (m_Video != NULL)
            {
                m_Video->Play();
            }
            m_Phase = OUTCOME_OF_EASY;
        }
        break;

    case OUTCOME_OF_EASY:
        if (m_Video == NULL || !m_Video->IsPlaying())
        {
            StopVideo();
            m_Timer = 0.0f;
            m_Phase = ATTEMPT_ON_HARD;
        }
        break;

    case ATTEMPT_ON_HARD:
        m_Timer += elapsed;
        if (m_Timer > 4.0f)
        {
            bool firstTime = true;
            Academy::PlayerData *pData = Academy::GetPlayerDataManager()->GetCurrPlayerData();
            switch (m_Lesson)
            {
            case PITCH:
                firstTime = !pData->Pitch()->IsDone();
                break;
            case ACCURACY:
                firstTime = !pData->Accuracy()->IsDone();
                break;
            case BREATHING:
                firstTime = !pData->Breathing()->IsDone();
                break;
            case HARMONY:
                firstTime = !pData->Harmony()->IsDone();
                break;
            }
            const Academy::VOTable::Record *rec = Academy::VOTable::GetInstance()->GetRecord(
                LessonVO[m_Lesson][firstTime ? VO_HARD_SUCCESS_FIRSTTIME : VO_HARD_SUCCESS]);
            ASSERT(167, rec != NULL);
            m_Video = g_videoSystem->CreateVideo(rec->m_filename, VIDEO_USE_SOUND | VIDEO_STREAM_FROM_DISK);
            if (m_Video != NULL)
            {
                m_Video->Play();
            }
            m_Phase = OUTRO;
        }
        break;

    case OUTRO:
        if (m_Video == NULL || !m_Video->IsPlaying())
        {
            StopVideo();
            Academy::PlayerData *pData = Academy::GetPlayerDataManager()->GetCurrPlayerData();
            switch (m_Lesson)
            {
            case PITCH:
                pData->Pitch()->SetDone();
                pData->Accuracy()->Unlock();
                break;
            case ACCURACY:
                pData->Accuracy()->SetDone();
                pData->Breathing()->Unlock();
                break;
            case BREATHING:
                pData->Breathing()->SetDone();
                pData->Harmony()->Unlock();
                break;
            case HARMONY:
                pData->Harmony()->SetDone();
                break;
            }
            TransitionBack();
        }
        break;
    }
}

/*
================
LessonScreen::UpdateTransition
================
*/
bool LessonScreen::UpdateTransition(const float elapsed, float time, int direction)
{
    return Screen::UpdateTransition(elapsed, time, direction);
}

/*
================
LessonScreen::UpdateInput

Leaves the lesson when the player presses back, or skips the current voiceover video when the player presses go
================
*/
void LessonScreen::UpdateInput()
{
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        if (pad->IsPressed(zoePad::Pad::kBack, 0))
        {
            TransitionBack();
        }
        if (pad->IsPressed(zoePad::Pad::kGo, 0))
        {
            StopVideo();
        }
    }
}

/*
================
LessonScreen::UpdateActive
================
*/
void LessonScreen::UpdateActive(const float elapsed)
{
    Screen::UpdateActive(elapsed);
}

/*
================
LessonScreen::Draw

Draws the loaded video or a cream background, then the phase label and the base screen
================
*/
void LessonScreen::Draw()
{
    if (m_Video != NULL)
    {
        m_Video->Render(0.0f, 0.0f, xPos(1.0f), yPos(1.0f));
    }
    else
    {
        zoeGlColor(NICE_CREME);
        zoeGlDrawQuadTL(0.0f, 0.0f, 0.0f, xPos(1.0f), yPos(1.0f));
    }
    DrawInfo(xPos(0.2f), yPos(0.85f), xPos(0.8f), yPos(0.92f), Info[m_Phase], 0x11111111, 0xFFFFFFFF);
    Screen::Draw();
}

/*
================
LessonScreen::OnEnter

Starts the intro phase and plays its video if creation succeeds
================
*/
void LessonScreen::OnEnter()
{
    Screen::OnEnter();
    const Academy::VOTable::Record *rec = Academy::VOTable::GetInstance()->GetRecord(LessonVO[m_Lesson][VO_INTRO]);
    ASSERT(296, rec != NULL);
    m_Video = g_videoSystem->CreateVideo(rec->m_filename, VIDEO_USE_SOUND | VIDEO_STREAM_FROM_DISK);
    if (m_Video != NULL)
    {
        m_Video->Play();
    }
    m_Phase = INTRO;
}

/*
================
LessonScreen::OnExit
================
*/
void LessonScreen::OnExit()
{
    Screen::OnExit();
}

/*
================
LessonScreen::OnActive
================
*/
void LessonScreen::OnActive()
{
}

/*
================
LessonScreen::OnDeactive
================
*/
void LessonScreen::OnDeactive()
{
    StopVideo();
}

/*
================
LessonScreen::LoadAssets
================
*/
void LessonScreen::LoadAssets()
{
}

/*
================
LessonScreen::UnloadAssets
================
*/
void LessonScreen::UnloadAssets()
{
}

/*
================
LessonScreen::StopVideo

Stops and removes the current voiceover video if one is loaded
================
*/
void LessonScreen::StopVideo()
{
    if (m_Video != NULL)
    {
        if (m_Video->IsPlaying())
        {
            m_Video->Stop();
        }
        g_videoSystem->RemoveVideo(m_Video);
        m_Video = NULL;
    }
}
}
