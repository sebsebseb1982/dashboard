#ifndef COMMON_H
#define COMMON_H

// Dalle GDEM075F52
#define SCREEN_WIDTH 800
#define SCREEN_HEIGHT 480

// Colonne de gauche (vue live, fond rouge), puis bande tramee, puis colonne de droite
// (previsions de la semaine et comportement)
#define LAYOUT_LEFT_COLUMN_WIDTH (SCREEN_WIDTH / 3)
#define LAYOUT_HALFTONE_WIDTH 160
#define LAYOUT_RIGHT_COLUMN_X (LAYOUT_LEFT_COLUMN_WIDTH + LAYOUT_HALFTONE_WIDTH + 7)
// Debut de la zone du comportement, sous la liste des previsions
#define LAYOUT_BEHAVIOUR_Y 325

#define HTTP_RETRY 10

// Fuseau horaire de Paris, heure d'ete comprise
#define LOCAL_TIMEZONE "CET-1CEST,M3.5.0,M10.5.0/3"
#define NTP_SERVER "pool.ntp.org"

#endif
