#include <TimeLib.h>
#include <time.h>

#include "sun-times.h"
#include "home-assistant.h"

SunTimes SunTimesService::get() {
  SunTimes sunTimes;
  sunTimes.rising = getEntityLocalTime("sensor.sun_next_rising");
  sunTimes.setting = getEntityLocalTime("sensor.sun_next_setting");
  return sunTimes;
}

// Les capteurs de Home Assistant donnent un horodatage ISO 8601, en UTC : 2026-12-17T07:34:37+00:00
String SunTimesService::getEntityLocalTime(String entityName) {
  String state = HomeAssistant::getEntityState(entityName);
  if (state.length() < 19 || state.charAt(10) != 'T') {
    return "";
  }

  tmElements_t elements;
  elements.Year = state.substring(0, 4).toInt() - 1970;
  elements.Month = state.substring(5, 7).toInt();
  elements.Day = state.substring(8, 10).toInt();
  elements.Hour = state.substring(11, 13).toInt();
  elements.Minute = state.substring(14, 16).toInt();
  elements.Second = state.substring(17, 19).toInt();
  time_t utc = makeTime(elements);

  // Decalage eventuel (+HH:MM ou -HH:MM) apres les secondes et les fractions de seconde
  int sign = 1;
  int offsetIndex = state.indexOf('+', 19);
  if (offsetIndex < 0) {
    sign = -1;
    offsetIndex = state.indexOf('-', 19);
  }
  if (offsetIndex >= 0 && state.length() >= (unsigned int)(offsetIndex + 6)) {
    int offsetMinutes = state.substring(offsetIndex + 1, offsetIndex + 3).toInt() * 60
                        + state.substring(offsetIndex + 4, offsetIndex + 6).toInt();
    utc -= sign * offsetMinutes * 60;
  }

  // Le fuseau horaire est regle par configTzTime() au demarrage
  struct tm local;
  localtime_r(&utc, &local);

  char buffer[6];
  snprintf(buffer, sizeof(buffer), "%02d:%02d", local.tm_hour, local.tm_min);
  return String(buffer);
}
