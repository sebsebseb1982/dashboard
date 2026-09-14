#ifndef REST_SERVER_H
#define REST_SERVER_H

#include <Arduino.h>

#define REST_SERVER_PORT 80

class RestServer {
public:
  static void setup();
  static void loop();
  // Declenche un rafraichissement de l'ecran au prochain tour de boucle
  static void requestRefresh();
  // Retourne true une seule fois par demande de rafraichissement
  static boolean consumeRefreshRequest();
private:
  static boolean refreshRequested;
};

#endif
