#include <Arduino.h>
#include "display.h"

#include "fonts/fonts.h"
#include "wifi-connection.h"
#include "ota.h"
#include "weather-forecast.h"
#include "weather-forecast-widget.h"
#include "rain-timeline-widget.h"
#include "home-assistant.h"
#include "quote-of-the-day.h"
#include "quote-of-the-day-widget.h"
#include "behaviour.h"
#include "behaviour-widget.h"
#include "live-view-widget.h"
#include "rest-server.h"
#include "common.h"
#include "gfx.h"
#include "battery.h"

// base class GxEPD2_GFX can be used to pass references or pointers to the display instance as parameter, uses ~1.2k more code
// enable or disable GxEPD2_GFX base class
#define ENABLE_GxEPD2_GFX 0
#define REFRESH_RATE_IN_MINUTES 59

Display display(GxEPD2_750c_GDEM075F52(/*CS=*/15, /*DC=*/27, /*RST=*/26, /*BUSY=*/25));  // GDEM075F52 800x480
boolean batteryCharging = false;
float batteryVoltage;
unsigned long nextRefresh;
boolean otaEnabled = false;

void setup() {
  Serial.begin(115200);

  batteryVoltage = Battery::measureVoltage();
  batteryCharging = batteryVoltage < 5;

  WiFiConnection::setup();
  // Heure courante pour le curseur de la chronologie de pluie
  configTzTime(LOCAL_TIMEZONE, NTP_SERVER);

  display.init(115200);  // uses standard SPI pins, e.g. SCK(18), MISO(19), MOSI(23), SS(5)
  // *** special handling for Waveshare ESP32 Driver board *** //
  // ********************************************************* //
  SPI.end();  // release standard SPI pins, e.g. SCK(18), MISO(19), MOSI(23), SS(5)
  //SPI: void begin(int8_t sck=-1, int8_t miso=-1, int8_t mosi=-1, int8_t ss=-1);
  SPI.begin(13, 12, 14, 15);  // map and init SPI pins SCK(13), MISO(12), MOSI(14), SS(15)
                              // *** end of special handling for Waveshare ESP32 Driver board *** //
                              // **************************************************************** //

  // OTA toujours actif (le Wi-Fi est de toute facon allume en permanence).
  // Le bouton ne commande plus que l'affichage du statut (OTA + tension batterie).
  OTA::setup();
  otaEnabled = OTA::isEnabled();

  RestServer::setup();

  nextRefresh = millis();
}

// Nombre de widgets, donc de zones rafraichies independamment
#define WIDGET_COUNT 4

// Empreinte de chaque widget tel qu'il est affiche. Vides au demarrage :
// tous les widgets sont alors a redessiner et le premier affichage est complet.
String displayedFingerprints[WIDGET_COUNT];

// Dessine tout l'ecran, widgets dans l'ordre du tableau (chacun peut recouvrir les precedents).
// Aussi utilise pour une zone seule : GxEPD2 ignore ce qui sort de la fenetre partielle,
// ce qui garde justes les zones qui se chevauchent (trame sous la chronologie de pluie).
void drawScene(Widget *widgets[]) {
  display.fillScreen(GxEPD_WHITE);

  // Bande tramee entre la vue live et la colonne de droite : fixe, sans zone propre
  GFX gfx(&display);
  gfx.drawHalftonePoints(
    LAYOUT_LEFT_COLUMN_WIDTH,
    0,
    LAYOUT_HALFTONE_WIDTH,
    SCREEN_HEIGHT + 10);

  for (int widgetIndex = 0; widgetIndex < WIDGET_COUNT; widgetIndex++) {
    widgets[widgetIndex]->render();
  }
}

// Le tampon d'image ne couvre qu'une partie de l'ecran : la scene est dessinee une fois par page
void drawPages(Widget *widgets[]) {
  display.firstPage();
  do {
    drawScene(widgets);
  } while (display.nextPage());
}

// Chaque rafraichissement, meme partiel, dure ~21 s (dalle 4 couleurs, pas de mode rapide) :
// on ne redessine que les widgets dont l'empreinte a change, chacun dans sa zone.
// Si tous ont change ou si full est vrai, un seul rafraichissement de tout l'ecran.
void refreshScreen(boolean full) {

  OneWeekWeatherForecast oneWeekWeatherForecast = WeatherForecastService::get();
  DayRainForecast dayRainForecast = WeatherForecastService::getDayRain();
  struct tm currentTime;
  boolean currentTimeKnown = getLocalTime(&currentTime, 5000);
  // QuoteOfTheDay quoteOfTheDay = QuoteOfTheDayService::get();
  Behaviour behaviour = BehaviourService::get();
  HomeStatus homeStatus = HomeAssistant::getHomeStatus();

  String statusText;
  if (otaEnabled) {
    statusText += "OTA";
    statusText += F(" ");
    statusText += String(batteryVoltage, 2);
    statusText += F("v");
  }

  int verticalSplitX = LAYOUT_LEFT_COLUMN_WIDTH;
  int horizontalSplitY = LAYOUT_BEHAVIOUR_Y;

  // Quote of the day : remplacee par la meteo du comportement
  /*
  QuoteOfTheDayWidget quoteOfTheDayWidget(
    verticalSplitX,
    horizontalSplitY,
    SCREEN_WIDTH - verticalSplitX,
    SCREEN_HEIGHT - horizontalSplitY,
    GxEPD_WHITE,
    &display,
    quoteOfTheDay);
  */

  // Meteo du comportement, posee a droite de la bande tramee
  int behaviourX = LAYOUT_RIGHT_COLUMN_X;
  BehaviourWidget behaviourWidget(
    behaviourX,
    horizontalSplitY,
    SCREEN_WIDTH - behaviourX,
    SCREEN_HEIGHT - horizontalSplitY,
    GxEPD_WHITE,
    &display,
    behaviour);

  // Live view
  LiveViewWidget liveViewWidget(
    0,
    0,
    verticalSplitX - 1,
    SCREEN_HEIGHT,
    GxEPD_RED,
    &display,
    oneWeekWeatherForecast,
    homeStatus,
    statusText);

  // Chronologie de la pluie de la journee, a droite des cadres de la vue live
  // (meme espacement qu'entre les cadres) et alignee sur leur bas
  int rainTimelineHeight = 420;
  RainTimelineWidget rainTimelineWidget(
    liveViewWidget.gridRight() + LIVE_VIEW_BOX_PADDING,
    liveViewWidget.gridBottom() - rainTimelineHeight,
    rainTimelineHeight,
    dayRainForecast,
    currentTime,
    currentTimeKnown,
    &display);

  // One week weather forecast
  WeatherForecastWidget weatherForecastWidget(
    oneWeekWeatherForecast,
    &display);

  // Ordre de dessin : la chronologie de pluie recouvre la trame
  Widget *widgets[WIDGET_COUNT] = {
    &behaviourWidget,
    &liveViewWidget,
    &rainTimelineWidget,
    &weatherForecastWidget
  };
  const char *widgetNames[WIDGET_COUNT] = {
    "comportement",
    "vue live",
    "chronologie de pluie",
    "previsions"
  };

  String fingerprints[WIDGET_COUNT];
  boolean changed[WIDGET_COUNT];
  int changedCount = 0;
  for (int widgetIndex = 0; widgetIndex < WIDGET_COUNT; widgetIndex++) {
    fingerprints[widgetIndex] = widgets[widgetIndex]->fingerprint();
    changed[widgetIndex] = fingerprints[widgetIndex] != displayedFingerprints[widgetIndex];
    if (changed[widgetIndex]) {
      changedCount++;
    }
  }

  if (full || changedCount == WIDGET_COUNT) {
    Serial.println("Rafraichissement de tout l'ecran");
    display.setFullWindow();
    drawPages(widgets);
  } else if (changedCount == 0) {
    Serial.println("Rien n'a change, ecran laisse tel quel");
  } else {
    for (int widgetIndex = 0; widgetIndex < WIDGET_COUNT; widgetIndex++) {
      if (!changed[widgetIndex]) {
        continue;
      }

      Widget *widget = widgets[widgetIndex];
      Serial.print("Rafraichissement de la zone : ");
      Serial.println(widgetNames[widgetIndex]);
      display.setPartialWindow(
        widget->xPosition,
        widget->yPosition,
        widget->width,
        widget->height);
      drawPages(widgets);
    }
  }

  for (int widgetIndex = 0; widgetIndex < WIDGET_COUNT; widgetIndex++) {
    displayedFingerprints[widgetIndex] = fingerprints[widgetIndex];
  }
}

void loop() {
  WiFiConnection::loop();
  RestServer::loop();

  OTA::loop();

  // Le dashboard reste allume en permanence : il se rafraichit periodiquement
  // ou a la demande via l'endpoint REST /refresh.
  boolean fullRefreshRequested;
  boolean refreshRequested = RestServer::consumeRefreshRequest(fullRefreshRequested);
  boolean refreshDue = (long)(millis() - nextRefresh) >= 0;

  if (refreshRequested || refreshDue) {
    nextRefresh = millis() + (REFRESH_RATE_IN_MINUTES * 60UL * 1000UL);

    batteryVoltage = Battery::measureVoltage();
    batteryCharging = batteryVoltage < 5;

    refreshScreen(fullRefreshRequested);
    display.powerOff();
  }

  // Laisse le CPU au repos entre deux passages (le Wi-Fi tourne dans ses propres taches)
  delay(10);
}
