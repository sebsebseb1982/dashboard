#include <Arduino.h>
#include <GxEPD2_BW.h>
#include <GxEPD2_3C.h>

#include "fonts/fonts.h"
#include "wifi-connection.h"
#include "ota.h"
#include "weather-forecast.h"
#include "weather-forecast-widget.h"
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

GxEPD2_3C< GxEPD2_750c_Z90, GxEPD2_750c_Z90::HEIGHT / 2 > display(GxEPD2_750c_Z90(/*CS=*/15, /*DC=*/27, /*RST=*/26, /*BUSY=*/25));  // GDEH075Z90 880x528
boolean batteryCharging = false;
float batteryVoltage;
unsigned long nextRefresh;
boolean otaEnabled = false;

void setup() {
  Serial.begin(115200);

  batteryVoltage = Battery::measureVoltage();
  batteryCharging = batteryVoltage < 5;

  WiFiConnection::setup();

  display.init(115200);  // uses standard SPI pins, e.g. SCK(18), MISO(19), MOSI(23), SS(5)
  // *** special handling for Waveshare ESP32 Driver board *** //
  // ********************************************************* //
  SPI.end();  // release standard SPI pins, e.g. SCK(18), MISO(19), MOSI(23), SS(5)
  //SPI: void begin(int8_t sck=-1, int8_t miso=-1, int8_t mosi=-1, int8_t ss=-1);
  SPI.begin(13, 12, 14, 15);  // map and init SPI pins SCK(13), MISO(12), MOSI(14), SS(15)
                              // *** end of special handling for Waveshare ESP32 Driver board *** //
                              // **************************************************************** //

  if (OTA::isEnabled()) {
    OTA::setup();
    otaEnabled = true;
  }

  RestServer::setup();

  nextRefresh = millis();
}

void refreshScreen() {

  OneWeekWeatherForecast oneWeekWeatherForecast = WeatherForecastService::get();
  // QuoteOfTheDay quoteOfTheDay = QuoteOfTheDayService::get();
  Behaviour behaviour = BehaviourService::get();

  display.setFullWindow();
  display.firstPage();
  do {

    display.fillScreen(GxEPD_WHITE);

    int verticalSplitX = SCREEN_WIDTH / 3;
    int horizontalSplitY = 350;
    int halftoneBandWidth = 200;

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
    quoteOfTheDayWidget.draw();
    */

    // Meteo du comportement, posee a droite de la bande tramee
    int behaviourX = verticalSplitX + halftoneBandWidth + 7;
    BehaviourWidget behaviourWidget(
      behaviourX,
      horizontalSplitY,
      SCREEN_WIDTH - behaviourX,
      SCREEN_HEIGHT - horizontalSplitY,
      GxEPD_WHITE,
      &display,
      behaviour);
    behaviourWidget.draw();

    // Halftone points
    GFX gfx(&display);
    gfx.drawHalftonePoints(
      verticalSplitX,
      0,
      halftoneBandWidth,
      SCREEN_HEIGHT + 10);

    // Live view
    LiveViewWidget liveViewWidget(
      0,
      0,
      verticalSplitX - 1,
      SCREEN_HEIGHT,
      GxEPD_RED,
      &display,
      oneWeekWeatherForecast);
    liveViewWidget.draw();

    // One week weather forecast
    WeatherForecastWidget weatherForecastWidget(
      oneWeekWeatherForecast,
      &display);
    weatherForecastWidget.draw();

    display.setTextColor(GxEPD_WHITE);
    display.setFont(&FreeSans9pt7b);
    display.setCursor(0, 13);
    String temp;
    if (otaEnabled) {
      temp += "OTA";
      temp += F(" ");
      temp += String(batteryVoltage, 2);
      temp += F("v");
    }

    display.print(temp);

  } while (display.nextPage());
}

void loop() {
  WiFiConnection::loop();
  RestServer::loop();

  if (otaEnabled) {
    OTA::loop();
  }

  // Le dashboard reste allume en permanence : il se rafraichit periodiquement
  // ou a la demande via l'endpoint REST /refresh.
  boolean refreshRequested = RestServer::consumeRefreshRequest();
  boolean refreshDue = (long)(millis() - nextRefresh) >= 0;

  if (refreshRequested || refreshDue) {
    nextRefresh = millis() + (REFRESH_RATE_IN_MINUTES * 60UL * 1000UL);

    batteryVoltage = Battery::measureVoltage();
    batteryCharging = batteryVoltage < 5;

    refreshScreen();
    display.powerOff();
  }
}
