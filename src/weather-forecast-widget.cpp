#include "display.h"
#include <TimeLib.h>

#include "fonts/fonts.h"
#include "weather-forecast.h"
#include "weather-forecast-widget.h"
#include "date-utils.h"
#include "common.h"
#include "images/weather-forecast/weather-forecast.icons.44x44.h"

// Alignee, a 10 px pres, sur la colonne du comportement
#define FORECAST_X (LAYOUT_RIGHT_COLUMN_X - 10)

WeatherForecastWidget::WeatherForecastWidget(OneWeekWeatherForecast oneWeekWeatherForecast, Display *display)
  : Widget(
    FORECAST_X,
    0,
    SCREEN_WIDTH - FORECAST_X,
    LAYOUT_BEHAVIOUR_Y,
    display) {
  this->oneWeekWeatherForecast = oneWeekWeatherForecast;
  this->gfx = GFX(display);
}

String WeatherForecastWidget::fingerprint() {
  String fingerprint;
  for (int dayIndex = 1; dayIndex < 7; dayIndex++) {
    fingerprint += dayLabel(dayIndex);
    fingerprint += F(":");
    fingerprint += oneWeekWeatherForecast.days[dayIndex].condition;
    fingerprint += F(":");
    fingerprint += String(oneWeekWeatherForecast.days[dayIndex].temperature, 0);
    fingerprint += F("|");
  }
  return fingerprint;
}

String WeatherForecastWidget::dayLabel(int dayIndex) {
  time_t dateTime = oneWeekWeatherForecast.days[dayIndex].dateTime;
  String label;
  label += DateUtils::translateDayOfTheWeek(weekday(dateTime));
  label += F(" ");
  label += String(day(dateTime));
  label += F("/");
  label += String(month(dateTime));
  return label;
}

void WeatherForecastWidget::draw() {
  this->drawBackground();
  this->drawData();
}

void WeatherForecastWidget::drawBackground() {
}

// Icone 44x44 d'une condition meteo de Home Assistant, NULL si elle n'est pas connue
const unsigned char *WeatherForecastWidget::conditionIcon(const String &condition) {
  if (condition.equals("sunny")) return sunny;
  if (condition.equals("partlycloudy")) return partlycloudy;
  if (condition.equals("cloudy")) return cloudy;
  if (condition.equals("fog")) return fog;
  if (condition.equals("hail")) return hail;
  if (condition.equals("lightning")) return lightning;
  if (condition.equals("lightningrainy")) return lightningrainy;
  if (condition.equals("pouring")) return pouring;
  if (condition.equals("rainy")) return rainy;
  if (condition.equals("snowy")) return snowy;
  if (condition.equals("snowyrainy")) return snowyrainy;
  return NULL;
}

void WeatherForecastWidget::drawData() {
  this->display->setTextColor(GxEPD_BLACK);
  this->display->setFont(&FreeSans12pt7b);

  int startX = FORECAST_X;
  int startY = 22;
  int rowHeight = 48;

  for (int dayIndex = 1; dayIndex < 7; dayIndex++) {
    display->setCursor(
      startX,
      startY + (dayIndex * rowHeight));
    display->print(dayLabel(dayIndex));

    int iconX = startX + 210;
    int iconY = startY + (dayIndex * rowHeight) - 35;
    int iconSize = 44;
    const unsigned char *icon = conditionIcon(this->oneWeekWeatherForecast.days[dayIndex].condition);
    if (icon != NULL) {
      // Icone entierement rouge : sur le blanc, le jaune (soleil, eclairs) ne ressort pas
      display->drawBitmap(
        iconX,
        iconY,
        icon,
        iconSize,
        iconSize,
        GxEPD_RED);
    } else {
      display->setCursor(
        iconX,
        iconY);
      display->print(this->oneWeekWeatherForecast.days[dayIndex].condition);
    }

    String currentTermperature;
    currentTermperature += String(this->oneWeekWeatherForecast.days[dayIndex].temperature, 0);
    currentTermperature += F(" C");
    int temperatureX = startX + 280;
    int temperatureY = startY + (dayIndex * rowHeight);
    display->setCursor(
      temperatureX,
      temperatureY);
    display->print(currentTermperature);
    gfx.drawDegreeSymbol(
      temperatureX + 29,
      temperatureY - 15,
      2,
      GxEPD_BLACK,
      GxEPD_WHITE);
  }
}