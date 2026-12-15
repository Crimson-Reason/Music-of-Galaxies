/*
 * slidspri.c: Verwaltung des backing stores und der Dragoperationen
 *
 * $Log:	slidspri.c,v $
 * Revision 14.11  92/06/09  03:22:35  marcel
 * First revision with RCS IDs
 * 
 */

#ifndef	NORCSID
static char rcsid[] = "$Header: /home/marcel/Atari/Presto/RCS/slidspri.c,v 14.11 92/06/09 03:22:35 marcel Exp $";
#endif

#define SLIDSPRI_C

#include "system.h"

#include "update.h"
#include "presto.h"
#include "mdz71.h"
#include "musik.h"

#include <aes.h>
#include <vdi.h>
#include <tos.h>
#include "ftools.h"
#include <linea.h>
#include <string.h>

#include "portab.h"	/* Line-A-Defines */
#include "timemap.h"	/* #define LINE (in tos.h: typedef) */
#include "global.h"
#include "proto.h"


const Aint pfeil1[8][2] = 
   {{ 0x2000, 0x0002},
    { 0x2000, 0x0002},
    { 0x7000, 0x0002},
    { 0x7000, 0x0002},
    { 0xf800, 0x0002},
    { 0xf800, 0x0002},
    { 0xa800, 0x0002},
    { 0x39ce, 0x739e}};
const Aint pfeil2[11][5] =
   {{ 0x0200, 0x0000, 0x0000, 0x0000, 0x0008},
    { 0x0200, 0x0000, 0x0000, 0x0000, 0x0008},
    { 0x0700, 0x0000, 0x0000, 0x0000, 0x0008},
    { 0x0700, 0x0000, 0x0000, 0x0000, 0x0008},
    { 0x0f80, 0x0000, 0x0000, 0x0000, 0x0008},
    { 0x0f80, 0x0000, 0x0000, 0x0000, 0x0008},
    { 0x0a80, 0x0000, 0x0000, 0x0000, 0x0008},
    { 0x0200, 0x0000, 0x0000, 0x0000, 0x0008},
    { 0x0200, 0x0000, 0x0000, 0x0000, 0x0008},
    { 0x0200, 0x0000, 0x0000, 0x0000, 0x0008},
    { 0x039c, 0xe739, 0xce73, 0x9ce7, 0x39d8}};
const Aint bigpix[3][1] =
    {{ 0xe000},
     { 0xa000},
     { 0xe000}};
const MFDB pf1_mfdb = {pfeil1, 32,  8, 2, 0, 1, 0, 0, 0};
const MFDB pf2_mfdb = {pfeil2, 80, 11, 5, 0, 1, 0, 0, 0};
const MFDB bpx_mfdb = {bigpix, 16,  3, 1, 0, 1, 0, 0, 0};
const MFDB scr_mfdb = {NULL,    0,  0, 0, 0, 1, 0, 0, 0};


void l_init()
{
#ifdef Atari
  GLOB phy_base = Logbase();
#endif
  vswr_mode(GLOB vdi_hand, 1);    /* Punkte \"uberschreiben Hintergrund            */
  vsl_type(GLOB vdi_hand, 1);     /* Linientyp 1110000011100000                  */
  vsl_width(GLOB vdi_hand, 1);    /* Linienbreite 1 Pixel                        */
  vsl_ends(GLOB vdi_hand, 0, 0);  /* Linienanfang und -ende kantig               */
  vsf_interior(GLOB vdi_hand, 1); /* Polygone mit F\"ullfarbe ausf\"ullen            */
  vsf_perimeter(GLOB vdi_hand, 1);/* Linien der F\"ullfl\"achen mit F\"ullfarbe malen  */
  linea0();
}


void big_vpixel(Aint x, Aint y, const MFDB *dest)
{
  Aint pxyarray[8];

  pxyarray[0] = pxyarray[1] = 0; /* Source */
  pxyarray[2] = pxyarray[3] = 2;
  pxyarray[4] = x - 1;           /* Screen */
  pxyarray[5] = y - 1;
  pxyarray[6] = x + 1;
  pxyarray[7] = y + 1;
  vro_cpyfm(GLOB vdi_hand, S_ONLY, pxyarray, &bpx_mfdb, dest);
}

void big_pixel(Aint x, Aint y)
{
  big_vpixel(x, y, &scr_mfdb);
}


void b_line(Aint mode, Aint x1, Aint y1, Aint x2, Aint y2)
{
  Aint pxyarray[4];

  vswr_mode(GLOB vdi_hand, MD_REPLACE);
  if (mode == BTIMMAPK)
  {
    pxyarray[0] = x1 + TIMEMAPK_X;
    pxyarray[1] = 399 - y1 - TIMEMAPK_Y;
    pxyarray[2] = x2 + TIMEMAPK_X;
    pxyarray[3] = 399 - y2 - TIMEMAPK_Y;
  }
  else
  {
    pxyarray[0] = x1 + T_XMIN;
    pxyarray[1] = T_YMAX - y1 - 1;
    pxyarray[2] = x2 + T_XMIN;
    pxyarray[3] = T_YMAX - y2 - 1;
  }
  v_pline(GLOB vdi_hand, 2, pxyarray);
  if (x1 != 0)
    big_pixel(pxyarray[0], pxyarray[1]);
}


void b_delete(Aint bild)
{
  GRECT grect;
  MFDB *dest = &screen;

  /* Defaultwerte setzen */
  grect.g_y = 399 - REG_Y - 1 - 70;
  grect.g_w = 71;
  grect.g_h = 71;

  switch(bild)
  {
  case BVSCORE:
#if 0
  		 grect.g_x = 0;
                 grect.g_y = 1;
                 grect.g_w = 568;
                 grect.g_h = 71 + 2;
                 dest = &hidden;
                 break;
#else
		 return;
#endif
  case BSCORE:   grect.g_x = FORM_X + 1;
                 grect.g_y = 399 - SCORE_Y - 1 - 70;
                 grect.g_w = 568;
                 grect.g_h = 71;
                 break;
  case BOPER:    grect.g_x = OPER_X + 1; break;
  case BREGA:    grect.g_x = REG_A_X + 1; break;
  case BREGB:    grect.g_x = REG_B_X + 1; break;
  case BREGC:    grect.g_x = REG_C_X + 1; break;
  case BREGD:    grect.g_x = REG_D_X + 1; break;
  case BREGE:    grect.g_x = REG_E_X + 1; break;
  case BREGF:    grect.g_x = REG_F_X + 1; break;
  case BTIMESCA: grect.g_x = FORM_X + 1;
                 grect.g_y = 399 - TIM_SC_Y - 2;
                 grect.g_w = 568;
                 grect.g_h = 3;
                 break;
  case BTIMMAPK: grect.g_x = TIMEMAPK_X + 1;
                 grect.g_y = 399 - TIMEMAPK_Y - 1 - 45;
                 grect.g_w = 568;
                 grect.g_h = 45;
                 break;
  case BTIMMAPG: grect.g_x = T_XMIN + 1;
                 grect.g_y = T_YMAX - 143;
                 grect.g_w = 568;
                 grect.g_h = 143;
                 break;
  case BMETRO:   objc_xywh(GLOB graphinp, BMETRO, &grect);
                 break;
  }
  xcls(GRECT(grect), dest);
}


void pixel(Aint bild, Aint einsatz, Aint hoehe)
{
  Aint x, y, i;
  Aint quadrat;
  const MFDB *dest = &scr_mfdb;

  quadrat = 1;
  y = 399 - (hoehe + REG_Y);
  switch(bild)
  {
  case BVSCORE:
    x = einsatz;
    y = 71 + 1 - hoehe;
    dest = &hidden;
    break;
  case BSCORE:
    x = einsatz + FORM_X;
    y = 399 - (hoehe + SCORE_Y);
    break;
  case BOPER:
    x = einsatz + OPER_X;
    break;
  case BREGA:
    x = einsatz + REG_A_X;
    break;
  case BREGB:
    x = einsatz + REG_B_X;
    break;
  case BREGC:
    x = einsatz + REG_C_X;
    break;
  case BREGD:
    x = einsatz + REG_D_X;
    break;
  case BREGE:
    x = einsatz + REG_E_X;
    break;
  case BREGF:
    x = einsatz + REG_F_X;
    break;
  case BTIMESCA:
    x = einsatz + FORM_X;
    y = 399 - (hoehe + TIM_SC_Y);
    putpixel(x, y--, 1);
    putpixel(x, y--, 1);
    putpixel(x, y, 1);
    quadrat = 0;
    break;
  case BMETRO:
    x = einsatz + FORM_X;
    switch (hoehe)
    {
    case -1:
      for (i = x - 1; i < x + 2; i++)
      {
        putpixel(i, 399 - SCORE_Y - 71 - 3, 1);
        putpixel(i, 399 - SCORE_Y - 71 - 4, 1);
        putpixel(i, 399 - SCORE_Y - 71 - 5, 1);
        putpixel(i, 399 - SCORE_Y - 71 - 6, 1);
      }
      break;
    case 0:
      putpixel(x, 399 - SCORE_Y - 71 - 3, 1);
      putpixel(x, 399 - SCORE_Y - 71 - 4, 1);
      putpixel(x, 399 - SCORE_Y - 71 - 5, 1);
      putpixel(x, 399 - SCORE_Y - 71 - 6, 1);
      break;
    default:
      putpixel(x, 399 - SCORE_Y - 71 - 3, 1);
      putpixel(x, 399 - SCORE_Y - 71 - 4, 1);
      break;
    }
    quadrat = 0;
    break;
  default:
    check_(1, "pixel: Invalid bild %d", bild);
  }
  if (quadrat != 0)
    big_vpixel(x, y, dest);
}


void save_sprite(Aint mode, Aint x, Aint y, Aint w, Aint h)
{
  MFDB pdest;
  Aint pxyarray[8];

  pxyarray[0] = x;
  pxyarray[1] = y;
  pxyarray[2] = x + w - 1;
  pxyarray[3] = y + h - 1;
  pxyarray[4] = x;
  pxyarray[5] = y;
  pxyarray[6] = x + w - 1;
  pxyarray[7] = y + h - 1;

  switch (mode)
  {
  case FORMULAR: pdest.fd_addr = GLOB formu1; break;
  case OPSFORM:  pdest.fd_addr = GLOB formu2; break;
  default:       check_(TRUE, "(save_sprite) bad mode %d", mode);
  }
  pdest.fd_w       = 640;
  pdest.fd_h       = 400;
  pdest.fd_wdwidth = 40;
  pdest.fd_stand   = 0;
  pdest.fd_nplanes = 1;
  vro_cpyfm(GLOB vdi_hand, 3, pxyarray, &scr_mfdb, &pdest);
}


void show_sprite(Aint mode, Aint x, Aint y, Aint w, Aint h)
{
  MFDB psrc;
  Aint pxyarray[8];

  switch (mode)
  {
  case PFEIL1:   pxyarray[0]  = 0;
                 pxyarray[1]  = 0;
                 pxyarray[2]  = PFEIL1_W - 1;
                 pxyarray[3]  = PFEIL1_H - 1;
                 psrc = pf1_mfdb;
                 x += 4;
                 break;
  case PFEIL2:   pxyarray[0] = 0;
                 pxyarray[1] = 0;
                 pxyarray[2] = PFEIL2_W - 1;
                 pxyarray[3] = PFEIL2_H - 1;
                 psrc = pf2_mfdb;
                 break;
  case OPSFORM:
  case FORMULAR: pxyarray[0] = x;
                 pxyarray[1] = y;
                 pxyarray[2] = x + w - 1;
                 pxyarray[3] = y + h - 1;
                 if (mode == FORMULAR)
                   psrc.fd_addr = GLOB formu1;
                 else
                   psrc.fd_addr = GLOB formu2;
                 psrc.fd_w = 640;
                 psrc.fd_h = 400;
                 psrc.fd_wdwidth = 40;
                 psrc.fd_stand = 0;
                 psrc.fd_nplanes = 1;
                 break;
  default:       check_(TRUE,
                   "(show_sprite) illegal mode %d", mode);
  }
  pxyarray[4] = x;
  pxyarray[5] = y;
  pxyarray[6] = x + w - 1;
  pxyarray[7] = y + h - 1;
  vro_cpyfm(GLOB vdi_hand, 3, pxyarray, &psrc, &scr_mfdb);
}


void show_realt(unsigned Aint time, bool draw)
{
  unsigned long realt;
  GRECT g;
  char *s;

  if (GLOB anfang <= time && time <= GLOB ende)
  {
    /* Darstellung ein */
    
    /* Hundertstelsekunden */
    realt = (mt_stom_time(time, TRUE, -1) - mt_stom_time(GLOB anfang, TRUE, -1)) / 2;
    s = PTEXT(GLOB graphinp, GTIME);
    /* Ausgabe nach Format "  1.00s", wenn m\"oglich */
    if (realt < 60 * 100)		/*  < 1 Minute:	"    1.00s" (s, s/100) */
      sprintf(s, "   %2d.%02ds", (Aint) (realt / 100), (Aint) (realt % 100));
    else if (realt < 60L * 60 * 100)	/* < 1 Stunde:	"01:00.00s" (min, s, s/100) */
      sprintf(s, "%2d:%02d.%02ds", (Aint) (realt / (60 * 100L)),
		 (Aint) ((realt / 100) % 60), (Aint) (realt % 100));
    else				/* > 1 Stunde:	"01:00:00s" (h, min, s) */
    {
      realt /= 100;
      sprintf(s, "%2d:%02d:%02ds", (Aint) (realt / (60 * 60L)),
		 (Aint) ((realt / 60) % 60), (Aint) (realt % 60));
    }

    if (draw)
    {
      if (GLOB graphinp[GTIMEBOX].ob_flags & HIDETREE)
      {
        /* War vorher versteckt, aufdecken */
        GLOB graphinp[GTIMEBOX].ob_flags &= ~HIDETREE;
        objc_draw(GLOB graphinp, GTIMEBOX, MAX_DEPTH, GRECT(GLOB desk));
      }
      else
      {
        /* Nur Wert anpassen */
        objc_draw(GLOB graphinp, GTIME, MAX_DEPTH, GRECT(GLOB desk));
      }
    }
  }
  else
  {
    /* Weg damit */
    if (!(GLOB graphinp[GTIMEBOX].ob_flags & HIDETREE))
    {
      GLOB graphinp[GTIMEBOX].ob_flags |= HIDETREE;
      if (draw)
      {
        objc_xywh(GLOB graphinp, GTIMEBOX, &g);
        objc_draw(GLOB graphinp, ROOT, MAX_DEPTH, GRECT(g));
      }
    }
  }
}


void show_time(Aint mode, Aint x)
{
  Aint takt, obj, i;
  GRECT rect;
  TAKT_EVENT *other_takt;
  char *s, buf[12];

  switch(mode)
  {
  case PFEIL1: sprintf(PTEXT(GLOB graphinp, TIME1), "%5d", x);
               objc_draw(GLOB graphinp, TIME1, 0, GRECT(GLOB desk));
               break;
  case PFEIL2: sprintf(PTEXT(GLOB graphinp, TIME2), "%5d", x);
               objc_draw(GLOB graphinp, TIME2, 0, GRECT(GLOB desk));
               show_realt(x, TRUE);
               break;
  case TAKT:   takt = calc_takt(x);
               if (takt != GLOB the_takt)
               {
                 sprintf(PTEXT(GLOB graphinp, TAKT), "%5d", takt);
                 objc_draw(GLOB graphinp, TAKT, MAX_DEPTH, GRECT(GLOB desk));
                 GLOB the_takt = takt;
               }
               other_takt = get_takt(x);
               if (other_takt != GLOB the_other_takt)
               {
                 sprintf(PTEXT(GLOB graphinp, BARINFO), "%3d%-4d%2d%-2d",
                   other_takt->aufloesung, other_takt->aufloesung == 0 ?
                   0 : get_tempo(other_takt->time) / other_takt->aufloesung,
                   other_takt->zaehler, other_takt->nenner);
                 objc_draw(GLOB graphinp, BARINFO, MAX_DEPTH, GRECT(GLOB desk));
                 GLOB the_other_takt = other_takt;
               }
               break;
  case MAPH:   if (x != (Aint)0x8000)
                 sprintf(PTEXT(GLOB btimmapg, TMAPY), "%5d", x);
               else
                 PTEXT(GLOB btimmapg, TMAPY)[0] = '\0'; /* Text l\"oschen */
               objc_draw(GLOB btimmapg, TMAPY, 0, GRECT(GLOB desk));
               break;
  case MAPX:   if (x != (Aint)0x8000)
                 sprintf(PTEXT(GLOB btimmapg, TMAPX), "%5d", x);
               else
                 PTEXT(GLOB btimmapg, TMAPX)[0] = '\0'; /* Text l\"oschen */
               objc_draw(GLOB btimmapg, TMAPX, 0, GRECT(GLOB desk));
               break;
  case OPEH:
  case OPEX:   if (GLOB km_state == 2)
                 break;	/* Dann ist diese Stelle bedeckt */
               if (mode == OPEH)
		 obj = o_achse2obj(GLOB is_orna ? GLOB grachse : GLOB achseny);
	       else
		 obj = o_achse2obj(GLOB is_orna ? EINSATZZEIT : GLOB achsenx);
	       
               if (x < 1)
                 x = 1;
               if (x > 71)
                 x = 71;

               objc_xywh(GLOB opscore, obj, &rect);
	       if (obj == OITH)
	       {
#ifdef JUNIOR
		 s = "Pitch";
#else
	         s = dm_inst(GLOB e_perform.chan[GLOB score.sound - 1],
	                     GLOB e_perform.prog[GLOB score.sound - 1], x);
#endif
	         strncpy(buf, s, 12);
	         for (i = 0; i < 11; i++)
	           if (buf[i] == '\0')
	             buf[i] = ' ';
	         if (0 != strncmp(buf, GLOB opscore[OITH].ob_spec.tedinfo->te_ptmplt, 11))
	         {
	           strncpy(GLOB opscore[OITH].ob_spec.tedinfo->te_ptmplt, buf, 11);
	         }
	         else
	         {
	           /* Don't update */
                   rect.g_x += rect.g_w - 3*fontw;
                   rect.g_w  = 3*fontw;
	         }
	       }
	       else
	       {
                 rect.g_x += rect.g_w - 3*fontw;
                 rect.g_w  = 3*fontw;
               }
	       
               sprintf(PTEXT(GLOB opscore, obj), "%2d", x);
               objc_draw(GLOB opscore, obj, MAX_DEPTH, GRECT(rect));
               break;
  }
}


void slidebox(Aint mode, Aint *sp_x)
{
  Aint x, xold, sp_old, gedrueckt, dum;
  Aint slidw, xmin, xmax;
  Aint pxyarray[10];

  if (mode == PFEIL1)
  {
    slidw = SLIDER1_W;
    xmin  = XMIN_SL1;
    xmax  = XMAX_SL1;
    cls(*sp_x - 2, SLIDER1_Y + SLIDER1_H, PFEIL1_W, PFEIL1_H);
    pxyarray[1] = pxyarray[3] = SLIDER1_Y;
    pxyarray[5] = pxyarray[7] = SLIDER1_Y + SLIDER1_H - 1;
    pxyarray[9] = SLIDER1_Y + 1;
  }
  else /* mode == PFEIL2 */
  {
    slidw = SLIDER2_W;
    xmin  = XMIN_SL2;
    xmax  = XMAX_SL2;
    cls(*sp_x - 6, SLIDER2_Y + SLIDER2_H, PFEIL2_W, PFEIL2_H);
    pxyarray[1] = pxyarray[3] = SLIDER2_Y;
    pxyarray[5] = pxyarray[7] = SLIDER2_Y + SLIDER2_H - 1;
    pxyarray[9] = SLIDER2_Y + 1;
  }
  pxyarray[0] = pxyarray[6] = pxyarray[8] = *sp_x;
  pxyarray[2] = pxyarray[4] = *sp_x + slidw - 1;

  graf_mkstate (&xold, &dum, &gedrueckt, &dum);
  v_hide_c(GLOB vdi_hand);
  vswr_mode(GLOB vdi_hand, MD_XOR);
  vsl_color(GLOB vdi_hand, 1); /* Schwarz */
  vsl_type(GLOB vdi_hand, SOLID);
  v_pline(GLOB vdi_hand, 5, pxyarray); /* Zeichnen */
  sp_old = *sp_x;
  do{
    graf_mkstate(&x, &dum, &gedrueckt, &dum);
    *sp_x += x - xold;
    xold = x;
    if (*sp_x > xmax)
      *sp_x = xmax;
    if (*sp_x < xmin)
      *sp_x = xmin;
    if (*sp_x != sp_old)
    {
      sp_old = *sp_x;
      if (mode == PFEIL1)
        show_time(mode, scale_time());
      else
      {
        show_time(mode, score_time());
        show_time(TAKT, score_time());
      }
      v_pline(GLOB vdi_hand, 5, pxyarray); /* Verstecken */
      pxyarray[0] = pxyarray[6] = pxyarray[8] = *sp_x;
      pxyarray[2] = pxyarray[4] = *sp_x + slidw - 1;
      v_pline(GLOB vdi_hand, 5, pxyarray); /* Zeichnen */
    }
  }while (gedrueckt != 0);
  v_pline(GLOB vdi_hand, 5, pxyarray); /* Verstecken */
  if (mode == PFEIL1)
    show_sprite(PFEIL1, *sp_x - 6, SLIDER1_Y + SLIDER1_H,
                PFEIL1_W, PFEIL1_H);
  else
    show_sprite(PFEIL2, *sp_x - 6, SLIDER2_Y + SLIDER2_H,
                PFEIL2_W, PFEIL2_H);
  vswr_mode(GLOB vdi_hand, MD_REPLACE);
  v_show_c(GLOB vdi_hand, 0);
}


Aint drag(OBJECT *tree, Aint obj)
{
  GRECT grect;
  Aint mx, my, xoff, yoff, gedrueckt, dum;
  
  graf_mkstate(&mx, &my, &gedrueckt, &dum);
  if (gedrueckt & 0x1)
  {
    objc_xywh(tree, obj, &grect);
    xoff = mx - grect.g_x;
    yoff = my - grect.g_y;
    graf_dragbox(grect.g_w, grect.g_h, grect.g_x, grect.g_y,
                 GRECT(GLOB desk), &mx, &my);
    mx += xoff;
    my += yoff;
    return objc_find(tree, ROOT, MAX_DEPTH, mx, my);
  }
  else
    return -2;
}

