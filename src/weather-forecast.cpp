#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <TimeLib.h>

#include "secrets.h"
#include "common.h"
#include "weather-forecast.h"

WeatherForecast::WeatherForecast() {}
WeatherForecast::WeatherForecast(time_t dateTime, String condition, float temperature, float temperatureLow, float precipitation) {
  this->dateTime = dateTime;
  this->condition = condition;
  this->temperature = temperature;
  this->temperatureLow = temperatureLow;
  this->precipitation = precipitation;
}

OneWeekWeatherForecast WeatherForecastService::get() {
  OneWeekWeatherForecast oneWeekWeatherForecast;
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

  String requestBody = F("{\"entity_id\":\"weather.talence\",\"type\":\"daily\"}");

  String message;
  message += F("Récupération de la météo");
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

    String response = http.getString();
    http.end();
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, response);
    if (error) {
      Serial.print(F("deserializeJson() failed: "));
      Serial.println(error.c_str());
      return oneWeekWeatherForecast;
    }

    JsonArray forecast = doc["service_response"]["weather.talence"]["forecast"];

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

      String condition = dayForecast["condition"];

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

  } else {
    String error;
    error += F("KO -> code erreur = ");
    error += String(httpCode);
    Serial.println(error);
    Serial.println("");
    return oneWeekWeatherForecast;
  }
}