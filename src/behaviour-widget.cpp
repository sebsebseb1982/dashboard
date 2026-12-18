#include "display.h"

#include "widget.h"
#include "gfx.h"
#include "behaviour.h"
#include "behaviour-widget.h"
#include "behaviour.icons.h"
#include "fonts/fonts.h"

#define NAME_COLUMN_WIDTH 66
#define SMILEY_SPACING 3
#define SURPRISE_MARGIN 12
#define BADGE_RADIUS 13

BehaviourWidget::BehaviourWidget(
  int xPosition,
  int yPosition,
  int width,
  int height,
  uint16_t backgroundColor,
  Display *display,
  Behaviour behaviour)
  : Widget(
    xPosition,
    yPosition,
    width,
    height,
    backgroundColor,
    display) {
  this->display = display;
  this->gfx = GFX(display);
  this->behaviour = behaviour;
}

String BehaviourWidget::fingerprint() {
  String fingerprint;
  for (int childIndex = 0; childIndex < CHILD_COUNT; childIndex++) {
    ChildBehaviour child = behaviour.children[childIndex];
    fingerprint += child.name;
    fingerprint += F(":");
    fingerprint += String(child.smileys);
    fingerprint += F(":");
    fingerprint += String(child.surprises);
    fingerprint += F("|");
  }
  return fingerprint;
}

void BehaviourWidget::draw() {
  int lineHeight = height / CHILD_COUNT;

  for (int childIndex = 0; childIndex < CHILD_COUNT; childIndex++) {
    drawChildLine(
      behaviour.children[childIndex],
      yPosition + (childIndex * lineHeight) + ((lineHeight - BEHAVIOUR_ICON_SIZE) / 2));
  }
}

// y est le haut des icones de la ligne
void BehaviourWidget::drawChildLine(ChildBehaviour child, int y) {
  int x = xPosition;

  drawName(child, x, y + (BEHAVIOUR_ICON_SIZE / 2) + 8);
  x += NAME_COLUMN_WIDTH;

  for (int smileyIndex = 0; smileyIndex < SMILEYS_PER_SURPRISE; smileyIndex++) {
    if (smileyIndex < child.smileys) {
      drawEarnedSmiley(x, y);
    } else {
      drawExpectedSmiley(x, y);
    }
    x += BEHAVIOUR_ICON_SIZE + SMILEY_SPACING;
  }

  drawSurpriseCounter(x + SURPRISE_MARGIN - SMILEY_SPACING, y, child.surprises);
}

// y est la ligne de base du texte
void BehaviourWidget::drawName(ChildBehaviour child, int x, int y) {
  this->display->setTextColor(GxEPD_BLACK);
  this->display->setFont(&FreeSans12pt7b);
  this->display->setCursor(x, y);
  this->display->print(child.name);

  if (child.accentIndex < 0) {
    return;
  }

  // Les fontes embarquees s'arretent a l'ASCII : l'accent aigu est dessine a la main.
  int16_t x1, y1;
  uint16_t widthBeforeAccent, widthWithAccent, h;
  this->display->getTextBounds(child.name.substring(0, child.accentIndex), 0, 0, &x1, &y1, &widthBeforeAccent, &h);
  this->display->getTextBounds(child.name.substring(0, child.accentIndex + 1), 0, 0, &x1, &y1, &widthWithAccent, &h);

  int accentX = x + ((widthBeforeAccent + widthWithAccent) / 2);
  int accentY = y - 19;

  this->display->drawLine(accentX - 2, accentY + 4, accentX + 3, accentY, GxEPD_BLACK);
  this->display->drawLine(accentX - 2, accentY + 5, accentX + 3, accentY + 1, GxEPD_BLACK);
}

// Disque jaune, yeux et bouche en noir par-dessus, contour jaune.
// Le bitmap contient le contour (rayon >= 20 px) et les traits du visage (rayon <= 13 px) :
// on le dessine en noir, puis on repeint la couronne du contour en jaune.
void BehaviourWidget::drawEarnedSmiley(int x, int y) {
  int centerX = x + (BEHAVIOUR_ICON_SIZE / 2);
  int centerY = y + (BEHAVIOUR_ICON_SIZE / 2);

  this->display->fillCircle(
    centerX,
    centerY,
    (BEHAVIOUR_ICON_SIZE / 2) - 1,
    GxEPD_YELLOW);

  this->display->drawBitmap(
    x,
    y,
    smileyWhite44x44,
    BEHAVIOUR_ICON_SIZE,
    BEHAVIOUR_ICON_SIZE,
    GxEPD_BLACK);

  for (int radius = (BEHAVIOUR_ICON_SIZE / 2) - 3; radius <= (BEHAVIOUR_ICON_SIZE / 2) + 1; radius++) {
    this->display->drawCircle(centerX, centerY, radius, GxEPD_YELLOW);
  }
}

void BehaviourWidget::drawExpectedSmiley(int x, int y) {
  this->display->drawBitmap(
    x,
    y,
    smileyWhite44x44,
    BEHAVIOUR_ICON_SIZE,
    BEHAVIOUR_ICON_SIZE,
    GxEPD_BLACK);

  // Trame blanche par-dessus l'icone, sur son integralite, pour l'attenuer :
  // le smiley reste a obtenir.
  this->gfx.darklyGreyed(
    x,
    y,
    BEHAVIOUR_ICON_SIZE,
    BEHAVIOUR_ICON_SIZE,
    GxEPD_WHITE);
}

void BehaviourWidget::drawSurpriseCounter(int x, int y, int surprises) {
  this->display->drawBitmap(
    x,
    y,
    gift44x44,
    BEHAVIOUR_ICON_SIZE,
    BEHAVIOUR_ICON_SIZE,
    GxEPD_RED);

  // Bulle de notification dans le coin superieur droit du cadeau
  int badgeX = x + BEHAVIOUR_ICON_SIZE - 8;
  int badgeY = y + 4;

  this->display->fillCircle(
    badgeX,
    badgeY,
    BADGE_RADIUS + 2,
    backgroundColor);

  this->display->fillCircle(
    badgeX,
    badgeY,
    BADGE_RADIUS,
    GxEPD_RED);

  this->display->setTextColor(GxEPD_WHITE);
  this->display->setFont(&FreeSans9pt7b);

  this->gfx.drawCentreString(
    String(surprises),
    badgeX,
    badgeY + 6);
}
