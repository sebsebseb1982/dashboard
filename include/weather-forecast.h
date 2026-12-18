#ifndef WEATHER_FORECAST_H
#define WEATHER_FORECAST_H

#include <Arduino.h>
#include <TimeLib.h>

class WeatherForecast {
public:
  WeatherForecast();
  WeatherForecast(time_t dateTime, String condition, float temperature, float temperatureLow, float precipitation);
  time_t dateTime;
  String condition;
  float temperature;
  float temperatureLow;
  float precipitation;
};

struct OneWeekWeatherForecast {
  WeatherForecast days[7];
};

// Plage horaire (heure locale) couverte par la chronologie de pluie
#define RAIN_TIMELINE_START_HOUR 7
#define RAIN_TIMELINE_END_HOUR 24
#define RAIN_TIMELINE_HOURS (RAIN_TIMELINE_END_HOUR - RAIN_TIMELINE_START_HOUR)

struct DayRainForecast {
  // Cumul prevu en mm pour chaque heure de la plage
  float precipitation[RAIN_TIMELINE_HOURS];
  // Faux tant qu'aucune prevision n'a ete recue pour l'heure (ex : heure passee avant le demarrage)
  boolean known[RAIN_TIMELINE_HOURS];
  boolean rainExpected;
  // Journee couverte, en heure locale (champs tm_year / tm_yday)
  int year;
  int dayOfYear;
};

class WeatherForecastService {
public:
  static OneWeekWeatherForecast get();
  static DayRainForecast getDayRain();
private:
  static boolean requestForecast(const String &type, String &response);
};

#endif