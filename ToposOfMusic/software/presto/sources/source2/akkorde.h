#ifndef AKKORDE_H
#define AKKORDE_H

#define ANZ_AKKORDE 211 /* Inklusive Sentinel */
#define MAX_AKK_FOUND 50 /* Mehr als die maximale Anzahl Events pro Gruppe */

typedef struct{
  char *noten; /* Vorsicht, Oktalzahlen! Und ohne Grundton! */
  Aint menge;
  char *folge;
  char *klasse;
  char *symbol;
  Aint gleich_wie;
} AKKORDDESC;

extern AKKORDDESC ak_tw[ANZ_AKKORDE];

#endif AKKORDE_H
