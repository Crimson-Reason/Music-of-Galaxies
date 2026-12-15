/*
 * mvisu.c: Die Zeichenfunktionen
 *
 * $Log:	mvisu.c,v $
 * Revision 14.11  92/06/09  03:22:28  marcel
 * First revision with RCS IDs
 * 
 */

#ifndef	NORCSID
static char rcsid[] = "$Header: /home/marcel/Atari/Presto/RCS/mvisu.c,v 14.11 92/06/09 03:22:28 marcel Exp $";
#endif

#include "system.h"

#include "mdz71.h"
#include "midi.h"
#include "musik.h"
#include "presto.h"

#include "portab.h"
#include <aes.h>
#include <vdi.h>
#include <stdlib.h>
#include "ftools.h"
#include "proto.h"

#include "update.h"
#include "timemap.h"
#include "global.h"


/* ----------------------------------------------------------------------- */
/* b_update()                                                              */
/* ----------------------------------------------------------------------- */

Aint b_update(Aint bild, Aint time)
{
   NOTE_EVENT *noe_beg = NULL; /* Just to make the compiler happy */
   NOTE_EVENT *noe_pos;
   TIME_EVENT *tie_pos;
   TAKT_EVENT *tae_pos, *tae_pre;
   unsigned Aint x, y, x_prev, y_prev, acttime, endtime, xoff;
   Aint fertig, gefunden, xy[10];

   /*
   ** Maus verstecken
   */
   v_hide_c(GLOB vdi_hand);

   /*
   ** loesche Ausgabeflaeche
   */
   b_delete(bild);

   /*
   ** Test Parameter time
   */
   if (bild == BSCORE || bild == BTIMMAPK || bild == BTIMMAPG)
      check(time < 1 || time > 11360 - 568 + 1,
        "(b_update) invalid parameter time = %d", time);

   /*
   ** Darzustellende Kette auswaehlen
   */
   switch (bild)
   {
      case BVSCORE:
      case BSCORE:                                     break;
      case BOPER:    noe_beg = GLOB oper.noe_beg;           break;
      case BREGA:    noe_beg = GLOB reg_a.noe_beg;          break;
      case BREGB:    noe_beg = GLOB reg_b.noe_beg;          break;
      case BREGC:    noe_beg = GLOB reg_c.noe_beg;          break;
      case BREGD:    noe_beg = GLOB reg_d.noe_beg;          break;
      case BREGE:    noe_beg = GLOB reg_e.noe_beg;          break;
      case BREGF:    noe_beg = GLOB reg_f.noe_beg;          break;
      case BTIMESCA:                                   break;
      case BTIMMAPK:                                   break;
      case BTIMMAPG:                                   break;
      case BMETRO:                                     break;
      default:
         check(TRUE, "(b_update) wrong bild-parameter %d", bild);
   }

   /*
   ** Kette durchwandern und ggf. Pixel ausgeben
   */
   switch (bild)
   {
      /* --------------------------------------------------------------- */
      case BSCORE:
         /* Allf\"alliger noch vorhandener Cursor wird jetzt gel\"oscht */
         reset_curspos();
         /* Faellt durch! */
      case BVSCORE:
         /*
         ** Suche nach dem ersten Ton-Ereignis mit t >= time
         */
         noe_pos  = GLOB score.noe_beg;
         gefunden = 0;

         while ((!gefunden) && (noe_pos != NULL))
            if ((gefunden = (noe_pos->time >= time)) == 0)
               noe_pos = noe_pos->next;

         fertig = 0;

         while ((!fertig) && (noe_pos != NULL))
            if ((fertig = noe_pos->time > time + 567) == 0)
            {
               x = noe_pos->time - time + 1;
               y = get_note_wert(noe_pos, GLOB grachse);
               if (GLOB score.enabled[noe_pos->sound - 1])
               {
                 pixel(bild, x, y);
                 if (GLOB pianola && GLOB grachse != DAUER && bild != BVSCORE)
                 {
                   xy[0] = xy[2] = x + FORM_X;
                   xy[1] = xy[3] = 399 - (y + SCORE_Y);
                   xy[0] += 2;
                   xy[2] += noe_pos->dauer - 1;
                   if (xy[2] > FORM_X + 567)
                     xy[2] = FORM_X + 567;
                   if (xy[2] >= xy[0])
                     v_pline(GLOB vdi_hand, 2, xy);
                 }
               }
               noe_pos = noe_pos->next;
            }

         /* Netz darstellen, falls vollst\"andig definiert */
         if (GLOB zeigen && GLOB netz.defined == 3 && bild != BVSCORE)
         {
           xy[0] = FORM_X;
           xy[1] = 399 - SCORE_Y;
           xy[2] = FORM_X + 568;
           xy[3] = 399 - 71 - SCORE_Y;
           vs_clip(GLOB vdi_hand, 1, xy);

	   /* Ausmasse festlegen */
           xy[0] = FORM_X - time + 1	+ GLOB netz.start.t0;
           xy[1] = 399 - SCORE_Y	- GLOB netz.start.t1;
           xy[2] = FORM_X - time + 1	+ GLOB netz.start.t0 + GLOB netz.v1.t0;
           xy[3] = 399 - SCORE_Y	- GLOB netz.start.t1 - GLOB netz.v1.t1;
           xy[4] = FORM_X - time + 1	+ GLOB netz.start.t0 + GLOB netz.v1.t0 + GLOB netz.v2.t0;
           xy[5] = 399 - SCORE_Y	- GLOB netz.start.t1 - GLOB netz.v1.t1 - GLOB netz.v2.t1;
           xy[6] = FORM_X - time + 1	+ GLOB netz.start.t0 + GLOB netz.v2.t0;
           xy[7] = 399 - SCORE_Y	- GLOB netz.start.t1 - GLOB netz.v2.t1;
           xy[8] = xy[0];
           xy[9] = xy[1];

           /* Rahmen zeichnen */
           vswr_mode(GLOB vdi_hand, MD_REPLACE);
           v_pline(GLOB vdi_hand, 5, xy);

           /* ...und Inhalt */
           vswr_mode(GLOB vdi_hand, MD_TRANS);
	   vsf_interior(GLOB vdi_hand, 2);
	   vsf_color(GLOB vdi_hand, 1);
           v_fillarea(GLOB vdi_hand, 5, xy);

           /* Clipping etc. r\"uckg\"angig machen */
           vswr_mode(GLOB vdi_hand, MD_REPLACE);
           vs_clip(GLOB vdi_hand, 0, xy); /* xy ist dummy */
         }
         break;
      /* --------------------------------------------------------------- */
      case BOPER:
      case BREGA:
      case BREGB:
      case BREGC:
      case BREGD:
      case BREGE:
      case BREGF:
         fertig  = 0;
         noe_pos = noe_beg;
         while ((!fertig) && (noe_pos != NULL))
            if ((fertig = ((Aint)noe_pos->time > 71)) == 0)
            {
               x = noe_pos->time;
               y = get_note_wert(noe_pos, GLOB grachse);
               if (GLOB score.enabled[noe_pos->sound - 1])
               {
                 pixel(bild, x, y);
                 if (GLOB pianola && GLOB grachse != DAUER)
                 {
                   switch (bild)
                   {
		      case BOPER: xoff = OPER_X; break;
		      case BREGA: xoff = REG_A_X; break;
		      case BREGB: xoff = REG_B_X; break;
		      case BREGC: xoff = REG_C_X; break;
		      case BREGD: xoff = REG_D_X; break;
		      case BREGE: xoff = REG_E_X; break;
		      case BREGF: xoff = REG_F_X; break;
		      default:    check(1,"b_update: Ungueltiges Bild %d", bild);
                   }
                   xy[0] = xy[2] = x + xoff;
                   xy[1] = xy[3] = 399 - (y + REG_Y);
                   xy[0] += 2;
                   xy[2] += noe_pos->dauer - 1;
                   if (xy[2] > xoff + 71)
                     xy[2] = xoff + 71;
                   if (xy[2] >= xy[0])
                     v_pline(GLOB vdi_hand, 2, xy);
                 }
               }
               noe_pos = noe_pos->next;
            }
         break;
      /* --------------------------------------------------------------- */
      case BTIMESCA:
         fertig  =  0;
         x_prev  = -1;
         noe_pos = GLOB score.noe_beg;

         while ((!fertig) && (noe_pos != NULL))
         {
            if ((fertig = (noe_pos->time > 11360)) == 0)
            {
               /*
               ** Nur fuer je zwanzig Zeiteinheiten wird
               ** ein Bildpunkt ausgegeben - vorausgesetzt, dass in
               ** diesem Zeitintervall ein Ton-Ereignis liegt
               */
               if (GLOB score.enabled[noe_pos->sound - 1])
               {
                 x = (noe_pos->time - 1)/20 + 1;
                 if (x != x_prev)
                 {
                    x_prev = x;
                    y      = 0;
                    pixel(bild, x, y);
                 }
               }
               noe_pos = noe_pos->next;
            }
         }
         break;
      /* --------------------------------------------------------------- */
      case BTIMMAPG:
      case BTIMMAPK:
         /* Nicht die echte Tempokurve? */
         if (GLOB xscore.contstate.major != 0)
         {
           if (GLOB xscore.contstate.major == 1)
             tx_update(bild, time);
           else
             cd_update(bild, GLOB xscore.contstate.major, GLOB xscore.contstate.minor, time);
           break;
         }
         vswr_mode(GLOB vdi_hand, MD_TRANS);
         /* Soll diese ueberhaupt gezeichnet werden? */
         if (!(GLOB xscore.contstate.minor == 3 && GLOB xscore.sub_pos != NULL
          || GLOB xscore.contstate.minor == 1
             && GLOB xscore.sub_pos != NULL && GLOB xscore.sub_pos->parent != NULL))
         {
           /* Welche ist aktiv? */
           if (GLOB xscore.sub_pos == NULL)
             vsl_type(GLOB vdi_hand, SOLID);
           else
             vsl_type(GLOB vdi_hand, USERLINE);
           /* Faellt durch! */
           /*
	   ** Suche nach dem ersten Ton-Ereignis mit t >= time
	   */
	   tie_pos  = GLOB score.tie_beg;
	   gefunden = 0;
  
	   while ((!gefunden) && (tie_pos != NULL))
	      if ((gefunden = (tie_pos->time >= time)) == 0)
		 tie_pos = tie_pos->next;
  
	   check0(!gefunden,
	     "(b_update) error 1 in time event queue");
  
	   /*
	   ** berechne Tempo zu Beginn der Darstellungszeit
	   */
	   if (tie_pos->time != time)
	   {
	      /*
	      ** Interpoliere Tempo zur Darstellungszeit 0
	      */
	      check0(tie_pos->prev == NULL,
		"(b_update) error 2 in time event queue");
  
	      x_prev = 0;
	      y_prev = lin2log(bild, get_tempo(time));
	   }
	   else
	   {
	      /*
	      ** Genau zur Darstellungszeit 1 existiert ein Ereignis,
	      ** also keine Interpolation noetig.
	      */
	      x_prev = 0;
	      y_prev = lin2log(bild, (double) tie_pos->tempo);
	   }
  
	   fertig = 0;
	   while ((!fertig) && (tie_pos != NULL))
	   {
	      if ((fertig = (tie_pos->time >= time + 567)) == 0)
	      {
		 x = tie_pos->time - time + 1;
		 y = lin2log(bild, (double) tie_pos->tempo);
  
		 b_line(bild, x_prev, y_prev, x, y /***, 1***/);
  
		 tie_pos = tie_pos->next;
		 x_prev = x;
		 y_prev = y;
	      }
	   }
  
	   /*
	   ** Das letzte Ereignis wird ausgegeben.
	   ** Wenn zur Darstellungszeit 568 kein Ereignis existiert,
	   ** dann wird das Tempo zur Darstellungszeit 569 interpoliert.
	   */
	   check0(tie_pos == NULL,
	     "(b_update) error 3 in time event queue");
  
	   if (tie_pos->time == time + 567)
	   {
	      x = 568;
	      y = lin2log(bild, (double) tie_pos->tempo);
	   }
	   else
	   {
	      /*
	      ** Berechnung des Tempos zum Zeitpunkt 569
	      */
	      x = 569;
	      y = lin2log(bild, get_tempo(time + 568));
	   }
  
	   /*
	   ** Aufruf der Graphik-Funktion
	   */
	   b_line(bild, x_prev, y_prev, x, y);
         }
         mt_update(bild, time);
         vswr_mode(GLOB vdi_hand, MD_REPLACE);
         break;
      /* --------------------------------------------------------------- */
      case BMETRO:
         tae_pos = GLOB score.tae_beg;
         tae_pre = NULL;
         while (tae_pos != NULL && tae_pos->time <= time)
         {
           tae_pre = tae_pos;
           tae_pos = tae_pos->next;
         }
         acttime = time;
         do{
           if (tae_pre->time == acttime)
             pixel(bild, acttime - time + 1, -1);
           if (tae_pos != NULL && tae_pos->time < time + 568)
             endtime = tae_pos->time;
           else
             endtime = time + 568;
           if (tae_pre->aufloesung != 0)
           {
             for (x = acttime; x < endtime; x++)
             {
               if ((x - tae_pre->time) % tae_pre->aufloesung == 0)
                 pixel(bild, x - time + 1,
                       ((x - tae_pre->time) / tae_pre->aufloesung)
                         % tae_pre->zaehler);
             }
           }
           tae_pre = tae_pos;
           if (tae_pos != NULL)
           {
             acttime = tae_pos->time;
             tae_pos = tae_pos->next;
           }
         }while (tae_pre != NULL && acttime < time + 568);
         break;
      }

   if (bild == BTIMMAPK || bild == BSCORE || bild == BVSCORE)
     blk_show(bild, time, GLOB anfang, GLOB ende);
   /*
   ** Maus wieder zeigen
   */
   v_show_c(GLOB vdi_hand, 1);

   return 1;
}


/* ----------------------------------------------------------------------- */
/* o_update()                                                              */
/* ----------------------------------------------------------------------- */

Aint o_update(Aint achsenx, Aint achseny)
{
   VEKTOR p;
   Aint acttime, endtime, x, realx, time, xy[4];
   TAKT_EVENT *tae_pos, *tae_pre;
   char buf[5];
   Aint dummy;

   /* Allf\"alliger noch vorhandener Cursor wird jetzt gel\"oscht */
   reset_curspos();

   /*
   ** Maus verstecken
   */
   v_hide_c(GLOB vdi_hand);

   /*
   ** zuerst Ausgabeflaeche loeschen
   */
   o_delete();

   /*
   ** Schleife ueber alle Ton-Ereignisse des OpScores
   */
   vswr_mode(GLOB vdi_hand, MD_REPLACE);

   GLOB oper.noe_pos = GLOB oper.noe_beg;
   while (GLOB oper.noe_pos != NULL)
   {
      o_getpunkt(achsenx, achseny, GLOB oper.noe_pos, &p);
      if (GLOB score.enabled[GLOB oper.noe_pos->sound - 1])
      {
        o_pixel(p.t0, p.t1, GLOB oper.noe_pos->sound, 3);
        if (GLOB pianola && achsenx == EINSATZZEIT && achseny != DAUER)
        {
          xy[0] = xy[2] = 5 * p.t0 + O_XMIN + 1 - 1;
          xy[1] = xy[3] = O_YMAX - 5 * p.t1 + 1;
          xy[2] += 5 * GLOB oper.noe_pos->dauer - 2;
          if (xy[2] > O_XMAX)
            xy[2] = O_XMAX;
	  v_pline(GLOB vdi_hand, 2, xy);
	}
      }
      GLOB oper.noe_pos = GLOB oper.noe_pos->next;
   }

   /* Zuerst Ausgabeflaeche loeschen */
   cls(O_XMIN + 4 - 1, O_YMIN - 10, O_XMAX - O_XMIN, 9);

   /*
   ** Takte darstellen
   */
   time = GLOB oper.time;
   tae_pos = GLOB score.tae_beg;
   tae_pre = NULL;
   while (tae_pos != NULL && tae_pos->time <= time)
   {
     tae_pre = tae_pos;
     tae_pos = tae_pos->next;
   }
   acttime = time;
   do{
     realx = O_XMIN + 4 + 5 * (acttime - time);
     if (tae_pre->time == acttime)
     {
       pline(realx - 1, O_YMIN - 2, realx - 1, O_YMIN - 10);
       pline(realx    , O_YMIN - 2, realx    , O_YMIN - 10);
       pline(realx + 1, O_YMIN - 2, realx + 1, O_YMIN - 10);
     }
     if (tae_pos != NULL && tae_pos->time < time + 71)
       endtime = tae_pos->time;
     else
       endtime = time + 71;
     if (tae_pre->aufloesung != 0)
     {
       for (x = acttime; x < endtime; x++)
       {
         if ((x - tae_pre->time) % tae_pre->aufloesung == 0)
         {
           /* Genau auf dem Taktanfang? */
           if (((x - tae_pre->time) / tae_pre->aufloesung) % tae_pre->zaehler)
             pline(realx, O_YMIN - 2, realx, O_YMIN - 5);
           else
             pline(realx, O_YMIN - 2, realx, O_YMIN - 10);
         }
         realx += 5;
       }
     }
     tae_pre = tae_pos;
     if (tae_pos != NULL)
     {
       acttime = tae_pos->time;
       tae_pos = tae_pos->next;
     }
   } while (tae_pre != NULL && acttime < time + 71);
   
   /*
   ** Taktnummer angeben
   */
   if (GLOB km_state != 1)	/* Noten"dialog" nicht ueberschreiben */
   {
     x = calc_takt(time);
     cls(O_XMAX, O_YMIN - 4 - 15, 4 * 8, 16);
     if (x < 9999)
     {
       sprintf(buf, "%4d", x);
       /* Sicherheitshalber Alignment wieder setzen, keine Ahnung,
       ** weshalb es sich verschieben koennte
       */
       vst_alignment(GLOB vdi_hand, 0, 0, &dummy, &dummy);
       vswr_mode(GLOB vdi_hand, MD_TRANS);
       v_gtext(GLOB vdi_hand, O_XMAX, O_YMIN - 4, buf);
       vswr_mode(GLOB vdi_hand, MD_REPLACE);
     }
   }

   o_redraw();
   /*
   ** Maus wieder zeigen
   */
   v_show_c(GLOB vdi_hand, 1);

   return 1;
}


/* ----------------------------------------------------------------------- */

