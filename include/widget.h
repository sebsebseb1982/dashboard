#ifndef WIDGET_H
#define WIDGET_H
#include "display.h"

// Element de l'ecran occupant un rectangle : c'est aussi la zone rafraichie quand il change.
class Widget {
private:

public:
  int xPosition;
  int yPosition;
  int width;
  int height;
  uint16_t backgroundColor;
  // Faux pour un widget pose par-dessus ce qui est deja dessine (pas de fond)
  boolean opaque;
  Display *display;

  // Widget opaque : son rectangle est rempli de backgroundColor avant draw()
  Widget(
    int xPosition,
    int yPosition,
    int width,
    int height,
    uint16_t backgroundColor,
    Display *display);
  // Widget transparent
  Widget(
    int xPosition,
    int yPosition,
    int width,
    int height,
    Display *display);
  virtual ~Widget(){};

  // Fond puis contenu. Peut etre appele plusieurs fois (une fois par page du tampon).
  void render();
  virtual void draw() = 0;
  // Description de tout ce que le widget affiche : quand elle change d'un rafraichissement
  // a l'autre, la zone du widget doit etre redessinee.
  virtual String fingerprint() = 0;
};

#endif
