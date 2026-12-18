#ifndef REST_SERVER_H
#define REST_SERVER_H

#include <Arduino.h>

#define REST_SERVER_PORT 80

class RestServer {
public:
  static void setup();
  static void loop();
  // Declenche un rafraichissement de l'ecran au prochain tour de boucle :
  // seulement les zones qui ont change, ou tout l'ecran si full est vrai
  static void requestRefresh(boolean full);
  // Retourne true une seule fois par demande de rafraichissement ;
  // full indique alors si l'une des demandes exigeait tout l'ecran
  static boolean consumeRefreshRequest(boolean &full);
private:
  static boolean refreshRequested;
  static boolean fullRefreshRequested;
};

#endif
