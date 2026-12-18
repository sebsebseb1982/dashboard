#ifndef GFX_H
#define GFX_H

#include "display.h"
#define LINE_HEIGHT 18

class GFX {
public:
  GFX();
  GFX(Display *display);
  void drawCentreString(const String &buf, int x, int y);
  void drawRightAlignedString(const String buf, int x, int y);
  void drawFloatingText(const String &buf, int x, int y, int maxWidth, int &height);
  void drawDegreeSymbol(int x, int y, int diameter, uint16_t symbolColor, uint16_t backgroundColor);
  void drawHalftonePoints(int x, int y, int width, int height);
  void greyed(int x, int y, int width, int height, uint16_t color);
  void darklyGreyed(int x, int y, int width, int height, uint16_t color);
  void veryDarklyGreyed(int x, int y, int width, int height, uint16_t color);
  void drawHorizontalSeparator(int x, int y, int width, int thickness, uint16_t color);
  void drawVerticalSeparator(int x, int y, int height, int thickness, uint16_t color);
  void drawRoundRectBorder(int x, int y, int width, int height, int radius, int thickness, uint16_t color);

private:
  Display *display;
  String getValue(String data, char separator, int index);
};

#endif