/*
** Konventionelle Musiknotation fuer Presto 1.5
**
** zeichnet die einzelnen Elemente
**
** Die Begriffe DOWN und UP sind jeweils unterschiedlich gewaehlt:
** - km_isupwards() sagt, ob der Kopf oben ist
** - D und U bei den Noten zeigt an, in welche Richtung der Hals zeigt
**
** (c) 1993 Marcel Waldvogel
*/

#include "system.h"
#include <vdi.h>
#include <stdio.h>
#include "timemap.h"
#include "global.h"
#include "kmn.h"
#include "proto.h"

const NOTENPOS np[] = {
 /*  x    y    w    h   d  */
 {   0,  33,  12,   7,  3},	/* Whole Up */
 {   0,  43,  12,   7,  3},	/* Whole Down */
 {  13,  16,  10,  24, 20},	/* Half Up */
 {  13,  43,  10,  24,  3},	/* Half Down */
 {  24,  16,  10,  24, 20},	/* Quarter Up */
 {  24,  43,  10,  24,  3},	/* Quarter Down */
 {  35,  16,  17,  24, 20},	/* Eighth Up */
 {  35,  43,  10,  24,  3},	/* Eighth Down */
 {  52,  16,  17,  24, 20},	/* Sixtheenth Up */
 {  52,  43,  10,  24,  3},	/* Sixtheenth Down */
 {  69,  16,  17,  24, 20},	/* 1/32 Up */
 {  69,  43,  10,  24,  3},	/* 1/32 Down */
 {  86,  12,  17,  28, 24},	/* 1/64 Up */
 {  86,  43,  10,  28,  3},	/* 1/64 Down */
 { 103,   8,  17,  32, 28},	/* 1/128 Up */
 { 103,  43,  10,  32,  3},	/* 1/128 Down */
 /* 16 */
 { 219,  33,  12,   7,  3},	/* "Verkehrte" obere halbe Note */
 { 219,  43,  12,   7,  3},	/* "Verkehrte" untere halbe Note */
 { 232,  33,  10,   7,  3},	/* "Verkehrte" obere halbe Note */
 { 232,  43,  10,   7,  3},	/* "Verkehrte" untere halbe Note */
 { 243,  33,  10,   7,  3},	/* "Verkehrte" obere Viertelnote */
 { 243,  43,  10,   7,  3},	/* "Verkehrte" untere Viertelnote */
 /* 22 */ 
 { 120,  19,   5,  21, 10},	/* Aufloesung */
 { 126,  20,   5,  20, 13},	/* be */
 { 132,  17,   7,  23, 11},	/* # */
 /* 25 */
 { 204,  37,  10,   3, -1},	/* 1/1-Pause */
 { 204,  37,  10,   3,  3},	/* 1/2-Pause */
 { 140,  15,   9,  25, 12},	/* 1/4-Pause */
 { 150,  28,   7,  12,  6},	/* 1/8-Pause */
 { 160,  24,   8,  16,  8},	/* 1/16-Pause */
 { 170,  20,   9,  20, 10},	/* 1/32-Pause */
 { 180,  16,  10,  24, 12},	/* 1/64-Pause */
 { 191,  12,  11,  28, 14},	/* 1/128-Pause */
 /* 33 */
 {  10, 109,  32, 139, 74},	/* Schluessel */
 /* 34 */
 { 215,  37,   3,   3,  1},	/* Punkt */
 /* 35 */
 { 254,  38,  10,   3,  0},	/* Bogenanfang fuer Aufaertsnote */
 { 254,  42,  10,   3,  2},	/* Bogenanfang fuer Abaertsnote */
 { 266,  38,  10,   3,  0},	/* Bogenende fuer Aufaertsnote */
 { 266,  42,  10,   3,  2},	/* Bogenende fuer Aufaertsnote */
};


/* Bilddaten */
static Aint km_image[16000];

static MFDB mfdb = {km_image, 640, 400, 40, 0, 1, 0,0,0};



bool ki_init(/*const*/ char *name)
{
  FILE *file;
  Aint retval;
  
  file = fopen(name, "rb");
  if (file == NULL)
    return FALSE;
  retval = convertIMGToTIFF(file, (char *)km_image);
  fclose(file);
  return retval == 0;
}


/* Nun zu den Funktionen */
void ki_draw(INDICES idx, Aint x, Aint y)
{
  Aint pxy[8];

  /* Source */
  pxy[0] = np[idx].x;
  pxy[1] = np[idx].y;
  pxy[2] = np[idx].x + np[idx].w - 1;
  pxy[3] = np[idx].y + np[idx].h - 1;
  /* Destination */
  pxy[4] = x;
  pxy[5] = y - np[idx].dh;
  pxy[6] = x + np[idx].w - 1;
  pxy[7] = y + np[idx].h - 1 - np[idx].dh;

  if (pxy[6] <= X1)
  {
#ifndef DEMO
    if (km_printing)
      kp_cpyfm(pxy, &mfdb, FALSE);
    else
#endif
      vro_cpyfm(GLOB vdi_hand, S_OR_D, pxy, &mfdb, &screen);
  }
  else
    km_overflow = TRUE;
}


static void ki_line(Aint pxy[4])
{
  if (pxy[2] > X1)
    km_overflow = TRUE;
  else
  {
#ifndef DEMO
    if (km_printing)
      kp_line(pxy);
    else
#endif
      v_pline(GLOB vdi_hand, 2, pxy);
  }
}

void ki_text(Aint x, Aint y, char *s, Aint *newx)
{
  Aint xy[8];

#ifndef DEMO
  if (km_printing)
  {
    kp_text(x, y, s, newx);
  }
  else
#endif
  {
    vswr_mode(GLOB vdi_hand,  MD_TRANS);
    v_gtext(GLOB vdi_hand, x, y - 2, s);
    vswr_mode(GLOB vdi_hand, MD_REPLACE);
    vqt_extent(GLOB vdi_hand, s, xy);

    if (x + xy[2] > *newx)
      *newx = x + xy[2];
  }
}

/* Zeichnen eines Taktstriches */

void ki_takt(Aint x, Aint y)
{
  Aint pxy[4];
  
  pxy[0] = pxy[2] = x;
  pxy[1] = y;
  pxy[3] = y + 4*H;
  ki_line(pxy);
}

/* Zeichnen des Notenliniensystems */

void ki_system(Aint x, Aint y, Aint w)
{
  Aint pxy[4], i;
  
  for (i = 0; i < 5 * H; i += H)
  {
    pxy[0] = x;
    pxy[1] = pxy[3] = y + i;
    pxy[2] = x + w - 1;
    ki_line(pxy);
  }
}


void ki_whole_system(Aint x, Aint y, Aint w)
{
  ki_draw(SYS, x, y);
  ki_system(x + np[SYS].w, y + YV - Y0, w - np[SYS].w);
  ki_system(x + np[SYS].w, y + YB - Y0, w - np[SYS].w);
}

void ki_auxline(Aint x, Aint y, Aint w, Aint count)
{
  Aint pxy[4], i;
  
  if (count > 0)
  {
    /* Nach unten */
    for (i = 0; i < count; i++)
    {
      pxy[0] = x;
      pxy[1] = pxy[3] = y + H * (i + 4 + 1);
      pxy[2] = x + w - 1;
      ki_line(pxy);
    }
  }
  else
  {
    for (i = 0; i > count; i--)
    {
      pxy[0] = x;
      pxy[1] = pxy[3] = y + H * (i - 1);
      pxy[2] = x + w - 1;
      ki_line(pxy);
    }
  }
}

