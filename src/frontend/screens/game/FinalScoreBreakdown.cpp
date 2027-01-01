// FinalScoreBreakdown.cpp -- post-song score breakdown screen showing multiplier tallies and rank crowns

#include "game.h"
#include "zoeMath.h"

static unsigned int RED = Frontend::RED_MASK | Frontend::ALPHA_MASK;

namespace Frontend
{
/*
================
FinalScoreBreakdown::FinalScoreBreakdown

Sets up the score tally speeds, rank thresholds, fade timings, colours, and
one-shot sound events for the breakdown screen. Targets HighScores next with
score submission enabled.
================
*/
FinalScoreBreakdown::FinalScoreBreakdown(const std::string &name)
{
    m_name = name;
    m_transitionOnTime = 0.3f;
    m_transitionOffTime = 0.3f;
    p1_pointsPerSec = 50000.0f;
    p2_pointsPerSec = 50000.0f;
    iterSleepTime = 0.7f;
    ScoreCategoryValues[0] = 250000;
    ScoreCategoryValues[1] = 500000;
    ScoreCategoryValues[2] = 750000;
    ScoreCategoryValues[3] = 1000000;
    ScoreCategoryValues[4] = 1250000;
    multiplyerinitcolor = 0x33333388;
    multiplyerwhiteburstcolor = 0xFFFFFFFF;
    finalcolor2x = 0xFFFFFFFF;
    finalcolor3x = 0xFFFFFFFF;
    finalcolor4x = 0xFFFFFFFF;
    multiplyerFadeTime = 0.3f;
    multiplyerBurstFadeTime = 0.3f;
    crownStartFadeTime = 1.0f;
    crownFadeTime = 0.1f;
    ResetOneFireSoundEvents();
    m_worldHelper.m_scriptName = "scripts/finscore.lua";
    m_nextScreen = "HighScores";
    m_submitHighScores = true;
    m_timeElapsed = 0.0f;
}

/*
================
FinalScoreBreakdown::~FinalScoreBreakdown
================
*/
FinalScoreBreakdown::~FinalScoreBreakdown()
{
}

/*
================
FinalScoreBreakdown::UpdateInput

Go sets the controller sleep time. Once player one finishes the 4x tally, Go reveals the ranking.
Pressing Go at the ranking starts the transition to the next screen.
================
*/
void FinalScoreBreakdown::UpdateInput()
{
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        if (pad->IsPressed(zoePad::Pad::kGo, 0))
        {
            zoePad::PadManager::SetAutoSleepTime(5);
            switch (final_score_stage)
            {
            case 0:
                if (p1_scorex4finish)
                {
                    final_score_stage++;
                    p1_scorex1finish = p1_scorex2finish = p1_scorex3finish = p1_scorex4finish = true;
                    m_worldHelper.RunGlSceneScript("showRanking");
                }
                break;
            case 1:
                TransitionTo(m_nextScreen);
                g_FE->SetDrawBackground(true);
                Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent(kFrontEndSoundScoreTableShrinking);
                if (pEvent != NULL)
                {
                    StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
                }
                break;
            }
        }
    }
}

/*
================
FinalScoreBreakdown::UpdateActive

Counts the scores by multiplier and animates the 2x, 3x and 4x labels. During ranking, reveals crowns and then the category text.
================
*/
void FinalScoreBreakdown::UpdateActive(const float elapsed)
{
    Screen::UpdateActive(elapsed);
    bool p1_2x_animation_fin = false;
    bool p1_3x_animation_fin = false;
    bool p1_4x_animation_fin = false;
    bool p2_2x_animation_fin = false;
    bool p2_3x_animation_fin = false;
    bool p2_4x_animation_fin = false;
    int b_SoundPlayed = 0;
    m_timeElapsed += elapsed;
    if (!p1_scorex1finish && !p2_scorex1finish)
    {
        if (p1_scoreIter < p1_scorex1amt)
        {
            p1_scoreIter += (int) (p1_pointsPerSec * elapsed);
            sprintf(buffer, "%d", p1_scoreIter);
            p1_scoreIterText->m_text = std::string(buffer);
            if (m_timeElapsed > 0.003125f)
            {
                PlaySound(kFrontEndSound_Basic_Score);
                m_timeElapsed = 0.0f;
                b_SoundPlayed = 1;
            }
        }
        else
        {
            if (p1_scorex1amt > 0)
            {
                p1_scoreIter = p1_scorex1amt;
                sprintf(buffer, "%d", p1_scorex1amt);
                p1_scoreIterText->m_text = std::string(buffer);
            }
            if (localSleepTime >= iterSleepTime)
            {
                localSleepTime = 0.0f;
                p1_scoreIter = 0;
                p1_scorex1finish = true;
            }
        }
        if (duetMode)
        {
            p1_scoreCalcHelp = p2_scoreCalcHelp = 0;
            if (p1_scorex1finish)
            {
                p1_scoreCalcHelp = p1_scorex1amt;
            }
            else
            {
                p1_scoreCalcHelp = p1_scoreIter;
            }
            if (p2_scorex1finish)
            {
                p2_scoreCalcHelp = p2_scorex1amt;
            }
            else
            {
                p2_scoreCalcHelp = p2_scoreIter;
            }
            sprintf(buffer, "%d", p1_scoreCalcHelp + p2_scoreCalcHelp);
        }
        if (p1_scorex1amt == 0)
        {
            sprintf(buffer, "%d", 0);
        }
        p1_finalScoreText->m_text = std::string(buffer);
        if (twoScoreBoards)
        {
            if (p2_scoreIter < p2_scorex1amt)
            {
                p2_scoreIter += (int) (p2_pointsPerSec * elapsed);
                sprintf(buffer, "%d", p2_scoreIter);
                p2_scoreIterText->m_text = std::string(buffer);
                if (b_SoundPlayed == 0)
                {
                    PlaySound(kFrontEndSound_Basic_Score);
                }
            }
            else
            {
                if (p2_scorex1amt > 0)
                {
                    p2_scoreIter = p2_scorex1amt;
                    sprintf(buffer, "%d", p2_scorex1amt);
                    p2_scoreIterText->m_text = std::string(buffer);
                }
                // BUG: never true. Player one's branch has just cleared localSleepTime, so player two never finishes a stage
                // and the next count starts from this one's value. The same happens in the 2x, 3x and 4x stages.
                if (localSleepTime >= iterSleepTime)
                {
                    localSleepTime = 0.0f;
                    p2_scoreIter = 0;
                    p2_scorex1finish = true;
                }
            }
            if (p1_scoreIter >= p1_scorex1amt && p2_scoreIter >= p2_scorex1amt)
            {
                localSleepTime += elapsed;
            }
            if (p2_scorex1amt == 0)
            {
                sprintf(buffer, "%d", 0);
            }
            p2_finalScoreText->m_text = std::string(buffer);
            // BUG: localSleepTime is incremented a second time per frame in two-scoreboard mode, halving the pause after 1x.
            if (p1_scoreIter >= p1_scorex1amt && p2_scoreIter >= p2_scorex1amt)
            {
                localSleepTime += elapsed;
            }
        }
        else if (p1_scoreIter >= p1_scorex1amt)
        {
            localSleepTime += elapsed;
        }
    }
    else if (!p1_scorex2finish && !p2_scorex2finish)
    {
        iterSleepTime = 0.3f;
        if (p1_scorex2amt > 0)
        {
            if (burstToWhite2x < multiplyerBurstFadeTime)
            {
                TweenColor(p1_multiplyer2xText, multiplyerinitcolor, multiplyerwhiteburstcolor, burstToWhite2x, multiplyerBurstFadeTime);
            }
            else if (burstToWhite2x < multiplyerBurstFadeTime + multiplyerFadeTime)
            {
                TweenColor(p1_multiplyer2xText, multiplyerwhiteburstcolor, finalcolor2x, burstToWhite2x - multiplyerBurstFadeTime, multiplyerFadeTime);
            }
            else
            {
                p1_2x_animation_fin = true;
            }
        }
        else
        {
            p1_2x_animation_fin = true;
        }
        if (p1_scoreIter < p1_scorex2amt)
        {
            p1_scoreIter += (int) (p1_pointsPerSec * elapsed);
            sprintf(buffer, "%d", p1_scoreIter);
            p1_scoreIterText->m_text = std::string(buffer);
            b_SoundPlayed = 1;
            PlaySound(&m_multiBonusX2[0]);
            PlaySound(kFrontEndSound_Bonus_2Cal);
        }
        else
        {
            if (p1_scorex2amt > 0)
            {
                p1_scoreIter = p1_scorex2amt;
                sprintf(buffer, "%d", p1_scorex2amt);
                p1_scoreIterText->m_text = std::string(buffer);
            }
            if (localSleepTime >= iterSleepTime)
            {
                p1_scoreIter = 0;
                localSleepTime = 0.0f;
                p1_scorex2finish = true;
            }
        }
        if (p1_scorex1amt + p1_scoreIter < p1_scorex1amt + p1_scorex2amt)
        {
            sprintf(buffer, "%d", p1_scorex1amt + p1_scoreIter);
        }
        else
        {
            sprintf(buffer, "%d", p1_scorex1amt + p1_scorex2amt);
        }
        if (p1_scorex2finish)
        {
            sprintf(buffer, "%d", p1_scorex1amt + p1_scorex2amt);
        }
        if (duetMode)
        {
            p1_scoreCalcHelp = p2_scoreCalcHelp = 0;
            if (p1_scorex2finish)
            {
                p1_scoreCalcHelp = p1_scorex1amt + p1_scorex2amt;
            }
            else if (p1_scorex2amt == 0)
            {
                p1_scoreCalcHelp = p1_scorex1amt;
            }
            else
            {
                p1_scoreCalcHelp = p1_scorex1amt + p1_scoreIter;
            }
            if (p2_scorex2finish)
            {
                p2_scoreCalcHelp = p2_scorex1amt + p2_scorex2amt;
            }
            else if (p2_scorex2amt == 0)
            {
                p2_scoreCalcHelp = p2_scorex1amt;
            }
            else
            {
                p2_scoreCalcHelp = p2_scorex1amt + p2_scoreIter;
            }
            sprintf(buffer, "%d", p1_scoreCalcHelp + p2_scoreCalcHelp);
        }
        p1_finalScoreText->m_text = std::string(buffer);
        if (twoScoreBoards)
        {
            if (p2_scorex2amt > 0)
            {
                if (burstToWhite2x < multiplyerBurstFadeTime)
                {
                    TweenColor(p2_multiplyer2xText, multiplyerinitcolor, multiplyerwhiteburstcolor, burstToWhite2x, multiplyerBurstFadeTime);
                }
                else if (burstToWhite2x < multiplyerBurstFadeTime + multiplyerFadeTime)
                {
                    TweenColor(p2_multiplyer2xText, multiplyerwhiteburstcolor, finalcolor2x, burstToWhite2x - multiplyerBurstFadeTime, multiplyerFadeTime);
                }
                else
                {
                    p2_2x_animation_fin = true;
                }
            }
            else
            {
                p2_2x_animation_fin = true;
            }
            if (p2_scoreIter < p2_scorex2amt)
            {
                p2_scoreIter += (int) (p2_pointsPerSec * elapsed);
                sprintf(buffer, "%d", p2_scoreIter);
                p2_scoreIterText->m_text = std::string(buffer);
                if (b_SoundPlayed == 0)
                {
                    PlaySound(&m_multiBonusX2[1]);
                    PlaySound(kFrontEndSound_Bonus_2Cal);
                }
            }
            else
            {
                if (p2_scorex2amt > 0)
                {
                    p2_scoreIter = p2_scorex2amt;
                    sprintf(buffer, "%d", p2_scorex2amt);
                    p2_scoreIterText->m_text = std::string(buffer);
                }
                if (localSleepTime >= iterSleepTime)
                {
                    localSleepTime = 0.0f;
                    p2_scoreIter = 0;
                    p2_scorex2finish = true;
                }
            }
            if (p2_scorex1amt + p2_scoreIter < p2_scorex1amt + p2_scorex2amt)
            {
                sprintf(buffer, "%d", p2_scorex1amt + p2_scoreIter);
            }
            else
            {
                sprintf(buffer, "%d", p2_scorex1amt + p2_scorex2amt);
            }
            if (p2_scorex2finish)
            {
                sprintf(buffer, "%d", p2_scorex1amt + p2_scorex2amt);
            }
            p2_finalScoreText->m_text = std::string(buffer);
            if (p1_scoreIter >= p1_scorex2amt && p2_scoreIter >= p2_scorex2amt && p1_2x_animation_fin && p2_2x_animation_fin)
            {
                localSleepTime += elapsed;
            }
        }
        else if (p1_scoreIter >= p1_scorex2amt && p1_2x_animation_fin)
        {
            localSleepTime += elapsed;
        }
        burstToWhite2x += elapsed;
    }
    else if (!p1_scorex3finish && !p2_scorex3finish)
    {
        iterSleepTime = 0.3f;
        if (p1_scorex3amt > 0)
        {
            if (burstToWhite3x < multiplyerBurstFadeTime)
            {
                TweenColor(p1_multiplyer3xText, multiplyerinitcolor, multiplyerwhiteburstcolor, burstToWhite3x, multiplyerBurstFadeTime);
            }
            else if (burstToWhite3x < multiplyerBurstFadeTime + multiplyerFadeTime)
            {
                TweenColor(p1_multiplyer3xText, multiplyerwhiteburstcolor, finalcolor3x, burstToWhite3x - multiplyerBurstFadeTime, multiplyerFadeTime);
            }
            else
            {
                p1_3x_animation_fin = true;
            }
        }
        else
        {
            p1_3x_animation_fin = true;
        }
        if (p1_scoreIter < p1_scorex3amt)
        {
            p1_scoreIter += (int) (p1_pointsPerSec * elapsed);
            sprintf(buffer, "%d", p1_scoreIter);
            p1_scoreIterText->m_text = std::string(buffer);
            b_SoundPlayed = 1;
            PlaySound(&m_multiBonusX3[0]);
            PlaySound(kFrontEndSound_Bonus_3Cal);
        }
        else
        {
            if (p1_scorex3amt > 0)
            {
                p1_scoreIter = p1_scorex3amt;
                sprintf(buffer, "%d", p1_scorex3amt);
                p1_scoreIterText->m_text = std::string(buffer);
            }
            if (localSleepTime >= iterSleepTime)
            {
                p1_scoreIter = 0;
                localSleepTime = 0.0f;
                p1_scorex3finish = true;
            }
        }
        if (p1_scorex1amt + p1_scorex2amt + p1_scoreIter < p1_scorex1amt + p1_scorex2amt + p1_scorex3amt)
        {
            sprintf(buffer, "%d", p1_scorex1amt + p1_scorex2amt + p1_scoreIter);
        }
        else
        {
            sprintf(buffer, "%d", p1_scorex1amt + p1_scorex2amt + p1_scorex3amt);
        }
        if (p1_scorex3finish)
        {
            sprintf(buffer, "%d", p1_scorex1amt + p1_scorex2amt + p1_scorex3amt);
        }
        if (duetMode)
        {
            p1_scoreCalcHelp = p2_scoreCalcHelp = 0;
            if (p1_scorex3finish)
            {
                p1_scoreCalcHelp = p1_scorex1amt + p1_scorex2amt + p1_scorex3amt;
            }
            else if (p1_scorex3amt == 0)
            {
                p1_scoreCalcHelp = p1_scorex1amt + p1_scorex2amt;
            }
            else
            {
                p1_scoreCalcHelp = p1_scorex1amt + p1_scorex2amt + p1_scoreIter;
            }
            if (p2_scorex3finish)
            {
                p2_scoreCalcHelp = p2_scorex1amt + p2_scorex2amt + p2_scorex3amt;
            }
            else if (p2_scorex3amt == 0)
            {
                p2_scoreCalcHelp = p2_scorex1amt + p2_scorex2amt;
            }
            else
            {
                p2_scoreCalcHelp = p2_scorex1amt + p2_scorex2amt + p2_scoreIter;
            }
            sprintf(buffer, "%d", p1_scoreCalcHelp + p2_scoreCalcHelp);
        }
        p1_finalScoreText->m_text = std::string(buffer);
        if (twoScoreBoards)
        {
            if (p2_scorex3amt > 0)
            {
                if (burstToWhite3x < multiplyerBurstFadeTime)
                {
                    TweenColor(p2_multiplyer3xText, multiplyerinitcolor, multiplyerwhiteburstcolor, burstToWhite3x, multiplyerBurstFadeTime);
                }
                else if (burstToWhite3x < multiplyerBurstFadeTime + multiplyerFadeTime)
                {
                    TweenColor(p2_multiplyer3xText, multiplyerwhiteburstcolor, finalcolor3x, burstToWhite3x - multiplyerBurstFadeTime, multiplyerFadeTime);
                }
                else
                {
                    p2_3x_animation_fin = true;
                }
            }
            else
            {
                p2_3x_animation_fin = true;
            }
            if (p2_scoreIter < p2_scorex3amt)
            {
                p2_scoreIter += (int) (p2_pointsPerSec * elapsed);
                sprintf(buffer, "%d", p2_scoreIter);
                p2_scoreIterText->m_text = std::string(buffer);
                if (b_SoundPlayed == 0)
                {
                    PlaySound(&m_multiBonusX3[1]);
                    PlaySound(kFrontEndSound_Bonus_3Cal);
                }
            }
            else
            {
                if (p2_scorex3amt > 0)
                {
                    p2_scoreIter = p2_scorex3amt;
                    sprintf(buffer, "%d", p2_scorex3amt);
                    p2_scoreIterText->m_text = std::string(buffer);
                }
                if (localSleepTime >= iterSleepTime)
                {
                    localSleepTime = 0.0f;
                    p2_scoreIter = 0;
                    p2_scorex3finish = true;
                }
            }
            if (p2_scorex1amt + p2_scorex2amt + p2_scoreIter < p2_scorex1amt + p2_scorex2amt + p2_scorex3amt)
            {
                sprintf(buffer, "%d", p2_scorex1amt + p2_scorex2amt + p2_scoreIter);
            }
            else
            {
                sprintf(buffer, "%d", p2_scorex1amt + p2_scorex2amt + p2_scorex3amt);
            }
            if (p2_scorex3finish)
            {
                sprintf(buffer, "%d", p2_scorex1amt + p2_scorex2amt + p2_scorex3amt);
            }
            p2_finalScoreText->m_text = std::string(buffer);
            if (p1_scoreIter >= p1_scorex3amt && p2_scoreIter >= p2_scorex3amt && p1_3x_animation_fin && p2_3x_animation_fin)
            {
                localSleepTime += elapsed;
            }
        }
        else if (p1_scoreIter >= p1_scorex3amt && p1_3x_animation_fin)
        {
            localSleepTime += elapsed;
        }
        burstToWhite3x += elapsed;
    }
    else if (!p1_scorex4finish)
    {
        iterSleepTime = 0.3f;
        if (p1_scorex4amt > 0)
        {
            if (burstToWhite4x < multiplyerBurstFadeTime)
            {
                TweenColor(p1_multiplyer4xText, multiplyerinitcolor, multiplyerwhiteburstcolor, burstToWhite4x, multiplyerBurstFadeTime);
            }
            else if (burstToWhite4x < multiplyerBurstFadeTime + multiplyerFadeTime)
            {
                TweenColor(p1_multiplyer4xText, multiplyerwhiteburstcolor, finalcolor4x, burstToWhite4x - multiplyerBurstFadeTime, multiplyerFadeTime);
            }
            else
            {
                p1_4x_animation_fin = true;
            }
        }
        else
        {
            p1_4x_animation_fin = true;
        }
        if (p1_scoreIter < p1_scorex4amt)
        {
            p1_scoreIter += (int) (p1_pointsPerSec * elapsed);
            sprintf(buffer, "%d", p1_scoreIter);
            p1_scoreIterText->m_text = std::string(buffer);
            b_SoundPlayed = 1;
            PlaySound(&m_multiBonusX4[0]);
            PlaySound(kFrontEndSound_Bonus_4Cal);
            sprintf(buffer, "%d", p1_scorex1amt + p1_scorex2amt + p1_scorex3amt + p1_scoreIter);
        }
        else
        {
            p1_scoreIter = 0;
            if (p1_scorex4amt > 0)
            {
                p1_scoreIter = p1_scorex4amt;
                sprintf(buffer, "%d", p1_scorex4amt);
                p1_scoreIterText->m_text = std::string(buffer);
            }
            if (localSleepTime >= iterSleepTime)
            {
                p1_scoreIter = 0;
                localSleepTime = 0.0f;
                p1_scorex4finish = true;
            }
            sprintf(buffer, "%d", p1_totalscore);
        }
        if (p1_scorex4finish)
        {
            sprintf(buffer, "%d", p1_totalscore);
        }
        if (duetMode)
        {
            p1_scoreCalcHelp = p2_scoreCalcHelp = 0;
            if (p1_scorex4finish)
            {
                p1_scoreCalcHelp = p1_scorex1amt + p1_scorex2amt + p1_scorex3amt + p1_scorex4amt;
            }
            else if (p1_scorex4amt == 0)
            {
                p1_scoreCalcHelp = p1_scorex1amt + p1_scorex2amt + p1_scorex3amt;
            }
            else
            {
                p1_scoreCalcHelp = p1_scorex1amt + p1_scorex2amt + p1_scorex3amt + p1_scoreIter;
            }
            if (p2_scorex4finish)
            {
                p2_scoreCalcHelp = p2_scorex1amt + p2_scorex2amt + p2_scorex3amt + p2_scorex4amt;
            }
            else if (p2_scorex4amt == 0)
            {
                p2_scoreCalcHelp = p2_scorex1amt + p2_scorex2amt + p2_scorex3amt;
            }
            else
            {
                p2_scoreCalcHelp = p2_scorex1amt + p2_scorex2amt + p2_scorex3amt + p2_scoreIter;
            }
            sprintf(buffer, "%d", p1_scoreCalcHelp + p2_scoreCalcHelp);
        }
        p1_finalScoreText->m_text = std::string(buffer);
        if (twoScoreBoards)
        {
            if (p2_scorex4amt > 0)
            {
                if (burstToWhite4x < multiplyerBurstFadeTime)
                {
                    TweenColor(p2_multiplyer4xText, multiplyerinitcolor, multiplyerwhiteburstcolor, burstToWhite4x, multiplyerBurstFadeTime);
                }
                else if (burstToWhite4x < multiplyerBurstFadeTime + multiplyerFadeTime)
                {
                    TweenColor(p2_multiplyer4xText, multiplyerwhiteburstcolor, finalcolor4x, burstToWhite4x - multiplyerBurstFadeTime, multiplyerFadeTime);
                }
                else
                {
                    p2_4x_animation_fin = true;
                }
            }
            else
            {
                p2_4x_animation_fin = true;
            }
            if (p2_scoreIter < p2_scorex4amt)
            {
                p2_scoreIter += (int) (p2_pointsPerSec * elapsed);
                sprintf(buffer, "%d", p2_scoreIter);
                p2_scoreIterText->m_text = std::string(buffer);
                if (b_SoundPlayed == 0)
                {
                    PlaySound(&m_multiBonusX4[1]);
                    PlaySound(kFrontEndSound_Bonus_4Cal);
                }
                sprintf(buffer, "%d", p2_scorex1amt + p2_scorex2amt + p2_scorex3amt + p2_scoreIter);
            }
            else
            {
                if (p2_scorex4amt > 0)
                {
                    p2_scoreIter = p2_scorex4amt;
                    sprintf(buffer, "%d", p2_scorex4amt);
                    p2_scoreIterText->m_text = std::string(buffer);
                }
                if (localSleepTime >= iterSleepTime)
                {
                    localSleepTime = 0.0f;
                    p2_scoreIter = 0;
                    p2_scorex4finish = true;
                }
                sprintf(buffer, "%d", p2_totalscore);
            }
            if (p2_scorex4finish)
            {
                sprintf(buffer, "%d", p2_totalscore);
            }
            p2_finalScoreText->m_text = std::string(buffer);
            if (p1_scoreIter >= p1_scorex4amt && p2_scoreIter >= p2_scorex4amt && p1_4x_animation_fin && p2_4x_animation_fin)
            {
                localSleepTime += elapsed;
            }
        }
        else if (p1_scoreIter >= p1_scorex4amt && p1_4x_animation_fin)
        {
            localSleepTime += elapsed;
        }
        burstToWhite4x += elapsed;
    }
    else
    {
        int i_topp1score = p1_scorex1amt;
        if (p1_scorex2amt != 0)
        {
            i_topp1score = p1_scorex2amt;
        }
        if (p1_scorex3amt != 0)
        {
            i_topp1score = p1_scorex3amt;
        }
        if (p1_scorex4amt != 0)
        {
            i_topp1score = p1_scorex4amt;
        }
        sprintf(buffer, "%d", i_topp1score);
        p1_scoreIterText->m_text = std::string(buffer);
        int i_topp2score = p2_scorex1amt;
        if (p2_scorex2amt != 0)
        {
            i_topp2score = p2_scorex2amt;
        }
        if (p2_scorex3amt != 0)
        {
            i_topp2score = p2_scorex3amt;
        }
        if (p2_scorex4amt != 0)
        {
            i_topp2score = p2_scorex4amt;
        }
        sprintf(buffer, "%d", i_topp2score);
        p2_scoreIterText->m_text = std::string(buffer);
    }
    if (final_score_stage == 1)
    {
        sprintf(buffer, "%d", p1_totalscore);
        if (duetMode)
        {
            sprintf(buffer, "%d", p1_totalscore + p2_totalscore);
        }
        p1_finalScoreText->m_text = std::string(buffer);
        if (rankCrownTimer > crownStartFadeTime + crownFadeTime)
        {
            if (p1_score_category > 0)
            {
                p1_rankCrown[0]->m_color = 0xFFFFFFFF;
                PlaySound(&m_crownSound[0][0]);
            }
            if (twoScoreBoards)
            {
                if (p2_score_category > 0)
                {
                    p2_rankCrown[0]->m_color = 0xFFFFFFFF;
                    PlaySound(&m_crownSound[1][0]);
                }
            }
        }
        if (rankCrownTimer > crownStartFadeTime + crownFadeTime * 2.0f)
        {
            if (p1_score_category >= 2)
            {
                p1_rankCrown[1]->m_color = 0xFFFFFFFF;
                PlaySound(&m_crownSound[0][1]);
            }
            if (twoScoreBoards)
            {
                if (p2_score_category >= 2)
                {
                    p2_rankCrown[1]->m_color = 0xFFFFFFFF;
                    PlaySound(&m_crownSound[1][1]);
                }
            }
        }
        if (rankCrownTimer > crownStartFadeTime + crownFadeTime * 3.0f)
        {
            if (p1_score_category >= 3)
            {
                p1_rankCrown[2]->m_color = 0xFFFFFFFF;
                PlaySound(&m_crownSound[0][2]);
            }
            if (twoScoreBoards)
            {
                if (p2_score_category >= 3)
                {
                    p2_rankCrown[2]->m_color = 0xFFFFFFFF;
                    PlaySound(&m_crownSound[1][2]);
                }
            }
        }
        if (rankCrownTimer > crownStartFadeTime + crownFadeTime * 4.0f)
        {
            if (p1_score_category >= 4)
            {
                p1_rankCrown[3]->m_color = 0xFFFFFFFF;
                PlaySound(&m_crownSound[0][3]);
            }
            if (twoScoreBoards)
            {
                if (p2_score_category >= 4)
                {
                    p2_rankCrown[3]->m_color = 0xFFFFFFFF;
                    PlaySound(&m_crownSound[1][3]);
                }
            }
        }
        if (rankCrownTimer > crownStartFadeTime + crownFadeTime * 5.0f)
        {
            if (p1_score_category >= 5)
            {
                p1_rankCrown[4]->m_color = 0xFFFFFFFF;
                PlaySound(&m_crownSound[0][4]);
            }
            if (twoScoreBoards)
            {
                if (p2_score_category >= 5)
                {
                    p2_rankCrown[4]->m_color = 0xFFFFFFFF;
                    PlaySound(&m_crownSound[1][4]);
                }
            }
        }
        if (rankCrownTimer > crownStartFadeTime + crownFadeTime * 6.0f)
        {
            if (p1_score_category >= 6)
            {
                p1_rankCrown[5]->m_color = 0xFFFFFFFF;
                PlaySound(&m_crownSound[0][5]);
            }
            if (twoScoreBoards)
            {
                if (p2_score_category >= 6)
                {
                    p2_rankCrown[5]->m_color = 0xFFFFFFFF;
                    PlaySound(&m_crownSound[1][5]);
                }
            }
        }
        if (rankCrownTimer > crownStartFadeTime + crownFadeTime * 7.0f)
        {
            p1_scoreCatText->m_visible = true;
            p2_scoreCatText->m_visible = true;
            if (p1_score_category > 0)
            {
                PlaySound(&m_crownSoundEnd[0][p1_score_category - 1]);
            }
            if (twoScoreBoards)
            {
                if (p2_score_category > 0)
                {
                    PlaySound(&m_crownSoundEnd[1][p2_score_category - 1]);
                }
            }
        }
        rankCrownTimer += elapsed;
    }
}

/*
================
FinalScoreBreakdown::PlaySound

Plays a one-shot breakdown sound if it has not been played yet and marks it as
fired
================
*/
void FinalScoreBreakdown::PlaySound(FinalScoreBreakdown::OneFireSoundEvent *oneShotEvent)
{
    if (!oneShotEvent->m_fired)
    {
        PlaySound(oneShotEvent->m_eventId);
        oneShotEvent->m_fired = true;
    }
}

/*
================
FinalScoreBreakdown::PlaySound

Looks up a front-end sound event by ID and plays it if available
================
*/
void FinalScoreBreakdown::PlaySound(int kSoundIn)
{
    Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent((FrontEndSounds) kSoundIn);
    if (pEvent != NULL)
    {
        StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
    }
}

/*
================
FinalScoreBreakdown::ResetOneFireSoundEvents

Assigns the sound event IDs for multiplier bonuses and rank crowns for both
players and clears their fired flags so they can play again
================
*/
void FinalScoreBreakdown::ResetOneFireSoundEvents()
{
    for (int i = 0; i < 2; i++)
    {
        m_multiBonusX2[i].m_eventId = kFrontEndSound_Bonus_2;
        m_multiBonusX2[i].m_fired = false;
        m_multiBonusX3[i].m_eventId = kFrontEndSound_Bonus_3;
        m_multiBonusX3[i].m_fired = false;
        m_multiBonusX4[i].m_eventId = kFrontEndSound_Bonus_4;
        m_multiBonusX4[i].m_fired = false;
        m_crownSound[i][0].m_eventId = kFrontEndSound_Crown_basic;
        m_crownSound[i][0].m_fired = false;
        m_crownSound[i][1].m_eventId = kFrontEndSound_Crown_basic;
        m_crownSound[i][1].m_fired = false;
        m_crownSound[i][2].m_eventId = kFrontEndSound_Crown_basic;
        m_crownSound[i][2].m_fired = false;
        m_crownSound[i][3].m_eventId = kFrontEndSound_Crown_basic;
        m_crownSound[i][3].m_fired = false;
        m_crownSound[i][4].m_eventId = kFrontEndSound_Crown_basic;
        m_crownSound[i][4].m_fired = false;
        m_crownSound[i][5].m_eventId = kFrontEndSound_Crown_basic;
        m_crownSound[i][5].m_fired = false;
        m_crownSoundEnd[i][0].m_eventId = kFrontEndSound_Crown_1;
        m_crownSoundEnd[i][0].m_fired = false;
        m_crownSoundEnd[i][1].m_eventId = kFrontEndSound_Crown_2;
        m_crownSoundEnd[i][1].m_fired = false;
        m_crownSoundEnd[i][2].m_eventId = kFrontEndSound_Crown_3;
        m_crownSoundEnd[i][2].m_fired = false;
        m_crownSoundEnd[i][3].m_eventId = kFrontEndSound_Crown_4;
        m_crownSoundEnd[i][3].m_fired = false;
        m_crownSoundEnd[i][4].m_eventId = kFrontEndSound_Crown_5;
        m_crownSoundEnd[i][4].m_fired = false;
        m_crownSoundEnd[i][5].m_eventId = kFrontEndSound_Crown_6;
        m_crownSoundEnd[i][5].m_fired = false;
    }
}

/*
================
FinalScoreBreakdown::TweenColor

Linearly interpolates the RGBA colour of a text node from initColor toward
finColor based on elapsed out of totalTime
================
*/
void FinalScoreBreakdown::TweenColor(glScene::Text *_tx, unsigned int initColor, unsigned int finColor, const float elapsed, float totalTime)
{
    int start_r, start_b, start_g, start_a;
    int target_r, target_g, target_b, target_a;
    float r_diff, g_diff, b_diff, a_diff;
    int new_r, new_g, new_b, new_a;

    start_r = ((int) initColor >> 24) & 0xFF;
    start_g = ((int) initColor >> 16) & 0xFF;
    start_b = ((int) initColor >> 8) & 0xFF;
    start_a = (int) initColor & 0xFF;

    target_r = ((int) finColor >> 24) & 0xFF;
    target_g = ((int) finColor >> 16) & 0xFF;
    target_b = ((int) finColor >> 8) & 0xFF;
    target_a = (int) finColor & 0xFF;

    r_diff = (target_r - start_r) / totalTime * elapsed;
    g_diff = (target_g - start_g) / totalTime * elapsed;
    b_diff = (target_b - start_b) / totalTime * elapsed;
    a_diff = (target_a - start_a) / totalTime * elapsed;

    new_r = (((int) initColor >> 24) & 0xFF) + (int) r_diff;
    new_g = (((int) initColor >> 16) & 0xFF) + (int) g_diff;
    new_b = (((int) initColor >> 8) & 0xFF) + (int) b_diff;
    new_a = ((int) initColor & 0xFF) + (int) a_diff;

    // BUG: The limit is 256 instead of 255. A value of 256 carries into the previous channel or falls off the top for red.
    if (new_r < 0)
    {
        new_r = 0;
    }
    else if (new_r > 256)
    {
        new_r = 256;
    }

    if (new_g < 0)
    {
        new_g = 0;
    }
    else if (new_g > 256)
    {
        new_g = 256;
    }

    if (new_b < 0)
    {
        new_b = 0;
    }
    else if (new_b > 256)
    {
        new_b = 256;
    }

    if (new_a < 0)
    {
        new_a = 0;
    }
    else if (new_a > 256)
    {
        new_a = 256;
    }

    _tx->m_color = (((((new_r << 8) + new_g) << 8) + new_b) << 8) + new_a;
}

/*
================
FinalScoreBreakdown::Draw

Renders the breakdown screen and, once the multiplier tally has finished, draws
the prompt text along the bottom info bar
================
*/
void FinalScoreBreakdown::Draw()
{
    Screen::Draw();
    if (p1_scorex4finish)
    {
        std::string infoBarText(Language::GetString(294));
        zoeFont::Font f;
        f.SetSize(36.0f);
        f.SetColor(0x000000FF);
        zoeFont::PrintText(598.0f, 818.0f, 0.0f, 600.0f, 100.0f, infoBarText.c_str(), &f, zoeFont::RIGHT_ALIGN);
    }
}

/*
================
FinalScoreBreakdown::OnEnter

Loads the song scores and configures the single-player, versus, duet, or team
layout, player names, difficulty labels, and rank crowns for the breakdown.
Resets the tally counters and plays the expanding score-table sound.
================
*/
void FinalScoreBreakdown::OnEnter()
{
    Screen::OnEnter();
    Audio::PlaybackEvent *pEvent = g_FE->GetSoundEvent(kFrontEndSoundScoreTableExpanding);
    if (pEvent != NULL)
    {
        StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
    }
    final_score_stage = 0;
    g_FE->UseVideoBackground();
    g_FE->SetDrawBackground(true);
    Score &score = g_FE->GetGameIO()->m_out.m_scoreOne;
    Score &score2 = g_FE->GetGameIO()->m_out.m_scoreTwo;
    Data::Song *song = g_contentPack->GetSong(score.GetSongId());
    Data::Artist *artist = g_contentPack->GetSong(score.GetSongId())->GetArtist();
    float *p1_scores = score.GetMultiplierTotals();
    float *p2_scores = score2.GetMultiplierTotals();
    int p1_difficulty = g_FE->GetGameIO()->m_in.m_difficultyLevel[0];
    p1_scorex1amt = p1_scores[0];
    p1_scorex2amt = p1_scores[1];
    p1_scorex3amt = p1_scores[2];
    p1_scorex4amt = p1_scores[3];
    int p2_difficulty = g_FE->GetGameIO()->m_in.m_difficultyLevel[1];
    p2_scorex1amt = p2_scores[0];
    p2_scorex2amt = p2_scores[1];
    p2_scorex3amt = p2_scores[2];
    p2_scorex4amt = p2_scores[3];
    twoScoreBoards = false;
    bool teamMode = false;
    duetMode = false;
    switch (g_FE->GetGameIO()->m_in.m_gameMode)
    {
    case GameInput::kSingle:
        break;
    case GameInput::kVersus:
        twoScoreBoards = true;
        break;
    case GameInput::kDuet:
        duetMode = true;
        twoScoreBoards = true;
        break;
    case GameInput::kSingleMicDuet:
        break;
    case GameInput::kTeamVersus:
    case GameInput::kTeamDuet:
        teamMode = true;
        twoScoreBoards = true;
        break;
    default:
        ASSERT(1113, 0);
        break;
    }
    ResetOneFireSoundEvents();
    if (twoScoreBoards)
    {
        glScene::NodeGroup *player1group = (glScene::NodeGroup *) glScene::CmpListFindByName(
            m_worldHelper.m_world->m_components, "FINALSCORE_player1nodegroup");
        ASSERT(1126, player1group);
        player1group->m_position.SetX(-275.0f);
        glScene::NodeGroup *player2group = (glScene::NodeGroup *) glScene::CmpListFindByName(
            m_worldHelper.m_world->m_components, "FINALSCORE_player2nodegroup");
        ASSERT(1131, player2group);
        player2group->m_position.SetX(275.0f);
        glScene::NodeGroup *player1bg = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_scorebg");
        ASSERT(1136, player1bg);
        player1bg->m_visible = false;
        glScene::NodeGroup *player1versusbg = (glScene::NodeGroup *) glScene::CmpListFindByName(
            m_worldHelper.m_world->m_components, "FINALSCOREP1_VERSUSscorebg");
        ASSERT(1141, player1versusbg);
        player1versusbg->m_visible = true;
    }
    else
    {
        glScene::NodeGroup *player2group = (glScene::NodeGroup *) glScene::CmpListFindByName(
            m_worldHelper.m_world->m_components, "FINALSCORE_player2nodegroup");
        ASSERT(1148, player2group);
        player2group->m_visible = false;
        glScene::NodeGroup *player1bg = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_scorebg");
        ASSERT(1153, player1bg);
        player1bg->m_visible = true;
        glScene::NodeGroup *player1versusbg = (glScene::NodeGroup *) glScene::CmpListFindByName(
            m_worldHelper.m_world->m_components, "FINALSCOREP1_VERSUSscorebg");
        ASSERT(1158, player1versusbg);
        player1versusbg->m_visible = false;
    }
    if (duetMode)
    {
        glScene::NodeGroup *duetBG = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCORE_duetBGcomponents");
        ASSERT(1167, duetBG);
        duetBG->m_visible = true;
        glScene::NodeGroup *player1BG = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_bgcomponents");
        ASSERT(1172, player1BG);
        player1BG->m_visible = false;
        glScene::NodeGroup *player2BG = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP2_bgcomponents");
        ASSERT(1177, player2BG);
        player2BG->m_visible = false;
        glScene::Text *trackText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_songtitle");
        ASSERT(1183, trackText);
        trackText->m_position.SetX(1152.5f);
        trackText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_artist");
        ASSERT(1188, trackText);
        trackText->m_position.SetX(1152.5f);
        trackText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP2_songtitle");
        ASSERT(1193, trackText);
        trackText->m_visible = false;
        trackText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP2_artist");
        ASSERT(1198, trackText);
        trackText->m_visible = false;
        p1_finalScoreText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP2_totalscoreStatic");
        ASSERT(1203, p1_finalScoreText);
        p1_finalScoreText->m_visible = false;
        p1_finalScoreText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP2_totalscore");
        ASSERT(1208, p1_finalScoreText);
        p1_finalScoreText->m_visible = false;
        p1_finalScoreText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_totalscoreStatic");
        ASSERT(1213, p1_finalScoreText);
        p1_finalScoreText->m_position.SetX(1152.5f);
        p1_finalScoreText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_totalscore");
        ASSERT(1218, p1_finalScoreText);
        p1_finalScoreText->m_position.SetX(1152.5f);
    }
    else
    {
        glScene::NodeGroup *duetBG = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCORE_duetBGcomponents");
        ASSERT(1226, duetBG);
        duetBG->m_visible = false;
        glScene::NodeGroup *player1BG = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_bgcomponents");
        ASSERT(1231, player1BG);
        player1BG->m_visible = true;
        glScene::NodeGroup *player2BG = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP2_bgcomponents");
        ASSERT(1236, player2BG);
        player2BG->m_visible = true;
        glScene::Text *trackText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_songtitle");
        ASSERT(1242, trackText);
        trackText->m_position.SetX(877.5f);
        trackText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_artist");
        ASSERT(1247, trackText);
        trackText->m_position.SetX(877.5f);
        trackText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP2_songtitle");
        ASSERT(1252, trackText);
        trackText->m_visible = true;
        trackText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP2_artist");
        ASSERT(1257, trackText);
        trackText->m_visible = true;
        p1_finalScoreText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP2_totalscoreStatic");
        ASSERT(1262, p1_finalScoreText);
        p1_finalScoreText->m_visible = true;
        p1_finalScoreText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP2_totalscore");
        ASSERT(1267, p1_finalScoreText);
        p1_finalScoreText->m_visible = true;
        p1_finalScoreText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_totalscoreStatic");
        ASSERT(1272, p1_finalScoreText);
        p1_finalScoreText->m_position.SetX(877.5f);
        p1_finalScoreText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_totalscore");
        ASSERT(1277, p1_finalScoreText);
        p1_finalScoreText->m_position.SetX(877.5f);
    }
    glScene::Text *nameText1 = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_name");
    ASSERT(1285, nameText1);
    glScene::Text *nameText2 = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP2_name");
    ASSERT(1289, nameText2);
    if (teamMode)
    {
        nameText1->m_text = g_FE->GetGameIO()->m_in.m_teamTeamName[0];
        nameText2->m_text = g_FE->GetGameIO()->m_in.m_teamTeamName[1];
    }
    else
    {
        nameText1->m_text = Language::GetString(228);
        nameText2->m_text = Language::GetString(229);
    }
    glScene::Text *artistText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_artist");
    ASSERT(1305, artistText);
    artistText->m_text = artist->GetName();
    artistText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP2_artist");
    ASSERT(1310, artistText);
    artistText->m_text = artist->GetName();
    glScene::Text *trackText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_songtitle");
    ASSERT(1316, trackText);
    trackText->m_text = song->GetName();
    trackText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP2_songtitle");
    ASSERT(1321, trackText);
    trackText->m_text = song->GetName();
    p1_scoreIterText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_scoretally");
    ASSERT(1327, p1_scoreIterText);
    p1_scoreIterText->m_text = "0";
    p2_scoreIterText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP2_scoretally");
    ASSERT(1332, p2_scoreIterText);
    p2_scoreIterText->m_text = "0";
    p1_finalScoreText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_totalscore");
    ASSERT(1338, p1_finalScoreText);
    p1_finalScoreText->m_text = "0";
    p2_finalScoreText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP2_totalscore");
    ASSERT(1343, p2_finalScoreText);
    p2_finalScoreText->m_text = "0";
    p1_multiplyer2xText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_multiplyerinfo2xG");
    ASSERT(1348, p1_multiplyer2xText);
    p1_multiplyer3xText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_multiplyerinfo3xG");
    ASSERT(1351, p1_multiplyer3xText);
    p1_multiplyer4xText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_multiplyerinfo4xG");
    ASSERT(1354, p1_multiplyer4xText);
    p2_multiplyer2xText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP2_multiplyerinfo2xG");
    ASSERT(1358, p2_multiplyer2xText);
    p2_multiplyer3xText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP2_multiplyerinfo3xG");
    ASSERT(1361, p2_multiplyer3xText);
    p2_multiplyer4xText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP2_multiplyerinfo4xG");
    ASSERT(1364, p2_multiplyer4xText);
    p1_multiplyer2xText->m_color = multiplyerinitcolor;
    p1_multiplyer3xText->m_color = multiplyerinitcolor;
    p1_multiplyer4xText->m_color = multiplyerinitcolor;
    p2_multiplyer2xText->m_color = multiplyerinitcolor;
    p2_multiplyer3xText->m_color = multiplyerinitcolor;
    p2_multiplyer4xText->m_color = multiplyerinitcolor;
    p1_totalscore = score.GetTotal();
    p2_totalscore = score2.GetTotal();
    p1_pointsPerSec = p1_totalscore / 1.1f;
    p2_pointsPerSec = p2_totalscore / 1.1f;
    p1_scoreIter = 0;
    p2_scoreIter = 0;
    p1_scoreCalcHelp = p2_scoreCalcHelp = 0;
    p1_scorex1finish = p1_scorex2finish = p1_scorex3finish = p1_scorex4finish = false;
    p2_scorex1finish = p2_scorex2finish = p2_scorex3finish = p2_scorex4finish = false;
    localSleepTime = 0.0f;
    rankCrownTimer = 0.0f;
    burstToWhite2x = burstToWhite3x = burstToWhite4x = 0.0f;
    score.SetFinalTotal(p1_totalscore);
    if (twoScoreBoards)
    {
        score2.SetFinalTotal(p2_totalscore);
    }
    else
    {
        score2.SetFinalTotal(0);
    }
    glScene::NodeGroup *diffStarTemp = (glScene::NodeGroup *) glScene::CmpListFindByName(
        m_worldHelper.m_world->m_components, "FINALSCOREP1_difficultyStarGroup");
    ASSERT(1419, diffStarTemp);
    diffStarTemp->m_visible = false;
    diffStarTemp = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP2_difficultyStarGroup");
    ASSERT(1422, diffStarTemp);
    diffStarTemp->m_visible = false;
    glScene::Text *p1_difficulty_text = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_difficultyText");
    ASSERT(1428, p1_difficulty_text);
    glScene::Text *p2_difficulty_text = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP2_difficultyText");
    ASSERT(1432, p2_difficulty_text);
    switch (p1_difficulty)
    {
    case GameInput::kMedium:
        p1_difficulty_text->m_text = Language::GetString(Language::GetStringId("SONGSELECT_Normal"));
        break;
    case GameInput::kHard:
        p1_difficulty_text->m_text = Language::GetString(Language::GetStringId("SONGSELECT_Hard"));
        break;
    }
    switch (p2_difficulty)
    {
    case GameInput::kMedium:
        p2_difficulty_text->m_text = Language::GetString(Language::GetStringId("SONGSELECT_Normal"));
        break;
    case GameInput::kHard:
        p2_difficulty_text->m_text = Language::GetString(Language::GetStringId("SONGSELECT_Hard"));
        break;
    }
    float scoreFactor = 1.0f;
    if (g_FE->GetGameIO()->m_in.m_gameMode == GameInput::kDuet)
    {
        scoreFactor = 0.5f;
    }
    int i;
    p1_score_category = 0;
    for (i = 0; i < 5; i++)
    {
        if (p1_totalscore >= ScoreCategoryValues[i] * scoreFactor)
        {
            p1_score_category = i + 1;
        }
        else
        {
            i = 6;
        }
    }
    p1_score_category++;
    p2_score_category = 0;
    for (i = 0; i < 5; i++)
    {
        if (p2_totalscore >= ScoreCategoryValues[i] * scoreFactor)
        {
            p2_score_category = i + 1;
        }
        else
        {
            i = 6;
        }
    }
    p2_score_category++;
    p1_scoreCatText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP1_rankingtext");
    ASSERT(1497, p1_scoreCatText);
    p2_scoreCatText = (glScene::Text *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, "FINALSCOREP2_rankingtext");
    ASSERT(1500, p2_scoreCatText);
    sprintf(buffer, "SCORE_ScoreCategory%d", 7 - p1_score_category);
    p1_scoreCatText->m_text = Language::GetString(Language::GetStringId(buffer));
    p1_scoreCatText->m_visible = false;
    sprintf(buffer, "SCORE_ScoreCategory%d", 7 - p2_score_category);
    p2_scoreCatText->m_text = Language::GetString(Language::GetStringId(buffer));
    p2_scoreCatText->m_visible = false;
    for (i = 0; i < 6; i++)
    {
        sprintf(buffer, "FINALSCOREP1_rankcrown%d", i + 1);
        p1_rankCrown[i] = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, buffer);
        ASSERT(1515, p1_rankCrown[i]);
    }
    for (i = 0; i < 6; i++)
    {
        sprintf(buffer, "FINALSCOREP2_rankcrown%d", i + 1);
        p2_rankCrown[i] = (glScene::NodeGroup *) glScene::CmpListFindByName(m_worldHelper.m_world->m_components, buffer);
        ASSERT(1522, p2_rankCrown[i]);
    }
}

/*
================
FinalScoreBreakdown::OnExit

Updates the profile's song play count and score awards, and prepares the
high-scores screen for the finished song and difficulty. Outside team modes,
submits the players' scores when submission is enabled and clears the flag.
================
*/
void FinalScoreBreakdown::OnExit()
{
    Screen::OnExit();
    Score &score = g_FE->GetGameIO()->m_out.m_scoreOne;
    Score &score2 = g_FE->GetGameIO()->m_out.m_scoreTwo;
    int p1_difficulty = g_FE->GetGameIO()->m_in.m_difficultyLevel[0];
    int p2_difficulty = g_FE->GetGameIO()->m_in.m_difficultyLevel[1];
    Profile_Space::Profile::Score p1_scoreSubmit;
    Profile_Space::Profile::Score p2_scoreSubmit;
    int sng_id = Profile_Space::getProfile()->ContentIDToProfileID(score.GetSongId());
    Profile_Space::getProfile()->SetActiveScoreTable(sng_id);
    p1_scoreSubmit.SongID = sng_id;
    p1_scoreSubmit.Difficulty = p1_difficulty;
    p1_scoreSubmit.Value = p1_totalscore;
    Profile_Space::getProfile()->GetName(p1_scoreSubmit.PlayerName);
    p1_scoreSubmit.SongPart = Data::SONG_PART_SOLO;
    Profile_Space::getProfile()->SetActiveScoreTable(sng_id);
    p2_scoreSubmit.SongID = sng_id;
    p2_scoreSubmit.Difficulty = p2_difficulty;
    Profile_Space::getProfile()->GetPlayer2Name(p2_scoreSubmit.PlayerName);
    p2_scoreSubmit.SongPart = Data::SONG_PART_SOLO;
    if (twoScoreBoards)
    {
        p2_scoreSubmit.Value = p2_totalscore;
    }
    else
    {
        p2_scoreSubmit.Value = 0;
    }
    HighScores *highScores = (HighScores *) g_FE->GetScreenManager()->GetScreen("HighScores");
    highScores->SetTransitionToDefault();
    highScores->SetTableMode(p1_difficulty, 0);
    Profile_Space::getProfile()->IncrementSungCount(sng_id);
    if (twoScoreBoards)
    {
        if (g_FE->GetGameIO()->m_in.m_gameMode == GameInput::kDuet)
        {
            if (p1_totalscore + p2_totalscore > 1000000)
            {
                Profile_Space::getProfile()->SetCompletePerfectTeam();
            }
            if (p1_totalscore + p2_totalscore > 750000)
            {
                Profile_Space::getProfile()->SetCompleteBeautifulHarmony();
            }
        }
        if (g_FE->GetGameIO()->m_in.m_gameMode == GameInput::kVersus)
        {
            if (p1_totalscore + p2_totalscore > 750000)
            {
                Profile_Space::getProfile()->SetCompleteBigStakeBattle();
            }
        }
    }
    if (p1_scorex4amt + p2_scorex4amt > 0)
    {
        Profile_Space::getProfile()->SetCompleteHitMultiplier();
    }
    if (g_FE->GetGameIO()->m_in.m_gameMode == GameInput::kTeamVersus)
    {
        return;
    }
    if (g_FE->GetGameIO()->m_in.m_gameMode == GameInput::kTeamDuet)
    {
        return;
    }
    if (m_submitHighScores)
    {
        highScores->SubmitPlayerScore(0, p1_scoreSubmit);
        if (twoScoreBoards)
        {
            highScores->SubmitPlayerScore(1, p2_scoreSubmit);
        }
        m_submitHighScores = false;
    }
}

/*
================
FinalScoreBreakdown::UnloadAssets
================
*/
void FinalScoreBreakdown::UnloadAssets()
{
}

/*
================
FinalScoreBreakdown::LoadAssets
================
*/
void FinalScoreBreakdown::LoadAssets()
{
}

/*
================
FinalScoreBreakdown::SetSubmitHighScores
================
*/
void FinalScoreBreakdown::SetSubmitHighScores(bool submitScores)
{
    m_submitHighScores = submitScores;
}
}
