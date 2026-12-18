#ifndef WEATHER_FORECAST_GUI_H
#define WEATHER_FORECAST_GUI_H
#include "display.h"
#include "widget.h"
#include "weather-forecast.h"
#include "gfx.h"

// Previsions des six prochains jours, en haut de la colonne de droite (au-dessus du comportement).
// Transparent : le bord gauche de sa zone touche la bande tramee.
class WeatherForecastWidget : public Widget {
public:
  WeatherForecastWidget(OneWeekWeatherForecast oneWeekWeatherForecast, Display *display);
  void draw();
  String fingerprint();
private:
  void drawBackground();
  void drawData();
  String dayLabel(int dayIndex);
  static const unsigned char *conditionIcon(const String &condition);
  OneWeekWeatherForecast oneWeekWeatherForecast;
  GFX gfx;
};

#endif