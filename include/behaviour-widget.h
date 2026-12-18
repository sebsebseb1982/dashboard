#ifndef BEHAVIOUR_WIDGET_H
#define BEHAVIOUR_WIDGET_H

#include "display.h"

#include "widget.h"
#include "gfx.h"
#include "behaviour.h"

#define BEHAVIOUR_ICON_SIZE 44

class BehaviourWidget : public Widget {
public:
  BehaviourWidget(
    int xPosition,
    int yPosition,
    int width,
    int height,
    uint16_t backgroundColor,
    Display *display,
    Behaviour behaviour);
  void draw();
  String fingerprint();
private:
  Behaviour behaviour;
  Display *display;
  GFX gfx;
  void drawChildLine(ChildBehaviour child, int y);
  void drawName(ChildBehaviour child, int x, int y);
  void drawEarnedSmiley(int x, int y);
  void drawExpectedSmiley(int x, int y);
  void drawSurpriseCounter(int x, int y, int surprises);
};

#endif
