#include <WiFi.h>
#include <ESPmDNS.h>
#include "wifi-connection.h"
#include "secrets.h"

#define HOSTNAME "dashboard"

unsigned int WiFiConnection::nbConnection = 0;

void WiFiConnection::setup() {
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  WiFi.begin(SECRET_WIFI_SSID, SECRET_WIFI_PASSWORD);
  //Serial.print("Connexion en cours ");
  int retry = 0; 
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    retry ++;

    if(retry == 20) {
      ESP.restart();
    }
    //Serial.print(".");
  }
  nbConnection++;
  Serial.println("");
  Serial.print("Connecté au WIFI avec l'adresse IP : ");
  Serial.println(WiFi.localIP());

  MDNS.end();
  if (MDNS.begin(HOSTNAME)) {
    MDNS.addService("http", "tcp", 80);
    Serial.print("mDNS : http://");
    Serial.print(HOSTNAME);
    Serial.println(".local");
  } else {
    Serial.println("Erreur démarrage mDNS");
  }
}

void WiFiConnection::loop() {
  if(WiFi.status() != WL_CONNECTED) {
    setup();
  }
}
