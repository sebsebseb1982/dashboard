#include <arduino.h>
#include "display.h"
#include "widget.h"

Widget::Widget(
  int xPosition,
  int yPosition,
  int width,
  int height,
  uint16_t backgroundColor,
  Display *display) {
  this->xPosition = xPosition;
  this->yPosition = yPosition;
  this->width = width;
  this->height = height;
  this->backgroundColor = backgroundColor;
  this->opaque = true;
  this->display = display;
}

Widget::Widget(
  int xPosition,
  int yPosition,
  int width,
  int height,
  Display *display) {
  this->xPosition = xPosition;
  this->yPosition = yPosition;
  this->width = width;
  this->height = height;
  this->backgroundColor = GxEPD_WHITE;
  this->opaque = false;
  this->display = display;
}

void Widget::render() {
  if (opaque) {
    display->fillRect(
      xPosition,
      yPosition,
      width,
      height,
      backgroundColor);
  }

  draw();
}
