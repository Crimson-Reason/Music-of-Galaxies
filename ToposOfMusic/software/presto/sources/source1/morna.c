/*
 * morna.c : Ornament-Operationen
 *
 * $Log:	morna.c,v $
 * Revision 14.12  92/06/23  00:35:58  marcel
 * NeXTified, so that it can be compiled on a NeXT
 * 
 * Revision 14.11  92/06/09  03:22:18  marcel
 * First revision with RCS IDs
 * 
 */

#ifndef	NORCSID
static char rcsid[] = "$Header: /home/marcel/Atari/Presto/RCS/morna.c,v 14.12 92/06/23 00:35:58 marcel Exp $";
#endif

#include "system.h"

#include "mdz71.h"
#include "midi.h"
#include "musik.h"
#include "presto.h"

#include "portab.h"
#include <tos.h>
#include <aes.h>
#include <stdlib.h>
#include <string.h>
#include "ftools.h"
#include "proto.h"

#include "update.h"
#include "global.h"

/* ----------------------------------------------------------------------- */
/* load_motiv()                                                            */
/* ----------------------------------------------------------------------- */

Aint load_motiv(unsigned Aint time, unsigned Aint a, unsigned Aint e)
{
  NOTE_EVENT *noe_pre;
  NOTE_EVENT *noe_neu;
  NOTE_EVENT *noe_pos;
  int	delta;

  /*
  ** Test Parameter time
  */
  check(time < 1 || time > 11290,        /* 11290 == 11360 - 71 + 1 */
    "(load_motiv) wrong time=%hu", time);

  /*
  ** Warn-Box ausgeben
  */
  if (GLOB motiv.noe_beg != NULL)
  {
    graf_mouse(ARROW, NULL);
    if (form_alert(1, 
#ifdef GERMAN
        "[2][|Altes Motiv durch|ein neues ersetzen?][OK|ABBRUCH]") == 2)
#else
        "[2][|Replace old motif?][OK|Cancel]") == 2)
#endif
      return 0;
  }
  else
  {
    graf_mouse(ARROW, NULL);
#ifdef GERMAN
    if (form_alert(1, "[2][|Motiv definieren?][OK|ABBRUCH]") == 2)
#else
    if (form_alert(1, "[2][|Define motif?][OK|Cancel]") == 2)
#endif
      return 0;
  }


  /*
  ** Biene zeigen
  */
  graf_mouse(HOURGLASS, NULL);

  /*
  ** altes Motiv loeschen
  */
  noe_pos = GLOB motiv.noe_beg;

  while (noe_pos != NULL)
  {
    noe_pre = noe_pos;
    noe_pos = noe_pos->next;
    free(noe_pre);
  }

  GLOB motiv.noe_beg = NULL;
  GLOB motiv.noe_pos = NULL;
  GLOB motiv.time    = time;

  /*
  ** Ton-Ereignisse des Operating-Scores in das Motiv-Register kopieren
  */
  if (a == 0 && e == 0)
  {
    delta = 0;
    /* Motiv aus lokaler Score nehmen */
    noe_pos = GLOB oper.noe_beg;
  }
  else
  {
    delta = a - 1;
    noe_pos = GLOB score.noe_beg;

    /* Ungewollte Noten ueberspringen */
    while (noe_pos != NULL && noe_pos->time < a)
      noe_pos = noe_pos->next;
  }
  
  GLOB motiv.time = time;

  while (noe_pos != NULL && (e == 0 || noe_pos->time < e))
  {
/* Auf enabled wird w\"ahrend dem Ornament-Algorithmus getestet! */
/*    if (GLOB score.enabled[noe_pos->sound - 1]) */
    {
      /*
      ** aktuelles Ereignis des Operating-Scores kopieren
      */
      if ((noe_neu = copy_noe(noe_pos)) == NULL)
      {
        nomem();
        return 0;
      }

      /*
      ** Blockanfang/Registeranfang ist Zeit 1
      */
      noe_neu->time -= delta;

      /*
      ** neues Ereignis im Motiv-Register anketten
      */
      if (GLOB motiv.noe_beg == NULL)
        GLOB motiv.noe_beg = noe_neu;
      else
        GLOB motiv.noe_pos->next = noe_neu;

      noe_neu->next = NULL;
      noe_neu->prev = GLOB motiv.noe_pos;
      GLOB motiv.noe_pos = noe_neu;

      /*
      ** weiter im (Operating-)Score
      */
      noe_pos = noe_pos->next;
    }
  }

  /*
  ** Pfeil zeigen
  */
  graf_mouse(ARROW, NULL);

  return 1;
}

/* ----------------------------------------------------------------------- */
/* bit_set()                                                               */
/* ----------------------------------------------------------------------- */

void bit_set(unsigned Aint x, unsigned Aint y, unsigned char *bitfeld,
	     unsigned Aint a, unsigned Aint e)
{
  if (x >= a && x < e && y >= 1 && y <= 71)
  {
    *(bitfeld + y/8 + 9*(x-a)) |= 0x01 << (y % 8);
  }
}


/* ----------------------------------------------------------------------- */
/* bit_test()                                                              */
/* ----------------------------------------------------------------------- */

Aint bit_test(unsigned Aint x, unsigned Aint y, unsigned char *bitfeld,
	      unsigned Aint a, unsigned Aint e)
{
  if ((x >= a) && (x < e) && (y >= 1) && (y <= 71))
    return *(bitfeld + y/8 + 9*(x-a)) & (0x01 << (y % 8));
  else
    return 0;
}


/* ----------------------------------------------------------------------- */
/*  alteration                                                             */
/* ----------------------------------------------------------------------- */

void alteration(unsigned char *bitfeld, Aint modus, Aint *x,
		Aint *y, unsigned Aint a, unsigned Aint e,
		Aint promille, Aint schiene)
{
   /* Die Koordinaten muessen signed sein, da mit ihnen Differenzen
   ** berechnet werden */
   Aint		 xl, yl;
   Aint          radius;
   Aint          fertig;
   Aint          i;
   long		 deltax1000, deltay1000, dx, dy;

   xl = *x;
   yl = *y;

   radius = 1;

   /*
   ** Test, ob genau fuer (x, y) ein Bit im bitfeld gesetzt ist
   */
   fertig = bit_test(xl, yl, bitfeld, a, e);

   /*
   ** Ansonsten wird (x, y) zum "naechstliegenste" (xl, yl) verschoben, 
   ** fuer das ein Bit gesetzt ist
   */

   while (!fertig && radius <= 32)
   {
      switch (modus)
      {
         case ALTERO: yl++; break;
         case ALTERR: xl++; break;
         case ALTERU: yl--; break;
         case ALTERL: xl--; break;
      }

      if (modus == ALTERO)
      {
         i = 0;
         while (!fertig && i < radius)
         {
            fertig = bit_test(xl, yl, bitfeld, a, e);
            if (!fertig)
            {
               yl--; xl++; i++;
            }
         }
      }

      if ((modus == ALTERO) ||
          (modus == ALTERR))
      {
         i = 0;
         while (!fertig && i < radius)
         {
            fertig = bit_test(xl, yl, bitfeld, a, e);
            if (!fertig)
            {
               yl--; xl--; i++;
            }
         }
      }

      if ((modus == ALTERO) ||
          (modus == ALTERR) ||
          (modus == ALTERU))
      {
         i = 0;
         while (!fertig && i < radius)
         {
            fertig = bit_test(xl, yl, bitfeld, a, e);
            if (!fertig)
            {
               yl++; xl--; i++;
            }
         }
      }

      /* immer: */

      i = 0;
      while (!fertig && i < radius)
      {
         fertig = bit_test(xl, yl, bitfeld, a, e);
         if (!fertig)
         {
            yl++; xl++; i++;
         }
      }

      if ((modus == ALTERR) ||
          (modus == ALTERU) ||
          (modus == ALTERL))
      {
         i = 0;
         while (!fertig && i < radius)
         {
            fertig = bit_test (xl, yl, bitfeld, a, e);
            if (!fertig)
            {
               yl--; xl++; i++;
            }
         }
      }

      if ((modus == ALTERU) ||
          (modus == ALTERL))
      {
         i = 0;
         while (!fertig && i < radius)
         {
            fertig = bit_test(xl, yl, bitfeld, a, e);
            if (!fertig)
            {
               yl--; xl--; i++;
            }
         }
      }

      if (modus == ALTERL)
      {
         i = 0;
         while (!fertig && i < radius)
         {
            fertig = bit_test(xl, yl, bitfeld, a, e);
            if (!fertig)
            {
               yl++; xl--; i++;
            }
         }
      }

      radius++;
   }

   /*
   ** Position nur dann veraendern, wenn ein Nachbarpunkt im bitfeld
   ** gefunden wurde (also wenn die Schleife nicht mit (radius > 32) endete).
   */
   if (fertig)
   {
      dx = deltax1000 = (long)(xl - *x) * (long)promille;
      dy = deltay1000 = (long)(yl - *y) * (long)promille;

      switch (schiene)
      {
      /* Verschiedene Projektionen */
      case ASVER:	dx = 0;				/* Ordinate */
      			break;
      case ASHOR:	dy = 0;				/* Abszisse */
      			break;
      			/* Bei den naechsten beiden Operationen
      			 * gehen Informationen verloren, und
      			 * zwar maximal 1/2000stel (vernachlaessigbar)
      			 */
      case ASDIA:	dx = (deltax1000 + deltay1000)/2; /* Diagonale */
      			dy = (deltax1000 + deltay1000)/2;
      			break;
      case ASGDI:	dx = (deltax1000 - deltay1000)/2; /* Gegendiagonale */
      			dy = (deltay1000 - deltax1000)/2;
      			break;
      default:          break;				/* Beliebige */
      }
      /* Wieder ins Verhaeltnis bringen, inklusive Rundung */
      if (dx >= 0)
        dx = (dx + 500)/1000;
      else
        dx = -((-dx + 500)/1000);
      if (dy >= 0)
        dy = (dy + 500)/1000;
      else
        dy = -((-dy + 500)/1000);

      *x += (Aint)dx;
      *y += (Aint)dy;
   }
}


/* ----------------------------------------------------------------------- */
/* ornament()                                                              */
/* ----------------------------------------------------------------------- */

Aint ornament(Aint modus, unsigned Aint a, unsigned Aint e, Aint schiene)
{
  Aint promfrom, promto;
  char *aproz2;

  promfrom = 10 * atoi(PTEXT(GLOB alterat, APROZENT));
  aproz2 = PTEXT(GLOB alterat, APROZ2);
  if (aproz2[0] >= '0' && aproz2[0] <= '9' || aproz2[0] == '-')
    promto = 10 * atoi(aproz2);
  else
    promto = promfrom; /* keine andere Zahl angegeben */
  return promille_ornament(modus, a, e, schiene, promfrom, promto);
}

Aint promille_ornament(Aint modus, unsigned Aint a, unsigned Aint e,
                       Aint schiene, Aint promfrom, Aint promto)
{
   unsigned char *bitfeld = NULL; /* Just to make the compiler happy */
   NOTE_EVENT    *noe_pre;
   NOTE_EVENT    *noe_neu, *noe_pos;
   REG           horiz_kette, pseudo;

   Aint         gefunden;
   Aint         fertig;
   Aint         promille, promtime;

   Aint		  	x, y;
   Aint         v1_akt, v2_akt;
  
   /**** MTK neu ****/
   GLOB 		motiv.time = score_time();

   /*
   ** Biene zeigen
   */
   graf_mouse(HOURGLASS, NULL);

   /*
   ** Test der Bearbeitungsgrenzen im Score
   */
   if (a == 0)
   {
#ifdef GERMAN
     form_alert(1, "[1][|Kein Block definiert!][Abbruch]");
#else
     form_alert(1, "[1][|Missing block!][Cancel]");
#endif
     return 0;
   }
   check2(a < 1 || a >= e || e > 11360, 
     "(ornament) wrong [A..E] = [%u..%u]", a, e);

   /*
   ** Es gibt prinzipiell drei Arbeitsmodi:
   ** Differenz, Vereinigung und Alteration.
   */

   /*
   ** Zuerst wird eine geeignete Repraesentation des Netzes erstellt
   */
   switch (modus)
   {
      case OSCHNITT:
      case ALTERO:
      case ALTERU:
      case ALTERL:
      case ALTERR:
         /*
         ** Speicherplatz fuer Bitfeld
         */
         if ((bitfeld = (char *)malloc (9 * (e-a+1))) == NULL)
         {
            nomem();
            return(0);
         }

         /*
         ** Bitfeld initialisieren
         */
         memset(bitfeld, 0, 9 * (e-a+1));

         /*
         ** Bitfeld nach Massgabe der Netz-Daten setzen
         */
         noe_pos = GLOB motiv.noe_beg;
         while (noe_pos != NULL)
         {
            if (GLOB score.enabled[noe_pos->sound - 1])
            {
               for (v1_akt = GLOB netz.v1_min; v1_akt <= GLOB netz.v1_max; v1_akt++)
               {
                  for (v2_akt = GLOB netz.v2_min; v2_akt <= GLOB netz.v2_max; v2_akt++)
                  {
                     x = noe_pos->time + GLOB motiv.time - 1
                       + GLOB netz.v1.t0 * v1_akt + GLOB netz.v2.t0 * v2_akt;
                     y = get_note_wert(noe_pos, GLOB grachse)
                       + GLOB netz.v1.t1 * v1_akt + GLOB netz.v2.t1 * v2_akt;
 
                     if ((x >= a) && (x < e) && (y >= 1) && (y <= 71))
                        bit_set (x, y, bitfeld, a, e);
 
                     if (maus_status() & 0x02)
                     {
                        graf_mouse (ARROW, NULL);
 
                        if (form_alert
#ifdef GERMAN
            (2, "[2][Ornament-Algorithmus|abbrechen?][Ja| Weiter ]") == 1)
#else
            (2, "[2][|Interrupt?][Yes|Continue]") == 1)
#endif
                        {
                           free(bitfeld);
                           return(0);
                        }
                        else
                           graf_mouse(HOURGLASS, NULL);
                     }
                  }
               }
            }
            noe_pos = noe_pos->next;
         }
         break;
      case OVEREIN:
        /*
        ** Netz durch Vervielfaeltigung der Tonereignisse selbst erzeugen
        */
        horiz_kette.noe_beg = NULL;
        horiz_kette.noe_pos = NULL;
        noe_pos = GLOB motiv.noe_beg;
        while (noe_pos != NULL)
        {
          if (GLOB score.enabled[noe_pos->sound - 1])
          {
            for (v2_akt = GLOB netz.v2_min; v2_akt <= GLOB netz.v2_max; v2_akt++)
            {
              for (v1_akt = GLOB netz.v1_min; v1_akt <= GLOB netz.v1_max; v1_akt++)
              {
                x = noe_pos->time + GLOB motiv.time - 1
                  + GLOB netz.v1.t0 * v1_akt + GLOB netz.v2.t0 * v2_akt;
                y = get_note_wert(noe_pos, GLOB grachse)
                  + GLOB netz.v1.t1 * v1_akt + GLOB netz.v2.t1 * v2_akt;
  
                if (x >= a && x < e && y > 0 && y <= 71)
                {
                  /*
                  ** Tonereignis kopieren, time und hoehe mit (x, y)
                  ** belegen und anketten
                  */
                  if ((noe_neu = copy_noe(noe_pos)) == NULL)
                  {
                    nomem();
                    return 0;
                  }
                  noe_neu->time  = x;
                  set_note_wert(noe_neu, GLOB grachse, y);
  
                  if (horiz_kette.noe_beg == NULL)
                    horiz_kette.noe_beg = noe_neu;
                  else
                    horiz_kette.noe_pos->next = noe_neu;
                  noe_neu->next       = NULL;
                  noe_neu->prev       = horiz_kette.noe_pos;
                  horiz_kette.noe_pos = noe_neu;
                }
              }
              /*
              ** Jede horizontale Vervielfaeltigung eines festen Punktes
              ** bei fester vertikaler Verschiebung wird sortiert und zum
              ** Score "gemischt"
              */
              if (maus_status() & 0x02)
              {
                graf_mouse (ARROW, NULL);
 
                if (form_alert
#ifdef GERMAN
            (2, "[2][Ornament-Algorithmus|abbrechen?][Ja| Weiter ]") == 1)
#else
            (2, "[2][|Interrupt?][Yes|Continue]") == 1)
#endif
                   return 0;
                 else
                   graf_mouse(HOURGLASS, NULL);
              }
              sort_reg(&horiz_kette);
              merge_score(&horiz_kette);
            }
          }
          noe_pos = noe_pos->next;
        }
        break;
      default:
         check(TRUE, "(ornament) wrong modus=%d", modus);
   }

   switch (modus)
   {
      case OSCHNITT:

         /*
         ** Jedes Tonereignis des Scores im Bereich [a..e], an dessen
         ** Koordinaten (time, hoehe) kein bit im bitfeld gesetzt ist, 
         ** wird geloescht.
         */
         GLOB score.noe_pos = GLOB score.noe_beg;
         gefunden      = 0;

         while (!gefunden && GLOB score.noe_pos != NULL)
         {
            gefunden = (GLOB score.noe_pos->time >= a);
            if (!gefunden)
               GLOB score.noe_pos = GLOB score.noe_pos->next;
         }

         if (gefunden)
         {
            fertig = 0;

            while (!fertig && GLOB score.noe_pos != NULL)
            {
               fertig = (GLOB score.noe_pos->time >= e);
               if (!fertig)
               {
               /**** MTK ****/
               
                  /*
                  ** Teste Bit fuer aktuelles Ereignis
                  x = GLOB score.noe_pos->time + GLOB motiv.time - 1;
                  */
                  x = GLOB score.noe_pos->time;
                  y = get_note_wert(GLOB score.noe_pos, grachse);

                  if (GLOB score.enabled[GLOB score.noe_pos->sound - 1] &&
                      !bit_test (x, y, bitfeld, a, e))
                  {
                     noe_pre       = GLOB score.noe_pos;
                     GLOB score.noe_pos = GLOB score.noe_pos->next;
                     del_noe(&GLOB score.noe_beg, noe_pre);
                  }
                  else
                     GLOB score.noe_pos = GLOB score.noe_pos->next;
 
                  if (maus_status() & 0x02)
                  {
                     graf_mouse(ARROW, NULL);
                     if (form_alert
#ifdef GERMAN
        (2, "[2][Ornament-Algorithmus|abbrechen?][Ja| Weiter ]") == 1)
#else
        (2, "[2][|Interrupt?][Yes|Continue]") == 1)
#endif
                        fertig = TRUE;
                     graf_mouse(HOURGLASS, NULL);
                  }
               }
            }
         }
         break;
      case OVEREIN:
         /*
         ** nichts mehr zu tun
         */
         break;
      case ALTERO:
      case ALTERU:
      case ALTERL:
      case ALTERR:
         promille = promfrom;
         promtime = a;
         
         /*
         ** Jedes Tonereignis des Scores im Bereich [a..e], an dessen
         ** Koordinaten (time, hoehe) kein bit im bitfeld gesetzt ist, 
         ** wird nach dem Alterations-Algorithmus verschoben.
         */
         GLOB score.noe_pos = GLOB score.noe_beg;
         gefunden      = 0;

         while (!gefunden && GLOB score.noe_pos != NULL)
         {
            gefunden = (GLOB score.noe_pos->time >= a);
            if (!gefunden)
               GLOB score.noe_pos = GLOB score.noe_pos->next;
         }

         if (gefunden)
         {
            fertig = 0;

            while ((!fertig) && (GLOB score.noe_pos != NULL))
            {
               fertig = (GLOB score.noe_pos->time >= e);
               if (!fertig)
               {
                  noe_pre = GLOB score.noe_pos;
                  GLOB score.noe_pos = GLOB score.noe_pos->next;
                  if (GLOB score.enabled[noe_pre->sound - 1])
                  {
                     x = noe_pre->time;
                     y = get_note_wert(noe_pre, GLOB grachse);
                     
                     if (noe_pre->time != promtime)
                     {
                       promtime = noe_pre->time;
                       if (promfrom < promto)
                         promille = promfrom + umuldiv(promto-promfrom,
                                                 promtime-a, e-a);
                       else if (promfrom > promto)
                         promille = promfrom - umuldiv(promfrom-promto,
                                                 promtime-a, e-a);
                     }

                     alteration(bitfeld, modus, &x, &y, a, e, promille, schiene);

                     noe_pre->time  = x;
                     set_note_wert(noe_pre, GLOB grachse, y);

                     /* Bad note? */
                     if (y < 1 || y > 71 || x < 1 || x > 11359)
                       del_noe(&GLOB score.noe_beg, noe_pre);
                  }
                  if (maus_status() & 0x02)
                  {
                     graf_mouse (ARROW, NULL);
                     if (form_alert
#ifdef GERMAN
        (2, "[2][Ornament-Algorithmus|abbrechen?][Ja| Weiter ]") == 1)
#else
        (2, "[2][|Interrupt?][Yes|Continue]") == 1)
#endif
                        fertig = TRUE;
                     graf_mouse(HOURGLASS, NULL);
                  }
               }
            }
         }
         /* Pseudo-Register, um die Score zu sortieren */
         /* Wieso wurde funktionierte es, wenn sie unsortiert war??? */
         pseudo.time    = 1;	/* Unused */
         pseudo.noe_beg = pseudo.noe_pos = score.noe_beg;
         sort_reg(&pseudo);
         /* Falls sich das erste ge\"andert hat */
         GLOB score.noe_beg = GLOB score.noe_pos = pseudo.noe_beg;
         break;
   }
   /*
   ** ggf. Bitfeld wieder freigeben
   */
   switch (modus)
   {
      case OSCHNITT:
      case ALTERO:
      case ALTERU:
      case ALTERL:
      case ALTERR: free(bitfeld);
                      break;

      case OVEREIN: /* nichts zu tun */ break;
   }


   /*
   ** Pfeil zeigen
   */
   graf_mouse(ARROW, NULL);

   return 1;
}


/* ----------------------------------------------------------------------- */

