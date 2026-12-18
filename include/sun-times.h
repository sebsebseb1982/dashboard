#ifndef SUN_TIMES_H
#define SUN_TIMES_H

#include <Arduino.h>

// Prochains lever et coucher du soleil, au format "HH:MM" a l'heure locale.
// Chaine vide quand l'heure est inconnue (Home Assistant injoignable).
struct SunTimes {
  String rising;
  String setting;
};

class SunTimesService {
public:
  static SunTimes get();
private:
  static String getEntityLocalTime(String entityName);
};

#endif
