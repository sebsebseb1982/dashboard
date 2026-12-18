#ifndef QUOTE_OF_THE_DAY_WIDGET_H
#define QUOTE_OF_THE_DAY_WIDGET_H
#include "display.h"

#include "widget.h"
#include "quote-of-the-day.h"
#include "gfx.h"

class QuoteOfTheDayWidget : public Widget {
public:
  QuoteOfTheDayWidget(
    int xPosition,
    int yPosition,
    int width,
    int height,
    uint16_t backgroundColor,
    Display *display,
    QuoteOfTheDay quoteOfTheDay);
  void draw();
  String fingerprint();
private:
  QuoteOfTheDay quoteOfTheDay;
  Display *display;
  GFX gfx;
};

#endif