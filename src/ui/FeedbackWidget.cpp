// FeedbackWidget.cpp -- sliding rating plate that shows a player's five-page performance feedback during a song

#include "game.h"

/*
================
FeedbackWidget::FeedbackWidget
================
*/
FeedbackWidget::FeedbackWidget()
{
}

/*
================
FeedbackWidget::~FeedbackWidget

Releases five pairs of body and end-cap textures
================
*/
FeedbackWidget::~FeedbackWidget()
{
    for (int i = 0; i < 5; i++)
    {
        zoeGlDeleteTextureRef(m_feedback_plate_body[i]);
        zoeGlDeleteTextureRef(m_feedback_plate_end[i]);
    }
}

/*
================
FeedbackWidget::Init

Loads the skin's feedback textures and layout, sets up the white rating font, and caches the five localised rating strings.
The plate starts closed and idle.
================
*/
void FeedbackWidget::Init(const GameSkin::FeedbackComponents &feedbackCmps)
{
    LoadTextures(feedbackCmps);
    m_font.SetSize(42.0f);
    m_font.SetColor(0xFFFFFFFF);
    m_plateX = feedbackCmps.m_plateX;
    m_plateY = feedbackCmps.m_plateY;
    m_plateH = feedbackCmps.m_plateH;
    m_plate_endW = feedbackCmps.m_plate_endW;
    m_textX = feedbackCmps.m_textX;
    m_textY = feedbackCmps.m_textY;
    m_textH = feedbackCmps.m_textH;
    m_playing_rating[0] = Language::GetString(Language::GetStringId("SCORE_InGameScore1"));
    m_playing_rating[1] = Language::GetString(Language::GetStringId("SCORE_InGameScore2"));
    m_playing_rating[2] = Language::GetString(Language::GetStringId("SCORE_InGameScore3"));
    m_playing_rating[3] = Language::GetString(Language::GetStringId("SCORE_InGameScore4"));
    m_playing_rating[4] = Language::GetString(Language::GetStringId("SCORE_InGameScore5"));
    m_feedback_texture_num = 0;
    m_pagePlateLastUpdatedOn = 0;
    m_eFeedbackPlateState = kIdleClosed;
}

/*
================
FeedbackWidget::Update

Checks the score once per new nonzero multiple of five pages. A negative score hides the plate.
A closed plate opens above 0.1 percent and starts closing after more than three seconds fully open.
================
*/
void FeedbackWidget::Update(const unsigned int pageIdx, const Player *player)
{
    bool outputNeedUpdatingThisPage = pageIdx % 5 == 0 && pageIdx != 0 && pageIdx != m_pagePlateLastUpdatedOn;
    if (outputNeedUpdatingThisPage)
    {
        m_pagePlateLastUpdatedOn = pageIdx;
        bool plateClosed = m_eFeedbackPlateState == kIdleClosed;
        const float percentage = player->GetScoreKeeper()->GetFivePagePercentage();
        if (plateClosed && percentage > 0.1f)
        {
            m_eFeedbackPlateState = kOpen;
        }
        if (percentage < 0.0f)
        {
            m_eFeedbackPlateState = kIdleClosed;
            return;
        }
        if (percentage <= 20.0f)
        {
            m_feedback_texture_num = 0;
        }
        else if (percentage > 20.0f && percentage <= 40.0f)
        {
            m_feedback_texture_num = 1;
        }
        else if (percentage > 40.0f && percentage <= 70.0f)
        {
            m_feedback_texture_num = 2;
        }
        else if (percentage > 70.0f && percentage <= 90.0f)
        {
            m_feedback_texture_num = 3;
        }
        else if (percentage > 90.0f)
        {
            m_feedback_texture_num = 4;
        }
        else
        {
            zoePrintf("Code should not be able to reach here, needs investigating \n");
            ASSERT(115, 0);
        }
        m_feedback_text = m_playing_rating[m_feedback_texture_num];
        m_stringWidth = zoeFont::GetStringWidth(m_font, m_feedback_text.c_str());
    }
    const float frameTime = GetPrevFrameTime();
    if (m_eFeedbackPlateState == kIdleClosed)
    {
        m_fTimeThroughFeedbackPlateOpen = 0.0f;
        m_timeFeedbackDisplayed = 0.0f;
    }
    else if (m_eFeedbackPlateState == kIdleOpened)
    {
        m_fTimeThroughFeedbackPlateClose = 0.0f;
        m_timeFeedbackDisplayed += frameTime;
        if (m_timeFeedbackDisplayed > 3.0f)
        {
            m_eFeedbackPlateState = kClose;
        }
    }
    else if (m_eFeedbackPlateState == kOpen)
    {
        static const float kOpenTime = 0.25f;
        float coeff = m_fTimeThroughFeedbackPlateOpen / kOpenTime;
        if (coeff > 1.0f)
        {
            coeff = 1.0f;
            m_eFeedbackPlateState = kIdleOpened;
        }
        m_feedback_body_width = Lerp(coeff, 0.0f, m_stringWidth);
        m_fTimeThroughFeedbackPlateOpen += frameTime;
    }
    else if (m_eFeedbackPlateState == kClose)
    {
        static const float kCloseTime = 0.25f;
        float coeff = m_fTimeThroughFeedbackPlateClose / kCloseTime;
        if (coeff > 1.0f)
        {
            coeff = 1.0f;
            m_eFeedbackPlateState = kIdleClosed;
        }
        m_feedback_body_width = Lerp(coeff, m_stringWidth, 0.0f);
        m_fTimeThroughFeedbackPlateClose += frameTime;
    }
}

/*
================
FeedbackWidget::Render

Draws the feedback plate's end caps and stretching body when the plate is not closed.
Once the body reaches the rating text's width, draws the rating string inside the plate.
================
*/
void FeedbackWidget::Render() const
{
    bool plateClosed = m_eFeedbackPlateState == kIdleClosed;
    if (!plateClosed)
    {
        zoeGlSetTexture(m_feedback_plate_end[m_feedback_texture_num]);
        zoeGlDrawNonRotatableSpriteTL(m_plateX, m_plateY, 0.0f, -m_plate_endW, m_plateH);
        zoeGlDrawNonRotatableSpriteTL(m_plateX - (m_plate_endW + m_plate_endW) - m_feedback_body_width, m_plateY, 0.0f, m_plate_endW, m_plateH);
        zoeGlSetTexture(m_feedback_plate_body[m_feedback_texture_num]);
        zoeGlDrawNonRotatableSpriteTL(m_plateX - m_plate_endW, m_plateY, 0.0f, -m_feedback_body_width, m_plateH);
        if (m_feedback_body_width >= m_stringWidth)
        {
            zoeFont::PrintText(m_plateX - m_plate_endW - m_feedback_body_width, m_textY, 0.2f,
                m_feedback_body_width, m_textH, m_feedback_text.c_str(), m_font, zoeFont::CENTER_X_ALIGN | zoeFont::CENTER_Y_ALIGN);
        }
    }
}

/*
================
FeedbackWidget::Lerp

Linearly interpolates from startPos to endPos by coeff
================
*/
float FeedbackWidget::Lerp(const float &coeff, const float &startPos, const float &endPos)
{
    return startPos + coeff * (endPos - startPos);
}

/*
================
FeedbackWidget::LoadTextures

Loads a body texture and an end cap for each of five ratings
================
*/
void FeedbackWidget::LoadTextures(const GameSkin::FeedbackComponents &feedbackCmps)
{
    m_feedback_plate_body[0] = LoadTexture(feedbackCmps.m_body_tex1.c_str());
    m_feedback_plate_body[1] = LoadTexture(feedbackCmps.m_body_tex2.c_str());
    m_feedback_plate_body[2] = LoadTexture(feedbackCmps.m_body_tex3.c_str());
    m_feedback_plate_body[3] = LoadTexture(feedbackCmps.m_body_tex4.c_str());
    m_feedback_plate_body[4] = LoadTexture(feedbackCmps.m_body_tex5.c_str());
    m_feedback_plate_end[0] = LoadTexture(feedbackCmps.m_end_tex1.c_str());
    m_feedback_plate_end[1] = LoadTexture(feedbackCmps.m_end_tex2.c_str());
    m_feedback_plate_end[2] = LoadTexture(feedbackCmps.m_end_tex3.c_str());
    m_feedback_plate_end[3] = LoadTexture(feedbackCmps.m_end_tex4.c_str());
    m_feedback_plate_end[4] = LoadTexture(feedbackCmps.m_end_tex5.c_str());
}
