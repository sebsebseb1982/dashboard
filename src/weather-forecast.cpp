#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <TimeLib.h>
#include <time.h>

#include "secrets.h"
#include "common.h"
#include "weather-forecast.h"

#define WEATHER_ENTITY "weather.talence"

WeatherForecast::WeatherForecast() {}
WeatherForecast::WeatherForecast(time_t dateTime, String condition, float temperature, float temperatureLow, float precipitation) {
  this->dateTime = dateTime;
  this->condition = condition;
  this->temperature = temperature;
  this->temperatureLow = temperatureLow;
  this->precipitation = precipitation;
}

boolean WeatherForecastService::requestForecast(const String &type, String &response) {
  HTTPClient http;
  String homeAssistantWeatherURL;
  homeAssistantWeatherURL += F("http://");
  homeAssistantWeatherURL += SECRET_HOME_ASSISTANT_HOST;
  homeAssistantWeatherURL += F("/api/services/weather/get_forecasts?return_response");
  http.begin(homeAssistantWeatherURL);

  String bearer;
  bearer += F("Bearer ");
  bearer += SECRET_HOME_ASSISTANT_TOKEN;
  http.addHeader("Authorization", bearer);
  http.addHeader("Content-Type", "application/json");

  String requestBody;
  requestBody += F("{\"entity_id\":\"" WEATHER_ENTITY "\",\"type\":\"");
  requestBody += type;
  requestBody += F("\"}");

  String message;
  message += F("Récupération de la météo ");
  message += type;
  message += F(" (POST ");
  message += homeAssistantWeatherURL;
  message += F(")");
  Serial.println(message);

  int httpCode;
  int retry = 0;

  do {
    httpCode = http.POST(requestBody);
    retry++;
    Serial.println("...");
  } while (httpCode <= 0 && retry < HTTP_RETRY);

  if (httpCode == 200) {
    Serial.println("OK");
    Serial.println("");
    response = http.getString();
    http.end();
    return true;
  }

  String error;
  error += F("KO -> code erreur = ");
  error += String(httpCode);
  Serial.println(error);
  Serial.println("");
  http.end();
  return false;
}

OneWeekWeatherForecast WeatherForecastService::get() {
  OneWeekWeatherForecast oneWeekWeatherForecast;

  String response;
  if (!requestForecast(F("daily"), response)) {
    return oneWeekWeatherForecast;
  }

  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, response);
  if (error) {
    Serial.print(F("deserializeJson() failed: "));
    Serial.println(error.c_str());
    return oneWeekWeatherForecast;
  }

  JsonArray forecast = doc["service_response"][WEATHER_ENTITY]["forecast"];

  int dayIndex = 0;
  for (JsonObject dayForecast : forecast) {
    if (dayIndex >= 7) {
      break;
    }

    TimeElements tm = {};
    int parsedYear, parsedMonth, parsedDay;
    const char* datetime = dayForecast["datetime"];
    if (datetime == nullptr) {
      break;
    }
    sscanf(datetime, "%d-%d-%dT", &parsedYear, &parsedMonth, &parsedDay);
    tm.Year = CalendarYrToTm(parsedYear);
    tm.Month = parsedMonth;
    tm.Day = parsedDay;
    time_t parsedDatetime = makeTime(tm);

    // Home Assistant ecrit "lightning-rainy" et "snowy-rainy" : les icones sont nommees sans tiret
    String condition = dayForecast["condition"];
    condition.replace("-", "");

    oneWeekWeatherForecast.days[dayIndex] = {
      parsedDatetime,
      condition,
      dayForecast["temperature"],
      dayForecast["templow"],
      dayForecast["precipitation"]
    };

    dayIndex++;
  }

  return oneWeekWeatherForecast;
}

// Derniere chronologie construite : Home Assistant ne renvoie que les heures a venir,
// les heures deja passees de la journee sont donc reprises d'ici.
static DayRainForecast lastDayRainForecast = {};

// Pluie prevue heure par heure sur la plage de la chronologie.
// Une fois la plage terminee pour aujourd'hui, c'est celle de demain qui est renvoyee
// (a minuit quand la plage va jusqu'a 24h).
DayRainForecast WeatherForecastService::getDayRain() {
  DayRainForecast dayRainForecast = {};

  String response;
  if (!requestForecast(F("hourly"), response)) {
    return lastDayRainForecast;
  }

  // La reponse horaire couvre ~3 jours : on ne garde que les champs utiles
  JsonDocument filter;
  filter["service_response"][WEATHER_ENTITY]["forecast"][0]["datetime"] = true;
  filter["service_response"][WEATHER_ENTITY]["forecast"][0]["precipitation"] = true;

  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, response, DeserializationOption::Filter(filter));
  if (error) {
    Serial.print(F("deserializeJson() failed: "));
    Serial.println(error.c_str());
    return lastDayRainForecast;
  }

  // Home Assistant renvoie les previsions horaires en UTC
  setenv("TZ", LOCAL_TIMEZONE, 1);
  tzset();

  JsonArray forecast = doc["service_response"][WEATHER_ENTITY]["forecast"];

  boolean targetDayKnown = false;

  for (JsonObject hourForecast : forecast) {
    const char* datetime = hourForecast["datetime"];
    if (datetime == nullptr) {
      break;
    }

    TimeElements tm = {};
    int parsedYear, parsedMonth, parsedDay, parsedHour;
    sscanf(datetime, "%d-%d-%dT%d", &parsedYear, &parsedMonth, &parsedDay, &parsedHour);
    tm.Year = CalendarYrToTm(parsedYear);
    tm.Month = parsedMonth;
    tm.Day = parsedDay;
    tm.Hour = parsedHour;
    time_t utcDatetime = makeTime(tm);

    struct tm localDatetime;
    localtime_r(&utcDatetime, &localDatetime);

    if (!targetDayKnown) {
      time_t targetDatetime = utcDatetime;
      if (localDatetime.tm_hour >= RAIN_TIMELINE_END_HOUR) {
        targetDatetime += SECS_PER_DAY;
      }
      struct tm localTargetDatetime;
      localtime_r(&targetDatetime, &localTargetDatetime);
      dayRainForecast.year = localTargetDatetime.tm_year;
      dayRainForecast.dayOfYear = localTargetDatetime.tm_yday;
      targetDayKnown = true;
    }

    boolean afterTargetDay = localDatetime.tm_year > dayRainForecast.year
                             || (localDatetime.tm_year == dayRainForecast.year && localDatetime.tm_yday > dayRainForecast.dayOfYear);
    if (afterTargetDay) {
      break;
    }

    boolean onTargetDay = localDatetime.tm_year == dayRainForecast.year && localDatetime.tm_yday == dayRainForecast.dayOfYear;
    int hourIndex = localDatetime.tm_hour - RAIN_TIMELINE_START_HOUR;
    if (onTargetDay && hourIndex >= 0 && hourIndex < RAIN_TIMELINE_HOURS) {
      dayRainForecast.precipitation[hourIndex] = hourForecast["precipitation"] | 0.0f;
      dayRainForecast.known[hourIndex] = true;
    }
  }

  if (!targetDayKnown) {
    return lastDayRainForecast;
  }

  // Meme journee que lors du precedent rafraichissement : on reprend les heures passees
  boolean sameDay = lastDayRainForecast.year == dayRainForecast.year
                    && lastDayRainForecast.dayOfYear == dayRainForecast.dayOfYear;
  for (int hourIndex = 0; hourIndex < RAIN_TIMELINE_HOURS; hourIndex++) {
    if (sameDay && !dayRainForecast.known[hourIndex] && lastDayRainForecast.known[hourIndex]) {
      dayRainForecast.precipitation[hourIndex] = lastDayRainForecast.precipitation[hourIndex];
      dayRainForecast.known[hourIndex] = true;
    }
    if (dayRainForecast.precipitation[hourIndex] > 0) {
      dayRainForecast.rainExpected = true;
    }
  }

  lastDayRainForecast = dayRainForecast;
  return dayRainForecast;
}
