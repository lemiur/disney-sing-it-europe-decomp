// TimerWidget.cpp -- widget that draws a time on screen in MM:SS.CC format

#include "game.h"

/*
================
TimerWidget::TimerWidget
================
*/
TimerWidget::TimerWidget()
{
}

/*
================
TimerWidget::~TimerWidget
================
*/
TimerWidget::~TimerWidget()
{
}

/*
================
TimerWidget::Render

Draws a time in MM:SS.CC format inside the given rectangle using the default font
================
*/
void TimerWidget::Render(const float timeInSeconds, const float x, const float y, const float width, const float height) const
{
    zoeFont::Font font;
    char buffer[128];
    int min = (int) (timeInSeconds / 60.0f);
    int sec = (int) timeInSeconds - min * 60;
    int milli = (int) ((timeInSeconds - (float) (min * 60 + sec)) * 100.0f);
    sprintf(buffer, "%02d:%02d.%02d", min, sec, milli);
    zoeFont::PrintText(x, y, 0.2f, width, height, buffer, font, zoeFont::LEFT_ALIGN | zoeFont::TOP_ALIGN);
}
