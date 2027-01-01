// ScoreWidget.cpp -- draws a player's score on the screen

#include "game.h"

/*
================
ScoreWidget::ScoreWidget
================
*/
ScoreWidget::ScoreWidget()
{
}

/*
================
ScoreWidget::~ScoreWidget
================
*/
ScoreWidget::~ScoreWidget()
{
}

/*
================
ScoreWidget::Render

Draws the score as an integer in white text inside the given rectangle, right-aligned and vertically centered
================
*/
void ScoreWidget::Render(const float score, const float x, const float y, const float width, const float height) const
{
    zoeFont::Font font;
    font.SetSize(42.0f);
    font.SetColor(0xFFFFFFFF);
    char buffer[128];
    char *scoreText = "";
    sprintf(buffer, "%s%d", scoreText, (int) score);
    zoeFont::PrintText(x, y, 0.2f, width, height, buffer, font, zoeFont::RIGHT_ALIGN | zoeFont::CENTER_Y_ALIGN);
}
