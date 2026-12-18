#include "display.h"

#include "fonts/fonts.h"
#include "rain-timeline-widget.h"
#include "images/weather-forecast/weather-forecast.icons.44x44.h"

#define AXIS_THICKNESS 2
#define AXIS_OVERFLOW 12
#define TICK_HALF_WIDTH 6
#define LABELED_TICK_HALF_WIDTH 14
#define LABEL_MARGIN 32
#define BACKGROUND_LEFT_WIDTH 75
#define BACKGROUND_RIGHT_WIDTH 40
#define BACKGROUND_PADDING 8
#define BACKGROUND_RADIUS 12
#define BACKGROUND_BORDER 5
// Lisere rouge exterieur, autour de la bordure blanche
#define BACKGROUND_OUTLINE 1
#define CURSOR_RADIUS 6
#define CURSOR_BORDER 2
#define ICON_SIZE 44
#define ICON_MARGIN 8
#define HATCH_PERIOD 6
#define HATCH_THICKNESS 2

RainTimelineWidget::RainTimelineWidget(
  int x,
  int y,
  int height,
  DayRainForecast dayRainForecast,
  struct tm currentTime,
  boolean currentTimeKnown,
  Display *display)
  : Widget(
    x,
    y,
    BACKGROUND_LEFT_WIDTH + BACKGROUND_RIGHT_WIDTH,
    height,
    display) {
  this->axisX = x + BACKGROUND_LEFT_WIDTH;
  this->frameY = y;
  this->frameHeight = height;
  // Icone en haut du cadre, puis l'axe sur le reste de la hauteur
  this->top = y + BACKGROUND_OUTLINE + BACKGROUND_BORDER + BACKGROUND_PADDING + ICON_SIZE + ICON_MARGIN + AXIS_OVERFLOW;
  this->bottom = y + height - BACKGROUND_OUTLINE - BACKGROUND_BORDER - BACKGROUND_PADDING - AXIS_OVERFLOW;
  this->dayRainForecast = dayRainForecast;
  this->currentTime = currentTime;
  this->currentTimeKnown = currentTimeKnown;
  this->gfx = GFX(display);
}

// Largeur de chaque rectangle de pluie et position du curseur : tout ce qui varie a l'ecran
String RainTimelineWidget::fingerprint() {
  if (!dayRainForecast.rainExpected) {
    return F("no rain");
  }

  String fingerprint;
  for (int hourIndex = 0; hourIndex < RAIN_TIMELINE_HOURS; hourIndex++) {
    float precipitation = dayRainForecast.precipitation[hourIndex];
    fingerprint += String(precipitation > 0 ? rainBoxWidth(precipitation) : 0);
    fingerprint += F(",");
  }
  fingerprint += F("|");
  fingerprint += String(currentTimeCursorY());
  return fingerprint;
}

void RainTimelineWidget::draw() {
  if (!dayRainForecast.rainExpected) {
    return;
  }

  drawBackground();
  drawRainIcon();
  drawAxis();
  drawRainBoxes();
  drawHourLabels();
  drawCurrentTimeCursor();
}

int RainTimelineWidget::hourToY(int hour) {
  return top + ((bottom - top) * (hour - RAIN_TIMELINE_START_HOUR)) / RAIN_TIMELINE_HOURS;
}

// Paliers d'intensite (mm/h) inspires de "Pluie dans l'heure" de Meteo-France
int RainTimelineWidget::rainBoxWidth(float precipitation) {
  if (precipitation <= 0.5) {
    return 16;
  } else if (precipitation <= 2) {
    return 26;
  } else if (precipitation <= 5) {
    return 38;
  }
  return 50;
}

static boolean isLabeledHour(int hour) {
  return hour == 8 || hour == 12 || hour == 18 || hour == 22;
}

// Fond rouge sous la chronologie, encadre d'un lisere blanc comme les cadres de temperature,
// lui-meme entoure d'un pixel rouge (le bord du fond, laisse a decouvert)
void RainTimelineWidget::drawBackground() {
  int backgroundX = axisX - BACKGROUND_LEFT_WIDTH;
  int backgroundY = frameY;
  int backgroundWidth = BACKGROUND_LEFT_WIDTH + BACKGROUND_RIGHT_WIDTH;
  int backgroundHeight = frameHeight;

  display->fillRoundRect(
    backgroundX,
    backgroundY,
    backgroundWidth,
    backgroundHeight,
    BACKGROUND_RADIUS,
    GxEPD_RED);

  gfx.drawRoundRectBorder(
    backgroundX + BACKGROUND_OUTLINE,
    backgroundY + BACKGROUND_OUTLINE,
    backgroundWidth - 2 * BACKGROUND_OUTLINE,
    backgroundHeight - 2 * BACKGROUND_OUTLINE,
    BACKGROUND_RADIUS - BACKGROUND_OUTLINE,
    BACKGROUND_BORDER,
    GxEPD_WHITE);
}

// Icone de pluie de la meteo, centree sur l'axe
void RainTimelineWidget::drawRainIcon() {
  display->drawBitmap(
    axisX - ICON_SIZE / 2,
    frameY + BACKGROUND_OUTLINE + BACKGROUND_BORDER + BACKGROUND_PADDING,
    rainy,
    ICON_SIZE,
    ICON_SIZE,
    GxEPD_WHITE);
}

void RainTimelineWidget::drawAxis() {
  display->fillRect(
    axisX - AXIS_THICKNESS / 2,
    top - AXIS_OVERFLOW,
    AXIS_THICKNESS,
    bottom - top + 2 * AXIS_OVERFLOW,
    GxEPD_WHITE);

  for (int hour = RAIN_TIMELINE_START_HOUR; hour <= RAIN_TIMELINE_END_HOUR; hour++) {
    int halfWidth = isLabeledHour(hour) ? LABELED_TICK_HALF_WIDTH : TICK_HALF_WIDTH;
    display->fillRect(
      axisX - halfWidth,
      hourToY(hour) - AXIS_THICKNESS / 2,
      2 * halfWidth,
      AXIS_THICKNESS,
      GxEPD_WHITE);
  }
}

// Les heures de pluie consecutives forment une colonne de rectangles accoles,
// hachures de diagonales blanches
void RainTimelineWidget::drawRainBoxes() {
  for (int hourIndex = 0; hourIndex < RAIN_TIMELINE_HOURS; hourIndex++) {
    float precipitation = dayRainForecast.precipitation[hourIndex];
    if (precipitation <= 0) {
      continue;
    }

    int boxWidth = rainBoxWidth(precipitation);
    int boxX = axisX - boxWidth / 2;
    int boxY = hourToY(RAIN_TIMELINE_START_HOUR + hourIndex);
    int boxHeight = hourToY(RAIN_TIMELINE_START_HOUR + hourIndex + 1) - boxY;

    drawHatchedBox(boxX, boxY, boxWidth, boxHeight);
  }
}

// Diagonales calees sur les coordonnees de l'ecran : elles se prolongent
// d'un rectangle a l'autre quand les heures de pluie se suivent
void RainTimelineWidget::drawHatchedBox(int x, int y, int width, int height) {
  // Fond rouge plein pour masquer l'axe et les graduations sous la zone de pluie
  display->fillRect(x, y, width, height, GxEPD_RED);
  for (int pointY = y; pointY < y + height; pointY++) {
    for (int pointX = x; pointX < x + width; pointX++) {
      if ((pointX + pointY) % HATCH_PERIOD < HATCH_THICKNESS) {
        display->drawPixel(pointX, pointY, GxEPD_WHITE);
      }
    }
  }
}

void RainTimelineWidget::drawHourLabels() {
  display->setFont(&FreeSans9pt7b);
  display->setTextColor(GxEPD_WHITE);

  for (int hour = RAIN_TIMELINE_START_HOUR; hour <= RAIN_TIMELINE_END_HOUR; hour++) {
    if (!isLabeledHour(hour)) {
      continue;
    }

    String label;
    label += String(hour);
    label += F("h");

    int16_t x1, y1;
    uint16_t w, h;
    display->getTextBounds(label, 0, 0, &x1, &y1, &w, &h);
    gfx.drawRightAlignedString(label, axisX - LABEL_MARGIN, hourToY(hour) + h / 2);
  }
}

// Ordonnee du curseur de l'heure actuelle, -1 si elle ne tombe pas dans la plage affichee
int RainTimelineWidget::currentTimeCursorY() {
  if (!currentTimeKnown) {
    return -1;
  }

  boolean displayedDay = currentTime.tm_year == dayRainForecast.year
                         && currentTime.tm_yday == dayRainForecast.dayOfYear;
  int minutes = currentTime.tm_hour * 60 + currentTime.tm_min;
  int startMinutes = RAIN_TIMELINE_START_HOUR * 60;
  int endMinutes = RAIN_TIMELINE_END_HOUR * 60;
  if (!displayedDay || minutes < startMinutes || minutes > endMinutes) {
    return -1;
  }

  return top + ((bottom - top) * (minutes - startMinutes)) / (endMinutes - startMinutes);
}

// Curseur rond jaune cercle de blanc a l'heure actuelle, si elle tombe dans la plage affichee
void RainTimelineWidget::drawCurrentTimeCursor() {
  int cursorY = currentTimeCursorY();
  if (cursorY < 0) {
    return;
  }

  display->fillCircle(axisX, cursorY, CURSOR_RADIUS, GxEPD_WHITE);
  display->fillCircle(axisX, cursorY, CURSOR_RADIUS - CURSOR_BORDER, GxEPD_YELLOW);
}
