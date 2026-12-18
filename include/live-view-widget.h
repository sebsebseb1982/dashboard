#ifndef LIVE_VIEW_WIDGET_H
#define LIVE_VIEW_WIDGET_H

#include "display.h"
#include <TimeLib.h>

#include "widget.h"
#include "gfx.h"
#include "weather-forecast.h"
#include "home-assistant.h"

// Grille des quatre cadres (temperatures, consigne, ventilation)
#define LIVE_VIEW_GRID_Y 249
// Largeur imposee par le libelle "Consigne" (97 px en 12 pt), hauteur par l'ecran de 480 px
#define LIVE_VIEW_BOX_WIDTH 113
#define LIVE_VIEW_BOX_HEIGHT 100
#define LIVE_VIEW_BOX_PADDING 10
// Decalage vers la droite de la grille par rapport au centre de la colonne
#define LIVE_VIEW_CENTER_SHIFT 8

class LiveViewWidget : public Widget {
public:
  LiveViewWidget(
    int xPosition,
    int yPosition,
    int width,
    int height,
    uint16_t backgroundColor,
    Display *display,
    OneWeekWeatherForecast oneWeekWeatherForecast,
    HomeStatus homeStatus,
    String statusText);
  void draw();
  String fingerprint();
  int gridRight();
  int gridBottom();
private:
  Display *display;
  GFX gfx;
  OneWeekWeatherForecast oneWeekWeatherForecast;
  HomeStatus homeStatus;
  // Texte blanc en haut a gauche (OTA, tension de la batterie), vide la plupart du temps
  String statusText;
  String currentDate();
  void drawStatusText();
  void drawWeatherForecast();
  void drawDomiticsInformations();
  void drawTemperature(float temperature, int x, int y);
  void drawBigTemperature(float temperature, int x, int y);
  void drawIconBox(int x, int y, int width, int height, boolean isActive, const unsigned char *icon, int iconSize, uint16_t color, uint16_t backgroundColor);
  void drawTemperatureBox(int x, int y, int width, int height, String label, float temperature, uint16_t color);
  void drawBox(int x, int y, int width, int height, uint16_t color);
};

#endif