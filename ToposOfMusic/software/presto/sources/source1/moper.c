/*
 * moper.c: Operationen in der lokalen Score
 *
 * $Log:	moper.c,v $
 * Revision 14.11  92/06/09  03:22:16  marcel
 * First revision with RCS IDs
 * 
 */

#ifndef	NORCSID
static char rcsid[] = "$Header: /home/marcel/Atari/Presto/RCS/moper.c,v 14.11 92/06/09 03:22:16 marcel Exp $";
#endif

#include "system.h"

#include "mdz71.h"
#include "musik.h"
#include "presto.h"

#include "portab.h"
#include "ftools.h"
#include <stdlib.h>
#include <aes.h>
#include <vdi.h>
#include <tos.h>

#include "timemap.h"
#include "update.h"
#include "global.h"
#include "proto.h"

#define VZ(x) (x & 0x8000)

/* ----------------------------------------------------------------------- */
/* sort_reg()                                                              */
/* ----------------------------------------------------------------------- */

void sort_reg(reg)
REG *reg;
{
   NOTE_EVENT *noe_mrk, *noe_bak, *noe_pos;
   unsigned Aint lasttime;
   Aint gefunden;

   /*
   ** Die Ton-Ereignisse des Registers "reg" werden
   ** nach ihrer Einsatzzeit aufsteigend sortiert.
   */

   noe_pos  = reg->noe_beg;
   lasttime = 0;

   while (noe_pos != NULL)
      {
      if (noe_pos->time >= lasttime)
         {
         /*
         ** Sortierung ist o.k. --> weiter zum naechsten.
         */

         lasttime = noe_pos->time;
         noe_pos  = noe_pos->next;
         }

      else /* noe_pos->time < lasttime */
         {
         /*
         ** Sortierung ist falsch --> dieses Ereignis muss
         ** naeher an den Anfang der Kette gesetzt werden.
         */

         /*
         ** die alte Position in der Kette aufgeben
         */

         noe_mrk = noe_pos;
         noe_pos = noe_pos->next;

         noe_mrk->prev->next = noe_mrk->next;

         if (noe_mrk->next != NULL)
            noe_mrk->next->prev = noe_mrk->prev;

         /*
         ** nach der neuen Position in der Kette suchen
         */

         noe_bak  = noe_mrk->prev;
         gefunden = FALSE;

         while (noe_bak != NULL)
         {
            if (noe_bak->time <= noe_mrk->time)
            {
               gefunden = TRUE;
               break;
            }
            else
               noe_bak = noe_bak->prev;
         }

         if (!gefunden)
            {
            /*
            ** falsch stehendes event an den Anfang der Kette setzen
            */

            noe_mrk->next      = reg->noe_beg;
            reg->noe_beg->prev = noe_mrk;
            noe_mrk->prev      = NULL;
            reg->noe_beg       = noe_mrk;
            }
         else
            {
            /*
            ** falsch stehendes event hinter noe_bak einfuegen
            */

            noe_mrk->next = noe_bak->next;
            noe_mrk->prev = noe_bak;

            noe_bak->next       = noe_mrk;
            noe_mrk->next->prev = noe_mrk;
            }
         }
      }
   }



/* ----------------------------------------------------------------------- */
/* inside()                                                                */
/* ----------------------------------------------------------------------- */

Aint inside(Aint x, Aint y, POLYGON p[], Aint anz)
{
   Aint i, max, innen, fertig;
   Aint delta_y;
   Aint dest_x1, dest_x2;
   Aint dest_y1, dest_y2;
   Aint val;
   Aint nb_delta_y;

   /*
   ** Test, ob die Koordinaten ("x", "y") innerhalb des Polygonzuges "p[]", 
   ** bestehend aus "anz" Segmenten, liegen.
   */

   max = anz-1;

   /*
   ** Test, ob Polygon geschlossen ist
   */
   check0(p[0].x != p[max].x || p[0].y != p[max].y,
     "(inside) Polygon ist nicht geschlossen!");

   /*
   ** Schleife ueber alle Segmente:
   ** Summiere die Anzahl der Schnittpunkte zwischen Segment und
   ** Scann-Linie, gegeben durch die Endpunkte (0, y) und (x, y).
   */
   innen  = 0;
   fertig = 0;
   i      = 0;

   while (!fertig && i < max)
      {
      /*
      ** Test, ob Segment horizontal (wenn ja: gesondert betrachten)
      */

      if ((delta_y = p[i+1].y - p[i].y) != 0)
         {
         /*
         ** Test, ob die y-Koordinaten des Segments einen Schnittpunkt
         ** moeglich machen
         */
         dest_y1 = (y - p[i  ].y);
         dest_y2 = (y - p[i+1].y);
         dest_x1 = (x - p[i  ].x);
         dest_x2 = (x - p[i+1].x);


         if ((VZ(dest_y1) != VZ(dest_y2)) &&
              (dest_y1 != 0) && (dest_y2 != 0) )
            {
            /*
            ** Fallunterscheidung je nach x-Koordinaten
            */

            if (dest_x2 >=0)
               {
               if (dest_x1 > 0)
                  {
                  /*
                  ** Segment liegt vollstaendig "links" von (x, y)
                  */
                  innen++;
                  }
               else  /*  p[i].x  >=  x  >= p[i+1].x  */
                  {
                  /*
                  ** Segment kreuzt irgendwo x-Koordinate von (x, y)
                  */
                  val = (dest_y1 * (p[i+1].x-p[i].x) - dest_x1 * delta_y);

                  if (val == 0)
                     {
                     /*
                     ** (x, y) liegt genau auf dem Segment
                     */
                     innen  = 1;
                     fertig = 1;
                     }
                  else
                     {
                     /*
                     ** Scann-Linie von (x, y) schneidet Segment
                     */
                     if ( ((dest_y1 >  0) && (val < 0)) ||
                          ((dest_y1 <  0) && (val > 0)) )
                        innen++;
                     }
                  }
               }
            else /* x < p[i+1].x */
               {
               if ((dest_x1 = (x - p[i].x)) >= 0) /* p[i+1].x > x >= p[i].x */
                  {
                  /*
                  ** Segment kreuzt irgendwo x-Koordinate von (x, y)
                  */

                  val = (dest_y1 * (p[i+1].x-p[i].x) - dest_x1 * delta_y);

                  if (val == 0)
                     {
                     /*
                     ** (x, y) liegt genau auf dem Segment
                     */
                     innen  = 1;
                     fertig = 1;
                     }
                  else
                     {
                     /*
                     ** Scann-Linie von (x, y) schneidet Segment
                     */
                     if ( ((dest_y1 >  0) && (val < 0)) ||
                          ((dest_y1 <  0) && (val > 0)) ||
                           (dest_y1 == 0) )
                        innen++;
                     }
                  }

                  /*
                  ** else: Segment vollstaendig rechts von (x, y)
                  ** also kein Schnittpunkt moeglich
                  */
               }
            }


         /*
         ** Test, ob die Scann-Linie den Start- bzw. Endpunkt des eben
         ** behandelten Segments schneidet
         */

         if (dest_y1 == 0)
            {
            if (dest_x1 == 0)
               {
               /*
               ** Punkt (x, y) liegt genau auf Segment-Startpunkt
               */
               fertig = 1;
               innen  = 1;
               }
            else
               {
               if (dest_x1 > 0)
                  {
                  /*
                  ** Beachte Orientierung des Vorgaenger-Segments
                  */
                  nb_delta_y = (i > 0) ? (p[  i].y - p[  i-1].y) :
                                         (p[max].y - p[max-1].y) ;


                  if ((nb_delta_y == 0) || ((VZ(delta_y)) == (VZ(nb_delta_y))))
                     innen++;
                  }
               }
            }

         else
            {
            if (dest_y2 == 0)
               {
               if (dest_x2 == 0)
                  {
                  /*
                  ** Punkt (x, y) liegt genau auf Segment-Endpunkt
                  */
                  fertig = 1;
                  innen  = 1;
                  }
               else
                  if (dest_x2 > 0)
                  {
                     /*
                     ** Beachte Orientierung des Nachfolger-Segments
                     */
                     nb_delta_y = (i < max-1) ? (p[i+2].y - p[i+1].y) :
                                                (p[  1].y - p[  0].y) ;

                     if (nb_delta_y == 0)
                        innen++;
                  }
               }
            }
         }
         else /* horizontale Linie */
           if (p[i].y == y)
           {
             if (p[i].x < p[i+1].x) /* -> oder <- ? */
             {
               if (p[i].x <= x && x <= p[i+1].x) /* Auf der Linie? */
               {
                 innen = 1;
                 fertig = 1;
               }
             }
             else
               if (p[i+1].x <= x && x <= p[i].x)
               {
                 innen = 1;
                 fertig = 1;
               }
           }
      i++;
      }

   /*
   ** Ist die Anzahl der Schnittpunkte "innen" ungerade, 
   ** so liegt der Punkt ("x", "y") innerhalb von "p[]".
   */

   return innen & 0x01;
}


/* ----------------------------------------------------------------------- */
/* mod_71()  Berechnet modulo zwischen 1 und 71                            */
/* ----------------------------------------------------------------------- */

Aint mod_71(Aint val)
{
   Aint erg;

   erg = ((val - 1) % 71) + 1;

   return ((erg < 1) ? erg + 71 : erg);
}

/* ----------------------------------------------------------------------- */
/* transform()                                                             */
/* ----------------------------------------------------------------------- */

void transform(punkt)
VEKTOR *punkt;
{
   Aint  x_t, y_t;

   /*
   printf("\n(transform) vorher (%d, %d)\n", punkt->t0, punkt->t1);
   */

   x_t = mod_71(punkt->t0 + 35);             /* 35 ist -36 mod 71 */
   y_t = mod_71(punkt->t1 + 35);

   punkt->t0 = mod_71(GLOB vektor.t0 + 36 + x_t * GLOB matrix.a + y_t * GLOB matrix.c);
   punkt->t1 = mod_71(GLOB vektor.t1 + 36 + x_t * GLOB matrix.b + y_t * GLOB matrix.d);

   /*
   printf("(transform) GLOB vektor (%d, %d) GLOB matrix (%d, %d, %d, %d)\n", 
      GLOB vektor.t0, GLOB vektor.t1, GLOB matrix.a, GLOB matrix.b, GLOB matrix.c, GLOB matrix.d);
   printf("(transform) nachher (%d, %d)\n", punkt->t0, punkt->t1);
   getchar();
   */
   }


/* ----------------------------------------------------------------------- */
/* Aint set_matrix()                                                        */
/* ----------------------------------------------------------------------- */

Aint set_matrix(Aint flag, Aint invert, Aint t0, Aint t1, Aint art, long nr)
{
   MATRIX stre_matrix;
   const MATRIX *standard;

   /*
   printf("\n(set_matrix) %d, %d, %d, %d, %d, %d\n", flag, invert, t0, t1, art, nr);
   getchar();
   */

   /*
   ** Bilde aus Arbeitsvorschrift "flag" und "invert", der Standardmatrix
   ** Nummer "nr" aus der Matrixliste "art" und dem Translationsvektor
   ** "(t0, t1)" die globale TransformationsGLOB matrix, bestehend aus "GLOB matrix"
   ** und "GLOB vektor".
   */

   stre_matrix.a = 1;
   stre_matrix.b = 0;
   stre_matrix.c = 0;
   stre_matrix.d = 1;

   /*
   ** Bestimme die Standard-Matrix je nach Art der Transformation
   */
   switch (art)
      {
      case NON_STANDARD:
         /*
         ** vom Benutzer durch drei Punkte definierte Non-Standard-Trafo.
         **
         ** Beachte: In diesem Fall ist "nr" kein Index fuer eine
         **          Standard-Matrix, sondern ein Pointer auf "MATRIX"!
         */
         check((MATRIX *)nr == NULL,
           "(set_matrix) nr falsch:%ld", nr);
         standard = (MATRIX *)nr;
         break;

      case TSPIEGEL:
         /*
         ** Spiegelung (horizontal, vertikal, diagonal, gegendiagonal)
         */
         check(nr < 1 || nr > 4,
           "(set_matrix) nr falsch:%ld", nr);
         standard = &(spie_matrix[nr-1]);
         break;

      case TDREHUNG:
         /*
         ** Drehung um Vielfache von 15 Grad
         */
         check(nr < 0 || nr > 23,
           "(set_matrix) nr falsch:%ld", nr);
         standard = &(dreh_matrix[nr]);
         break;

      case TSCHER:
        /*
        ** vier verschiedene Scherungs-Matrizen
        */
        check(nr < 1 || nr > 4,
          "(set_matrix) nr falsch:%ld", nr);
        standard = &sche_matrix[nr-1];
        break;

      case STRECK_X:
         /*
         ** Streckung in X-Richtung
         */
         check(nr < 2 || nr > 35,
           "(set_matrix) nr falsch:%ld", nr);
         stre_matrix.a = (Aint) nr;
         standard      = &stre_matrix;
         break;

      case STRECK_Y:
         /*
         ** Streckung in Y-Richtung
         */
         check(nr < 2 || nr > 35,
           "(set_matrix) nr falsch: %ld", nr);
         stre_matrix.d = (Aint) nr;
         standard      = &stre_matrix;
         break;

      default:
         check(TRUE, "(set_matrix) art falsch: %d", art);
      }

   switch (flag)
      {
      case  1: /* Fall C.1 : Nicht-Standard-Transformation */
               GLOB matrix.a    = standard->a;
               GLOB matrix.b    = standard->b;
               GLOB matrix.c    = standard->c;
               GLOB matrix.d    = standard->d;
               GLOB vektor.t0   = mod_71(t0 + 35);
               GLOB vektor.t1   = mod_71(t1 + 35);
               break;

      case  2: /* Fall C.2 : erst (t0, t1), dann Standardtrafo */
               GLOB matrix.a    = standard->a;
               GLOB matrix.b    = standard->b;
               GLOB matrix.c    = standard->c;
               GLOB matrix.d    = standard->d;
               GLOB vektor.t0   = mod_71(t0 + 35);
               GLOB vektor.t1   = mod_71(t1 + 35);
               break;

      case  3: /* Fall C.3 : erst Standardtrafo, dann (t0, t1) */
               GLOB matrix.a    = standard->a;
               GLOB matrix.b    = standard->b;
               GLOB matrix.c    = standard->c;
               GLOB matrix.d    = standard->d;
               GLOB vektor.t0   =
                  mod_71(t0 + 35 + GLOB matrix.a *(36-t0) + GLOB matrix.c *(36-t1));
               GLOB vektor.t1   =
                  mod_71(t1 + 35 + GLOB matrix.b *(36-t0) + GLOB matrix.d *(36-t1));
               break;
#if 0
      case  4: /* Fall C.4 : move oder copy (noch nicht fertig!) */
               GLOB matrix.a    = standard->a;
               GLOB matrix.b    = standard->b;
               GLOB matrix.c    = standard->c;
               GLOB matrix.d    = standard->d;
               GLOB vektor.t0   = mod_71(t0 + 35);
               GLOB vektor.t1   = mod_71(t1 + 35);
               break;
#endif
      default: check(TRUE,
                 "(set_matrix) flag falsch:%d", flag);
      }


   /*
   ** ggf. Matrix invertieren
   */
   if (invert && (flag == 1 || flag == 2 || flag == 3))
     if (!invmat(&vektor, &matrix))
     {
       graf_mouse(ARROW, NULL);
       v_show_c(GLOB vdi_hand, 0);
#ifdef GERMAN
       form_alert(1, "[1][Diese Matrix ist|nicht invertierbar][ OK ]");
#else
       form_alert(1, "[1][|This matrix has |no inverse!][    OK    ]");
#endif
       v_hide_c(GLOB vdi_hand);
       return 1;
     }

   /*
   ** Translationsanteil im Intervall [-35..35] anzeigen
   */
   if (GLOB vektor.t0 > 35)
      GLOB vektor.t0 -= 71;
   else
      if (GLOB vektor.t0 < -35)
         GLOB vektor.t0 += 71;

   if (GLOB vektor.t1 > 35)
      GLOB vektor.t1 -= 71;
   else
      if (GLOB vektor.t1 < -35)
         GLOB vektor.t1 += 71;

   /* Vom Intervall [1..71] nach [0..70] bringen (Wunsch Mazzola) */
   if (GLOB matrix.a == 71)
     GLOB matrix.a = 0;
   if (GLOB matrix.b == 71)
     GLOB matrix.b = 0;
   if (GLOB matrix.c == 71)
     GLOB matrix.c = 0;
   if (GLOB matrix.d == 71)
     GLOB matrix.d = 0;

   /*
   ** Angezeigte Werte updaten
   */
   update_matrix(TMATRIX);

   GLOB trafos[0].m = GLOB matrix;
   GLOB trafos[0].v = GLOB vektor;

   return 1;
}


void o_getpunkt(Aint achsenx, Aint achseny, NOTE_EVENT *noe_pos, VEKTOR *p)
{
  switch (achsenx)
  {
  case EINSATZZEIT:	p->t0 = noe_pos->time; break;
  case TONHOEHE:	p->t0 = noe_pos->hoehe; break;
  case DAUER:		p->t0 = noe_pos->dauer; break;
  case LAUTSTAERKE:	p->t0 = noe_pos->laut; break;
  default:		check_(TRUE, "(o_getpunkt) achsenx falsch:%d", achsenx);
  }
  switch (achseny)
  {
  case EINSATZZEIT:	p->t1 = noe_pos->time; break;
  case TONHOEHE:	p->t1 = noe_pos->hoehe; break;
  case DAUER:		p->t1 = noe_pos->dauer; break;
  case LAUTSTAERKE:	p->t1 = noe_pos->laut; break;
  default:		check_(TRUE, "(o_getpunkt) achseny falsch:%d", achseny);
  }
}

void o_putpunkt(Aint achsenx, Aint achseny, NOTE_EVENT *noe_pos, VEKTOR *p)
{
  switch (achsenx)
  {
  case EINSATZZEIT:	noe_pos->time	= p->t0; break;
  case TONHOEHE:	noe_pos->hoehe	= p->t0; break;
  case DAUER:		noe_pos->dauer	= p->t0; break;
  case LAUTSTAERKE:	noe_pos->laut	= p->t0; break;
  default:		check_(TRUE, "(o_putpunkt) achsenx falsch:%d", achsenx);
  }
  switch (achseny)
  {
  case EINSATZZEIT:	noe_pos->time	= p->t1; break;
  case TONHOEHE:	noe_pos->hoehe	= p->t1; break;
  case DAUER:		noe_pos->dauer	= p->t1; break;
  case LAUTSTAERKE:	noe_pos->laut	= p->t1; break;
  default:		check_(TRUE, "(o_putpunkt) achseny falsch:%d", achseny);
  }
}

/* ----------------------------------------------------------------------- */
/* o_trans()                                                               */
/* ----------------------------------------------------------------------- */

Aint o_trans(Aint achsenx, Aint achseny, Aint anz, POLYGON polygon[],
	     Aint reverse)
{
   Aint drinnen;
   VEKTOR punkt;
   NOTE_EVENT *noe_pos = GLOB oper.noe_beg;
   char *ena = GLOB score.enabled;

   /*
   ** Biene zeigen
   */
   graf_mouse(HOURGLASS, NULL);

   /*
   ** Schleife ueber alle Ton-Ereignisse des Operating-Scores
   */
   while (noe_pos != NULL)
      {
      /*
      ** Test, ob das aktuelle Ereignis angesprochen ist
      */
      if (ena[noe_pos->sound - 1]) /* Nur, falls Sound aktiv */
         {
         o_getpunkt(achsenx, achseny, noe_pos, &punkt);
   
         /*
         ** Test, ob der Punkt (x, y) innerhalb des Polygons liegt
         */
         drinnen = inside(punkt.t0, punkt.t1, polygon, anz);
   
         if (drinnen != reverse)
            {
            /*
            ** Transformation ausfuehren
            */
            transform(&punkt);
            o_putpunkt(achsenx, achseny, noe_pos, &punkt);
            }
         }
      noe_pos = noe_pos->next;
      }


   /*
   ** Nach der Transformation muss die Sortierung nach Einsatzzeiten
   ** wiederholt werden.
   */
   sort_reg(&GLOB oper);

   /*
   ** Pfeil zeigen
   */
   graf_mouse(ARROW, NULL);

   return 1;
}


/* ----------------------------------------------------------------------- */
/* o_play()                                                                */
/* ----------------------------------------------------------------------- */

Aint o_play(Aint achsenx, Aint achseny, Aint anz, POLYGON polygon[],
	    Aint reverse)
{
  REG oldoper;
  NOTE_EVENT *noe_pos, *noe_new;
  VEKTOR p;
  Aint offset=0; /* Just to make the compiler happy */

  graf_mouse(HOURGLASS, NULL);
  /*
  ** Zwischenspeichern
  */
  oldoper = GLOB oper;
  
  /*
  ** Kopieren
  */
  GLOB oper.noe_beg = GLOB oper.noe_pos = NULL;
  noe_pos = oldoper.noe_beg;
  while (noe_pos != NULL)
  {
    o_getpunkt(achsenx, achseny, noe_pos, &p);
    if (GLOB score.enabled[noe_pos->sound - 1]
        && inside(p.t0, p.t1, polygon, anz) != reverse)
    {
      noe_new = (NOTE_EVENT *)malloc(sizeof(NOTE_EVENT));
      if (noe_new == NULL)
      {
        nomem();
        break;
      }
      *noe_new = *noe_pos; /* Note kopieren */
      noe_new->prev = GLOB oper.noe_pos; /* und einh\"angen */
      noe_new->next = NULL;
      if (GLOB oper.noe_beg == NULL)
      {
        GLOB oper.noe_beg = noe_new;
        offset = noe_pos->time - 1; /* Set on the first note */
      }
      else
        GLOB oper.noe_pos->next = noe_new;
      noe_new->time -= offset; /* Zeit anpassen */
      GLOB oper.noe_pos = noe_new;
    }
    noe_pos = noe_pos->next;
  }
  
  /*
  ** Spielen...
  */
  b_play(BOPER, score_time(), 0, 1, 0);

  /*
  ** Freigeben und Opscore wieder aktivieren
  */
  noe_pos = GLOB oper.noe_beg;
  while (noe_pos != NULL)
  {
    GLOB oper.noe_pos = noe_pos;
    noe_pos = noe_pos->next;
    free(GLOB oper.noe_pos);
  }
  GLOB oper = oldoper;

  graf_mouse(ARROW, NULL);
  return 1;
}


/* ----------------------------------------------------------------------- */
/* o_faerb()                                                               */
/* ----------------------------------------------------------------------- */

Aint o_faerb(Aint achsenx, Aint achseny, Aint anz, POLYGON polygon[],
	     Aint reverse, Aint womit, Aint wert)
{
   NOTE_EVENT *noe_pre;
   NOTE_EVENT *noe_pos = GLOB oper.noe_beg;
   char       *ena = GLOB score.enabled;
   Aint        drinnen, geloescht;
   VEKTOR     p;

   graf_mouse(HOURGLASS, NULL);

   /*
   ** Test Parameter "womit" und "wert", falls ben\"otigt:
   */
   switch (womit)
      {
      case EINSATZZEIT:
      case TONHOEHE:
      case DAUER:
      case LAUTSTAERKE:
         check(wert < 1 || wert > 71,
           "(o_faerb) wert falsch: %d", wert);
         break;
      case FAERB_SOUND:
         check(wert < 1 || wert > 16,
           "(o_faerb) wert falsch: %d", wert);
         break;
      case FAERB_LOESCHEN:
         /* Wert ist hier egal */
         break;
      default:
         check(TRUE, "(o_faerb) womit falsch:%d", womit);
      }

   /*
   ** Schleife ueber alle Ton-Ereignisse des Operating-Scores
   */
   while (noe_pos != NULL)
      {
      geloescht = 0;
      if (ena[noe_pos->sound - 1])
         {
         /*
         ** Test, ob das aktuelle Ereignis angesprochen ist
         */
         o_getpunkt(achsenx, achseny, noe_pos, &p);
   
         drinnen = inside(p.t0, p.t1, polygon, anz);
         if (drinnen != reverse)
            {
            /*
            ** Einfaerbung ausfuehren
            */
            switch (womit)
               {
               case EINSATZZEIT: noe_pos->time  = wert; break;
               case TONHOEHE:	 noe_pos->hoehe = wert; break;
               case DAUER:	 noe_pos->dauer = wert; break;
               case LAUTSTAERKE: noe_pos->laut  = wert; break;
               case FAERB_SOUND: noe_pos->sound = wert; break;
   
               case FAERB_LOESCHEN:
                  /*
                  ** hier wird das aktuelle Ereignis aus der Kette entfernt
                  */
                  noe_pre = noe_pos;
   
                  if (noe_pos->prev != NULL)
                     noe_pos->prev->next = noe_pos->next;
                  else
                     {
                     /*
                     ** wenn kein Vorgaenger existiert, dann ist dies der
                     ** Anfang der Kette, also Start-Pointer versetzen
                     */
                     GLOB oper.noe_beg = noe_pos->next;
                     }
   
                  if (noe_pos->next != NULL)
                     noe_pos->next->prev = noe_pos->prev;
   
                  noe_pos = noe_pos->next;
                  free(noe_pre);
                  geloescht = 1;
                  break;
               }
            }
         }
      if (!geloescht)
         noe_pos = noe_pos->next;
      }

   /* Falls EZ geaendert wurde (und auch sonst nicht uebel... :-) */
   sort_reg(&GLOB oper);

   graf_mouse(ARROW, NULL);
   return 1;
   }


/* ----------------------------------------------------------------------- */
/* o_edit()                                                                */
/* ----------------------------------------------------------------------- */

Aint o_edit(Aint achsenx, Aint achseny, Aint x, Aint y, Aint sound,
	    Aint setzen)
{
   NOTE_EVENT *noe_neu, *noe_pre, *noe_pos;
   char *ena = GLOB score.enabled;
   Aint gefunden;
   Aint ausgefuehrt = 0;
   VEKTOR p, pnote;

   /*
   ** Test Eingabeparameter
   */
   check3(x < 1 || x > 71 || y < 1 || y > 71 || sound < 1 || sound > 16,
     "(o_edit) x=%d, y=%d oder sound=%d falsch", x, y, sound);

   p.t0 = x;
   p.t1 = y;

   /*
   ** Platz fuer neues Ereignis (wird auch bei !setzen benoetigt)
   */

   if ((noe_neu = (NOTE_EVENT *)malloc(sizeof(NOTE_EVENT))) == NULL)
      {
      nomem();
      return 0;
      }

   if (setzen)
      {
      /*
      ** neues Ton-Ereignis einfuegen
      */

      /*
      ** zuerst default-Werte eintragen
      */
      noe_neu->time  = GLOB ton_default.time;
      noe_neu->dauer = GLOB ton_default.dauer;
      noe_neu->hoehe = GLOB ton_default.hoehe;
      noe_neu->laut  = GLOB ton_default.laut;

      noe_neu->sound = sound;
      noe_neu->flag  = 0;

      noe_neu->next  = NULL;
      noe_neu->prev  = NULL;

      /*
      ** jetzt aktuelle Parameter x und y je nach Achsen-Bedeutung eintragen
      */
      o_putpunkt(achsenx, achseny, noe_neu, &p);

      /*
      ** Test, ob schon ein Ereignis existiert, dass bezueglich "achsen"
      ** identisch ist
      */
      gefunden = 0;
      noe_pos = GLOB oper.noe_beg;

      while (!gefunden && noe_pos != NULL)
         {
         if (ena[noe_pos->sound - 1])
            {
            o_getpunkt(achsenx, achseny, noe_pos, &pnote);
            gefunden = (p.t0 == pnote.t0 && p.t1 == pnote.t1);
            }
         noe_pos = noe_pos->next;
         }

      if (gefunden)
         {
         /*
         ** Speicher fuer noe_neu wieder freigeben
         */
         free(noe_neu);

         ausgefuehrt = 0;
         }

      else /* !gefunden ==> "es gib also kein identisches" */
         {
         /*
         ** jetzt nach zeitlich richtiger Stelle zum Einfuegen suchen
         */

         gefunden = FALSE;
         noe_pos  = GLOB oper.noe_beg;
         noe_pre  = NULL;

         /*
         ** Note spielen
         */
         o_oneplay(noe_neu);

         while (noe_pos != NULL)
         {
            if (noe_pos->time >= noe_neu->time)
            {
               gefunden = TRUE;
               break;
            }
            else
            {
               noe_pre = noe_pos;
               noe_pos = noe_pos->next;
            }
         }

         if (!gefunden) /* ==> "hinten anhaengen" */
            {
            noe_neu->prev = noe_pre;

            if (noe_pre == NULL) GLOB oper.noe_beg  = noe_neu;
            else                 noe_pre->next = noe_neu;

            ausgefuehrt = noe_neu->dauer;
            }

         else /* gefunden ==> "einfuegen" */
            {
            /*
            ** zwischen "noe_pre" und "noe_pos" einfuegen
            */
            noe_pos->prev = noe_neu;
            noe_neu->next = noe_pos;
            noe_neu->prev = noe_pre;

            if (noe_pre == NULL)
              GLOB oper.noe_beg  = noe_neu;
            else
              noe_pre->next = noe_neu;

            ausgefuehrt = noe_neu->dauer;
            }
         }
      }

   else /* !setzen */
      {
      /*
      ** alle Ton-Ereignisse mit entsprechender Eigenschaft loeschen
      */

      /*
      ** zuerst wildcard-Werte eintragen
      */
      noe_neu->time  = 0;
      noe_neu->dauer = 0;
      noe_neu->hoehe = 0;
      noe_neu->laut  = 0;
      noe_neu->sound = 0;
      noe_neu->flag  = 0;
      /*
      ** Beim Loeschen wird auf den aktuellen Sound keine
      ** Ruecksicht genommen
      */

      /*
      ** jetzt aktuelle Parameter x und y je nach Achsen-Bedeutung eintragen
      */
      o_putpunkt(achsenx, achseny, noe_neu, &p);

      /*
      ** Suche nach den zu loeschenden Ereignissen
      */

      gefunden = FALSE;
      noe_pos = GLOB oper.noe_beg;

      while (noe_pos != NULL)
         {
         if (noe_neu->time != 0 && noe_pos->time > noe_neu->time)
            {
            gefunden = TRUE;
            break;
            }
         else
            {
            /*
            ** Test, ob die Parameterwerte x und y mit denen von
            ** "noe_pos" uebereinstimmen (also alle Paramerter, 
            ** die != 0 sind vergleichen).
            */

            if (ena[noe_pos->sound - 1]
              && (!noe_neu->time  || noe_neu->time  == noe_pos->time )
              && (!noe_neu->dauer || noe_neu->dauer == noe_pos->dauer)
              && (!noe_neu->hoehe || noe_neu->hoehe == noe_pos->hoehe)
              && (!noe_neu->laut  || noe_neu->laut  == noe_pos->laut )
              && (!noe_neu->sound || noe_neu->sound == noe_pos->sound)
              )
               {
               /*
               ** Ereignis ausketten und Speicher freigeben
               */
               if (ausgefuehrt < noe_pos->dauer)
                 ausgefuehrt = noe_pos->dauer;
               del_noe (&GLOB oper.noe_beg, noe_pos);
               }

            noe_pos = noe_pos->next;
            }
         }

      /*
      ** Speicher fuer noe_neu wieder freigeben
      */
      free(noe_neu);
      }
   return ausgefuehrt;
}


/* ----------------------------------------------------------------------- */
/* o_test()                                                                */
/* ----------------------------------------------------------------------- */

Aint o_test(Aint achsenx, Aint achseny, Aint x, Aint y)
{
  NOTE_EVENT noe_tst, *noe_pos;
  char *ena = GLOB score.enabled;
  Aint gefunden;
  VEKTOR p;

  graf_mouse(HOURGLASS, NULL);

  p.t0 = x;
  p.t1 = y;
  /*
  ** Test Eingabeparameter
  */
  check2(x < 1 || x > 71 || y < 1 || y > 71,
    "(o_test) x=%d oder y=%d falsch", x, y);

  /*
  ** zuerst wildcard-Werte eintragen
  */
  noe_tst.time  = 0;
  noe_tst.dauer = 0;
  noe_tst.hoehe = 0;
  noe_tst.laut  = 0;
  noe_tst.sound = 0;
  noe_tst.flag  = 0;

  /*
  ** jetzt aktuelle Parameter x und y je nach Achsen-Bedeutung eintragen
  */
  o_putpunkt(achsenx, achseny, &noe_tst, &p);

  /*
  ** Suche passende Ereignisse
  */
  gefunden = FALSE;
  noe_pos = GLOB oper.noe_beg;

  while (noe_pos != NULL)
  {
    if (noe_tst.time && noe_pos->time > noe_tst.time)
      break;
    else
    {
      /*
      ** Test, ob die Parameterwerte x und y mit denen von
      ** "noe_pos" uebereinstimmen (also alle Paramerter, 
      ** die != 0 sind vergleichen).
      */
      if (ena[noe_pos->sound - 1]
          && (!noe_tst.time  || noe_tst.time  == noe_pos->time )
          && (!noe_tst.dauer || noe_tst.dauer == noe_pos->dauer)
          && (!noe_tst.hoehe || noe_tst.hoehe == noe_pos->hoehe)
          && (!noe_tst.laut  || noe_tst.laut  == noe_pos->laut )
          && (!noe_tst.sound || noe_tst.sound == noe_pos->sound))
      {
        gefunden = TRUE;
        break;
      }
      noe_pos = noe_pos->next;
    }
  }
  graf_mouse(ARROW, NULL);

  return gefunden;
}


/* ----------------------------------------------------------------------- */
/* o_move()                                                                */
/* ----------------------------------------------------------------------- */

Aint o_move(Aint achsenx, Aint achseny, Aint anz, POLYGON polygon[],
	    Aint reverse, Aint dx, Aint dy)
{
   Aint drinnen, x, y;
   char *ena = GLOB score.enabled;
   bool draw = FALSE;
   Aint maxlen = 0;
   NOTE_EVENT *noe_pos = GLOB oper.noe_beg;
   VEKTOR p;

   /*
   ** Biene zeigen
   */
   graf_mouse (HOURGLASS, NULL);

   /* Parameter packing (eigentlich ein Wuerg...) */
   if (anz < 0)
   {
     draw = TRUE;
     anz = 2;
   }

   /*
   ** Schleife ueber alle Ton-Ereignisse des Operating-Scores
   */
   while (noe_pos != NULL)
   {
      /*
      ** Test, ob das aktuelle Ereignis angesprochen ist
      */
      if (ena[noe_pos->sound - 1])
      {
         o_getpunkt(achsenx, achseny, noe_pos, &p);
   
         /*
         ** Test, ob der Punkt (xi, yi) innerhalb des Polygons liegt
         */
         drinnen = inside(p.t0, p.t1, polygon, anz);
   
         if (drinnen != reverse)
         {
            /*
            ** Translation ausfuehren
            */
            p.t0 = mod_71(p.t0 + dx);
            p.t1 = mod_71(p.t1 + dy);
            o_putpunkt(achsenx, achseny, noe_pos, &p);
            if (maxlen < noe_pos->dauer)
              maxlen = noe_pos->dauer;
         }
      }
      noe_pos = noe_pos->next;
   }

   if (draw)
   {
     noe_pos = GLOB oper.noe_beg;
     polygon[1].x = mod_71(polygon[0].x + dx);
     polygon[1].y = mod_71(polygon[0].y + dy);

     /* Alte l\"oschen */
     x = 5 * polygon[0].x + O_XMIN - 1;
     y = O_YMAX - 5 * polygon[0].y + 1;
     o_pixel(x, y, 0, 0);
     o_pianola(polygon[0].x, polygon[0].y, maxlen, 0);

     while (noe_pos != NULL)
     {
       if (ena[noe_pos->sound - 1])
       {
         o_getpunkt(achsenx, achseny, noe_pos, &p);
         
         if (p.t0 == polygon[1].x && p.t1 == polygon[1].y)
         {
            x = 5 * p.t0 + O_XMIN - 1;
            y = O_YMAX - 5 * p.t1 + 1;
            o_pixel(x, y, noe_pos->sound, 1);
            o_pianola(p.t0, p.t1, noe_pos->dauer, 1);
         }
       }
       noe_pos = noe_pos->next;
     }
   }

   /*
   ** Nach der Translation muss die Sortierung nach Einsatzzeiten
   ** wiederholt werden.
   */
   sort_reg(&GLOB oper);

   /*
   ** Pfeil zeigen
   */
   graf_mouse(ARROW, NULL);

   return 1;
}


/* ----------------------------------------------------------------------- */
/* o_copy()                                                                */
/* ----------------------------------------------------------------------- */

Aint o_copy(Aint achsenx, Aint achseny, Aint anz, POLYGON polygon[],
	    Aint reverse, Aint x, Aint y)
{
   Aint drinnen;
   char *ena = GLOB score.enabled;
   NOTE_EVENT *noe_neu;
   NOTE_EVENT *noe_pos = GLOB oper.noe_beg;
   VEKTOR p;

   /*
   ** Biene zeigen
   */
   graf_mouse(HOURGLASS, NULL);

   /*
   ** Schleife ueber alle Ton-Ereignisse des Operating-Scores
   */
   while (noe_pos != NULL)
      {
      /*
      ** Test, ob das aktuelle Ereignis angesprochen ist
      */
      if (ena[noe_pos->sound - 1])
         {
         o_getpunkt(achsenx, achseny, noe_pos, &p);
   
         /*
         ** Test, ob der Punkt (xi, yi) innerhalb des Polygons liegt
         */
         drinnen = inside(p.t0, p.t1, polygon, anz);
   
         if (drinnen != reverse)
         {
            /*
            ** Kopie anfertigen
            */
            if ((noe_neu = copy_noe(noe_pos)) == NULL)
            {
               nomem();
               return 0;
            }

            /*
            ** Kopie einketten
            */
            noe_neu->next       = noe_pos->next;
            noe_neu->prev       = noe_pos;
            noe_neu->prev->next = noe_neu;
   
            if (noe_neu->next != NULL)
               noe_neu->next->prev = noe_neu;
   
            noe_pos = noe_neu->next;
   
   
            /*
            ** Translation ausfuehren
            */
            p.t0 = mod_71(p.t0 + x);
            p.t1 = mod_71(p.t1 + y);
            o_putpunkt(achsenx, achseny, noe_neu, &p);
         }
         else
            noe_pos = noe_pos->next;
      }
      else
        noe_pos = noe_pos->next;
   }

   /*
   ** Nach der Translation und Kopie muss die Sortierung nach Einsatzzeiten
   ** wiederholt werden.
   */
   sort_reg(&GLOB oper);

   /*
   ** Pfeil zeigen
   */
   graf_mouse(ARROW, NULL);

   return 1;
}

/* ----------------------------------------------------------------------- */
/* o_scroll()								   */
/* ----------------------------------------------------------------------- */

void o_scroll(Aint amount, Aint dir)
{
  TAKT_EVENT *takt;
  int time;

  switch (amount)
  {
  case -1:	/* ein Viertel */
    takt = get_takt(oper.time);
    amount = takt->aufloesung;
    break;
  case -2:	/* ein Takt */
    takt = get_takt(oper.time);
    amount = takt->aufloesung * takt->zaehler;
    break;
  }
  if (amount <= 0) /* nichts vernuenftiges bis jetzt */
    amount = 1;

  time = score_time();
  /* Zuerst alten Scoreinhalt im F-Register speichern (fuer "UNDO") */
  b_move(BSCORE, BREGF, IDEN, time);
  /* Dann Scoreinhalt mit aktueller lokaler Score ueberschreiben */
  b_move(BOPER, BSCORE, IDEN, time);
  
  time += amount * dir;
  if (time > 11360 - 71)
  {
    time = 11360 - 71;
    Bconout(2, 7);
  }
  if (time < 1)
  {
    time = 1;
    Bconout(2, 7);
  }

  set_slider(time);
  b_move(BSCORE, BOPER, IDEN, time);
  o_update(GLOB achsenx, GLOB achseny);
}
