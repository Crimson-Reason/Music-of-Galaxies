/*
 * mglob.c: Initialisierung der globalen Variablen
 *
 * $Log:	mglob.c,v $
 * Revision 14.11  92/06/09  03:22:10  marcel
 * First revision with RCS IDs
 * 
 */

#ifndef	NORCSID
static char rcsid[] = "$Header: /home/marcel/Atari/Presto/RCS/mglob.c,v 14.11 92/06/09 03:22:10 marcel Exp $";
#endif

#include "system.h"

#include "ftools.h"
#include <aes.h>
#include <vdi.h>

#include "midi.h"
#include "musik.h"

#define EXTERN /**/  /* Damit die Variablen hier echt definiert werden */
#include "global.h"


const MFDB screen = {NULL};
MFDB hidden = {hiddenbuf, (NCURS-1)*568+2, 71+2, ((NCURS-1)*568+2+15)/16, 0, 1};

/* ----------------------------------------------------------------------- */
/* Standard-Einstellungen fuer performance und timemap                     */
/* ----------------------------------------------------------------------- */

/*
** "s_perform" ist die Standard-Performance, die zu Beginn des Abspielens des
** Scores eingestellt wird, falls sie nicht explizit veraendert wurde.
*/
const PERF_EVENT s_perform =
  { 1,                                   /* Einsatzzeit */
   {1, 2, 3, 4, 5, 6, 7, 8,
    9, 10, 11, 12, 13, 14, 15, 16},      /* Kanalnummern*/
   {1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1},             /* Programm    */
   {"", "", "", "", "", "", "", "",
    "", "", "", "", "", "", "", "" },    /* Namen       */
   NULL, NULL};                          /* Verbindungen*/

/*
** "e_Perform" ist die editierbare Performance des Operating-Scores.
** Sie wird (in minit()) mit den Daten der Standard-Performance definiert.
*/

/*
** Definition der Standard-Tempowechsel-Ereignisse
** fuer Beginn und Ende des Scores:
*/
const TIME_EVENT s_beg_time =
  {   1,                           /* Einsatzzeit */
      0,                           /* "Realzeit"  */
    512,                           /* Tempo       */
   NULL, NULL};                    /* Verweise    */

const TIME_EVENT s_end_time =
  {11360,                          /* Einsatzzeit */
       0,                          /* "Realzeit"  */
     512,                          /* Tempo       */
   NULL, NULL};                    /* Verweise    */

const TAKT_EVENT s_takt =
  {1,               /* Beginnend bei Zeit 1       */
   4, 4, 4,         /* 4/4-Takt, mit 4 EZ/Viertel */
   NULL, NULL};     /* die \"ublichen Links         */


/* ----------------------------------------------------------------------- */
/* Standard-Transformations-Matrizen fuer den Operating-Score              */
/* ----------------------------------------------------------------------- */

/*
** aktuelle vom Benutzer ausgewaehlte Matrix und Translationsvektor
**
** Schreibweise: { a, b, c, d } entspricht | a  b |
**                                         | c  d |
*/

/*
** 24 Matrizen fuer alle Drehungen um Vielfache von 15 Grad
*/
const MATRIX dreh_matrix[] =
  {{ 1,  0,  0,  1},   /*   0 Grad */
   {16, 10, 61, 16},   /*  15 Grad */
   {14, 36, 35, 14},   /*  ...     */
   { 6,  6, 65,  6},
   {36, 14, 57, 36},
   {10, 16, 55, 10},
   { 0,  1, 70,  0},
   {61, 16, 55, 61},
   {35, 14, 57, 35},
   {65,  6, 65, 65},
   {57, 36, 35, 57},
   {55, 10, 61, 55},
   {70,  0,  0, 70},   /* 180 Grad */
   {55, 61, 10, 55},
   {57, 35, 36, 57},
   {65, 65,  6, 65},
   {35, 57, 14, 35},
   {61, 55, 16, 61},
   { 0, 70,  1,  0},
   {10, 55, 16, 10},
   {36, 57, 14, 36},
   { 6, 65,  6,  6},
   {14, 35, 36, 14},
   {16, 61, 10, 16}};  /* 345 Grad */


/*
** 4 Matrizen zur Beschreibung von Spiegelungen
*/
const MATRIX spie_matrix[] =
  {{ 1,  0,  0, 70},   /* horizontal    */
   {70,  0,  0,  1},   /* vertikal      */
   { 0,  1,  1,  0},   /* diagonal      */
   { 0, 70, 70,  0}};  /* gegendiagonal */


/*
** 4 Matrizen zur Beschreibung von Scherungen
*/
const MATRIX sche_matrix[] =
  {{ 1,  1,  0,  1},
   { 1,  0, 70,  1},
   { 1,  0,  1,  1},
   { 1, 70,  0,  1}};


/* ----------------------------------------------------------------------- */
/* Tabelle der Inversen zur Rechnung in Z71                                */
/* ----------------------------------------------------------------------- */

/*
** Regel:           x * inv_71[x] == 1,  fuer x in [1..70];
**
**                  Zur leichteren Indizierung beginnt das folgende array
**                  mit der Inversen zu 0, obwohl es diese nicht gibt.
*/
const Aint inv_71[] =
  { 0,  1, 36, 24, 18, 57, 12, 61,  9,  8,   /* Inv. zu  0 .. Inv. zu  9 */
   64, 13,  6, 11, 66, 19, 40, 46,  4, 15,   /* Inv. zu 10 .. Inv. zu 19 */
   32, 44, 42, 34,  3, 54, 41, 50, 33, 49,   /* Inv. zu 20 .. Inv. zu 29 */
   45, 55, 20, 28, 23, 69,  2, 48, 43, 51,   /* Inv. zu 30 .. Inv. zu 39 */
   16, 26, 22, 38, 21, 30, 17, 68, 37, 29,   /* Inv. zu 40 .. Inv. zu 49 */
   27, 51, 56, 67, 25, 31, 52,  5, 60, 65,   /* Inv. zu 50 .. Inv. zu 59 */
   58,  7, 63, 62, 10, 59, 14, 53, 47, 35,   /* Inv. zu 60 .. Inv. zu 69 */
   70};                                      /* Inv. zu 70               */
/*  0   1   2   3   4   5   6   7   8   9    */


/* ----------------------------------------------------------------------- */
/* Variablen fuer Ornament-Operationen                                     */
/* ----------------------------------------------------------------------- */

/*
** Das Motiv, auf das das Netz angewandt wird, besteht aus einer Kette
** von Ton-Ereignissen. Es wird der Datentyp REG verwendet, obwohl die
** Einsatzzeiten der Tonereignisse nicht wie bei den anderen Registern
** auf [1..71] beschraenkt sind.
*/

/*
** Das Netz besteht aus zwei Vektoren und ihren Vervielfaeltigungs-
** bereichen
*/

unsigned long realt_offset = 0;
unsigned Aint time_offset = 1;

/* ----------------------------------------------------------------------- */

