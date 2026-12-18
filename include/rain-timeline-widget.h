#ifndef RAIN_TIMELINE_WIDGET_H
#define RAIN_TIMELINE_WIDGET_H

#include "display.h"
#include <time.h>

#include "widget.h"
#include "weather-forecast.h"
#include "gfx.h"

// Chronologie verticale de la journee, dans un cadre rouge borde de blanc, par-dessus la bande tramee :
// un rectangle par heure de pluie, d'autant plus large que la pluie est forte.
// Widget transparent pour ne pas effacer la trame en dessous ; sa zone reste celle du cadre
// meme sans pluie, pour l'effacer quand la pluie disparait.
class RainTimelineWidget : public Widget {
public:
  RainTimelineWidget(
    int x,
    int y,
    int height,
    DayRainForecast dayRainForecast,
    struct tm currentTime,
    boolean currentTimeKnown,
    Display *display);
  void draw();
  String fingerprint();
private:
  int axisX;
  int frameY;
  int frameHeight;
  // Extremites de la plage horaire sur l'axe
  int top;
  int bottom;
  DayRainForecast dayRainForecast;
  struct tm currentTime;
  boolean currentTimeKnown;
  GFX gfx;
  int hourToY(int hour);
  int rainBoxWidth(float precipitation);
  int currentTimeCursorY();
  void drawBackground();
  void drawRainIcon();
  void drawAxis();
  void drawRainBoxes();
  void drawHatchedBox(int x, int y, int width, int height);
  void drawHourLabels();
  void drawCurrentTimeCursor();
};

#endif
