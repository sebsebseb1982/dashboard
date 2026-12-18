#ifndef HOME_ASSISTANT_H
#define HOME_ASSISTANT_H

#include <Arduino.h>

// Etat de la maison affiche dans les cadres de la vue live
struct HomeStatus {
  float insideTemperature;
  float outsideTemperature;
  float setPoint;
  boolean ventilationOn;
};

class HomeAssistant {
public:
  static String getEntityState(String entityName);
  static HomeStatus getHomeStatus();
};

#endif
