#include <WiFi.h>
#include <WebServer.h>

#include "rest-server.h"

static WebServer server(REST_SERVER_PORT);

boolean RestServer::refreshRequested = false;

void RestServer::setup() {
  // Le rafraichissement de l'ecran e-paper dure plusieurs dizaines de secondes :
  // on se contente d'accuser reception et la boucle principale fait le travail.
  server.on("/refresh", []() {
    RestServer::requestRefresh();
    server.send(202, "application/json", "{\"status\":\"refresh scheduled\"}");
  });

  server.on("/", []() {
    String status;
    status += F("{\"ip\":\"");
    status += WiFi.localIP().toString();
    status += F("\",\"uptimeInSeconds\":");
    status += String(millis() / 1000);
    status += F("}");
    server.send(200, "application/json", status);
  });

  server.onNotFound([]() {
    server.send(404, "application/json", "{\"error\":\"not found\"}");
  });

  server.begin();

  Serial.print("Endpoint de rafraichissement : http://");
  Serial.print(WiFi.localIP());
  Serial.println("/refresh");
}

void RestServer::loop() {
  server.handleClient();
}

void RestServer::requestRefresh() {
  Serial.println("Rafraichissement demande via REST");
  refreshRequested = true;
}

boolean RestServer::consumeRefreshRequest() {
  if (!refreshRequested) {
    return false;
  }

  refreshRequested = false;
  return true;
}
