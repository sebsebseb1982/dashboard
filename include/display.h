#ifndef DISPLAY_H
#define DISPLAY_H

#include <GxEPD2_4C.h>

// Dalle SPI 7,5" quatre couleurs (noir, blanc, jaune, rouge) 800x480 : GDEM075F52.
// Le tampon d'image est decoupe en deux pages de 240 lignes.
typedef GxEPD2_4C<GxEPD2_750c_GDEM075F52, GxEPD2_750c_GDEM075F52::HEIGHT / 2> Display;

#endif
