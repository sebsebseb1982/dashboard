#ifndef BEHAVIOUR_WIDGET_H
#define BEHAVIOUR_WIDGET_H

#include <GxEPD2_3C.h>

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
    GxEPD2_3C<GxEPD2_750c_Z90, 264> *display,
    Behaviour behaviour);
  void draw();
private:
  Behaviour behaviour;
  GxEPD2_3C<GxEPD2_750c_Z90, 264> *display;
  GFX gfx;
  void drawChildLine(ChildBehaviour child, int y);
  void drawName(ChildBehaviour child, int x, int y);
  void drawEarnedSmiley(int x, int y);
  void drawExpectedSmiley(int x, int y);
  void drawSurpriseCounter(int x, int y, int surprises);
};

#endif
