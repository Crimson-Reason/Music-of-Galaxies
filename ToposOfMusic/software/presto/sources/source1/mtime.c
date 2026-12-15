/*
 * mtime.c: Zeitkonversionen
 *
 * $Log:	mtime.c,v $
 * Revision ??.??  93/01/09  00:00:00  marcel
 * Now all realt infos are absolute (time=1 <-> realt=0)
 * 
 * Revision 14.11  92/06/09  03:22:25  marcel
 * First revision with RCS IDs
 * 
 */

#ifndef	NORCSID
static char rcsid[] = "$Header: /home/marcel/Atari/Presto/RCS/mtime.c,v 14.11 92/06/09 03:22:25 marcel Exp $";
#endif

#include "system.h"

#include "mdz71.h"
#include "midi.h"
#include "musik.h"
#include "presto.h"

#include "portab.h"
#include <aes.h>
#include <stdlib.h>
#include "ftools.h"
#include <math.h>
#include "proto.h"

#include "update.h"
#include "global.h"

/* ----------------------------------------------------------------------- */
/* nomem()                                                                 */
/* ----------------------------------------------------------------------- */

void nomem()
{
  graf_mouse(ARROW, NULL);
#ifdef GERMAN
  form_alert(1, "[1][Kein Platz mehr|im Hauptspeicher][Abbruch]");
#else
  form_alert(1, "[1][|Memory full!][Cancel]");
#endif
}


/* ----------------------------------------------------------------------- */
/* Aint lin2log(Aint bild, double val)                                       */
/* ----------------------------------------------------------------------- */

Aint lin2log(Aint bild, double val)
{
  if (bild == BTIMMAPK)
    return (Aint)(log(val) / M_LN2 * 6.0 - 27.0);
  else /* BTIMMAPG */
    return lin3log(val);
}


Aint lin3log(val)
double val;
{
  return (Aint)(log(val) / M_LN2 * 20.0 - 98.5);
}


/* ----------------------------------------------------------------------- */
/* timer-Funktionen                                                        */
/* ----------------------------------------------------------------------- */

void reset_timer()
{
  /* a sei die Zeitspanne zwischen dem letzten Rechnerreset und dem 
   *   "Play"-Kommando
   * b sei die Zeitspanne, die vergehen wuerde, wenn man ab Einsatzzeit 1
   *   bis zum Anfang des gewuenschten Stueckes spielen wuerde
   * Wenn nun a < b ist, funktioniert das Abspielen nicht. Abhilfe:
   * Alle Realzeiten in "signed long" verwandeln.
   */
  GLOB time_0 = VBCLOCK - GLOB realt_offset;
}

/* ----------------------------------------------------------------------- */

unsigned long get_time()
{
  return VBCLOCK - GLOB time_0;
}

unsigned long vbclock()
{
  return VBCLOCK;
}

/* ----------------------------------------------------------------------- */
/* clear_mt()                                                              */
/* ----------------------------------------------------------------------- */

void clear_mt(unsigned Aint von, unsigned Aint bis)
{
  long l, lbis = bis;
  unsigned long *mt = GLOB miditime;

  for (l = von; l < lbis; mt[l++] = 0);
  if (xscore.sub_beg != NULL)
    mt_clear_subtmap(xscore.sub_beg);
}

/* ----------------------------------------------------------------------- */
/* t_garcol()                                                              */
/* ----------------------------------------------------------------------- */

void t_garcol(void)
{
  /* Es darf nicht mehr gegarcolt werden, da damit Untertempo-
  ** koordinationspunkte verloren gehen wuerden. Es ist auch
  ** nicht mehr noetig, da keine unnoetigen Stuetzpunkte mehr
  ** an jedem Blockanfang oder Playanfang eingefuegt werden.
  */
#if 0
  TIME_EVENT   *tie_pre;

  /*
  ** garbage collector:
  **
  ** alle Tempowechsel-Ereignisse, bei denen kein echter Tempowechsel
  ** stattfindet (da das Tempo dem der Nachbarn entspricht), werden
  ** rausgeschmissen.
  */
  GLOB score.tie_pos = GLOB score.tie_beg;
  while (GLOB score.tie_pos != NULL)
  {
    if ((GLOB score.tie_pos->prev != NULL) &&
        (GLOB score.tie_pos->next != NULL))
    {
      if (   (GLOB score.tie_pos->time  !=     1)
          && (GLOB score.tie_pos->time  != 11360)
          && (GLOB score.tie_pos->tempo == GLOB score.tie_pos->prev->tempo)
          && (GLOB score.tie_pos->tempo == GLOB score.tie_pos->next->tempo))
      {
        /*
        ** dieser time event wird entfernt
        */
        GLOB score.tie_pos->prev->next = GLOB score.tie_pos->next;
        GLOB score.tie_pos->next->prev = GLOB score.tie_pos->prev;
        tie_pre                        = GLOB score.tie_pos;
        GLOB score.tie_pos             = GLOB score.tie_pos->next;
        free(tie_pre);
      }
      else
        GLOB score.tie_pos  = GLOB score.tie_pos->next;
    }
    else
      GLOB score.tie_pos  = GLOB score.tie_pos->next;
  }
#endif
}

/* ----------------------------------------------------------------------- */
/* set_timemap()                                                           */
/* ----------------------------------------------------------------------- */

bool recalc_timemap(bool timemap)
{
  TIME_EVENT *tie_pos;
  double dist, a, b, fa, fb;

  /*
  ** je nach Parameter "timemap" wird die Timemap des Scores bzw.
  ** die Keyboard-Input-Timemap benutzt
  */
  if (timemap)
    tie_pos = GLOB score.tie_beg;
  else
    tie_pos = GLOB key_timemap;

  tie_pos->realt = 0;
  tie_pos = tie_pos->next;

  /*
  ** Schleife ueber alle weiteren time-events
  **
  ** Berechnung der Realzeiten "realt"
  ** fuer jeden time event ab tie_pos
  */

  /*
  ** Es werden die Tempi der timemap genommen
  */
  while (tie_pos != NULL)
  {
    /*
    ** zuerst Parameter Tempo testen
    */
    check0(tie_pos->tempo == 0 || tie_pos->prev->tempo == 0,
      "(set_timemap) falsches tempo: 0");

    a    = (double) tie_pos->prev->time;
    b    = (double) tie_pos->time;
    fa   = (double) tie_pos->prev->tempo;
    fb   = (double) tie_pos->tempo;

    dist = (fa != fb) ? (b - a) * log(fb / fa) / (fb - fa) :
                        (b - a)                /     fa    ;
    /*
    ** "dist" gibt jetzt die reale Dauer eines Score-Zeit-Intervalls
    ** in Minuten an. --> Umrechnung in timer-Intervalle.
    ** 60 * 200 = 12000
    */
    dist *= GLOB scale;

    tie_pos->realt = tie_pos->prev->realt + (unsigned long) (dist + 0.5);
    tie_pos        = tie_pos->next;
  }

  set_nullpunkt(timemap, GLOB time_offset);
  clear_mt(1, 11360);
  return TRUE;
}

bool set_nullpunkt(bool timemap, unsigned Aint time)
{
  Aint i;
  unsigned long realt;
  
  /*
  ** Test Parameter time e [1..11360]
  */
  check(time < 1 || time > 11360,
    "(set_nullpunkt) wrong start time %u", t0);

  /* Minimale Zeit zu diesem Zeitpunkt bestimmen */
  GLOB time_offset  = time;
  GLOB realt_offset = stom_time(time, timemap);
  for (i = 0; i < 16; i++)
  {
    realt = mt_stom_time(time, timemap, i);
    if (realt < GLOB realt_offset)
      GLOB realt_offset = realt;
  }
  return TRUE;
}

bool set_timemap(bool timemap, unsigned Aint time)
{
  recalc_timemap(timemap);
  set_nullpunkt(timemap, time);
  return TRUE;
}

/* ----------------------------------------------------------------------- */
/* t_test ()                                                               */
/* ----------------------------------------------------------------------- */

unsigned Aint t_test(unsigned Aint t_window, unsigned Aint t_offset,
		     TWOPOINTS *env)
{
   unsigned Aint time;
   Aint gefunden;
   double val;

   graf_mouse(HOURGLASS, NULL);

   /*
   ** Test Parameter t_window
   */
   check(t_window < 1 || t_window > 11360 - 568 + 1,
     "(t_test) wrong parameter t_window %u", t_window);

   /*
   ** Test Parameter t_offset
   */
   check(t_offset < 1 || t_offset > 568,
     "(t_test) wrong parameter t_offset %u", t_offset);

   /*
   ** Berechnung der absoluten Zeit
   */
   time = t_window + t_offset - 1;

   /*
   ** Suche Tempowechsel-Ereignis mit der Einsatzzeit "time".
   ** Wenn es exisitiert, dann return dessen tempo, ansonsten return 0.
   ** Ausserdem fuelle den struct "env" mit den entsprechenden
   ** Nachbarereignissen.
   */
   GLOB score.tie_pos = GLOB score.tie_beg;
   gefunden      = 0;

   while ((!gefunden) && (GLOB score.tie_pos != NULL))
      if ((gefunden = (GLOB score.tie_pos->time >= time)) == 0)
         GLOB score.tie_pos = GLOB score.tie_pos->next;

   check0(!gefunden,
     "(t_test) error 1 in time event queue");

   if (GLOB score.tie_pos->time != time)
      {
      /*
      ** Das gesuchte Ereignis existiert nicht.
      */
      graf_mouse(ARROW, NULL);
      return (0);
      }

   /*
   ** Das gesuchte Ereignis existiert.
   ** Jetzt werden die Werte der Nachbarn bestimmt und wie in "b_update"
   ** in Bild-Koordinaten umgerechnet und in "env" zurueckgegeben.
   */

   /*
   ** Zuerst der Vorgaenger
   */
   if (GLOB score.tie_pos->prev == NULL)
      {
      /*
      ** Vorgaenger existiert nicht.
      ** Simuliere ein Ereignis zur Offset-Zeit 0.
      */
      env->x1  = 0;
      env->y1 = lin3log((double) GLOB score.tie_pos->tempo);
      }
   else
      {
      if (GLOB score.tie_pos->prev->time < t_window)
         {
         /*
         ** Interpoliere Werte zur Offset-Zeit 0.
         */
         val = (double)(t_window - 1              - GLOB score.tie_pos->prev->time )
             / (double)(GLOB score.tie_pos->time  - GLOB score.tie_pos->prev->time )
             * (double)(GLOB score.tie_pos->tempo - GLOB score.tie_pos->prev->tempo);

         env->x1  = 0;
         env->y1 = lin3log((double) GLOB score.tie_pos->prev->tempo + val + 0.5);
         }
      else
         {
         /*
         ** Gebe Werte des Vorgaengers zurueck.
         */
         env->x1  = GLOB score.tie_pos->prev->time - t_window + 1;
         env->y1 = lin3log((double) GLOB score.tie_pos->prev->tempo);
         }
      }

   /*
   ** Jetzt der Nachfolger
   */

   if (GLOB score.tie_pos->next == NULL)
      {
      /*
      ** Nachfolger existiert nicht.
      ** Simuliere ein Ereignis zur Offset-Zeit 569.
      */
      env->x2  = 569;
      env->y2 = lin3log((double) GLOB score.tie_pos->tempo);
      }
   else
      {
      if (GLOB score.tie_pos->next->time > t_window + 567)
         {
         /*
         ** Interpoliere Werte zur Offset-Zeit 569.
         */
         val = (double)(t_window + 568                  - GLOB score.tie_pos->time )
             / (double)(GLOB score.tie_pos->next->time  - GLOB score.tie_pos->time )
             * (double)(GLOB score.tie_pos->next->tempo - GLOB score.tie_pos->tempo);

         env->x2  = 569;
         env->y2 = lin3log((double) GLOB score.tie_pos->tempo + val + 0.5);
         }
      else
         {
         /*
         ** Gebe Werte des Nachfolgers zurueck.
         */
         env->x2  = GLOB score.tie_pos->next->time - t_window + 1;
         env->y2 = lin3log((double)GLOB score.tie_pos->next->tempo);
         }
      }

   graf_mouse(ARROW, NULL);

   return lin3log((double) GLOB score.tie_pos->tempo);
   }


/* ----------------------------------------------------------------------- */
/* t_edit ()                                                               */
/* ----------------------------------------------------------------------- */

Aint t_edit(unsigned Aint t_alt, unsigned Aint t_neu, unsigned Aint tempo)
   {
   TIME_EVENT   *tie_pre, *tie_neu;

   Aint        real_tempo;
   Aint        gefunden;


   /*
   ** Ist t_alt = 0, so wird ein neues Tempowechsel-Ereignis (t_neu,tempo)
   ** erzeugt, ist t_neu = 0, so wird das Ereignis zum Zeitpunkt t_alt
   ** geloescht. Wenn t_alt und t_neu im Bereich [1..11360] sind, wird das
   ** Ereignis zum Zeitpunkt t_alt ersetzt durch ein Ereignis (t_neu,tempo).
   ** Die Ereignisse zum Zeitpunkt 0 und 11360 koennen zeitlich nicht
   ** verschoben werden.
   */

   graf_mouse(HOURGLASS, NULL);

   /*
   ** Test parameters t_alt und t_neu
   */

   check2(t_alt > 11360 || t_neu > 11360,
     "(t_edit) invalid parameters t_alt %u, t_neu %u", t_alt, t_neu);

   /*
   ** Test und Konvertierung des Parameters tempo
   */
   check(t_neu != 0 && (tempo < 1 || tempo > 142),
      "(t_edit) invalid parameter tempo %u", tempo);

   real_tempo = (Aint)(exp (((double)(tempo + 99) / 20.0) * M_LN2) + 0.5);


   /*
   ** Test, ob neuen event erzeugen, oder alten aendern:
   */
   if (t_alt == 0)
      {
      /*
      ** Suche Zeitpunkt t_neu in der Kette
      */

      GLOB score.tie_pos = GLOB score.tie_beg;
      gefunden      = 0;
      tie_pre       = NULL;

      while ((!gefunden) && (GLOB score.tie_pos != NULL))
         if ((gefunden = (GLOB score.tie_pos->time >= t_neu)) == 0)
            {
            tie_pre       = GLOB score.tie_pos;
            GLOB score.tie_pos = GLOB score.tie_pos->next;
            }

      check0(!gefunden,
        "(t_edit) error 1 in time event queue");

      if (GLOB score.tie_pos->time == t_neu)
         {
         /*
         ** wenn ein neues Ereignis erzeugt werden soll, zu einem Zeitpunkt,
         ** an dem bereits ein Ereignis existiert, dann wird dieses ersetzt.
         */
         GLOB score.tie_pos->tempo = real_tempo;
         GLOB score.tie_pos->realt = 0;
         }

      else
         {
         /*
         ** neues Ereignis zwischen tie_pre und GLOB score.tie_pos einfuegen
         */

         if ((tie_neu = (TIME_EVENT *)malloc(sizeof(TIME_EVENT))) == NULL)
            {
            nomem();
            return(0);
            }

         check0(tie_pre == NULL,
                "(t_edit) error 2 in time event queue");

         tie_neu->time       = t_neu;
         tie_neu->realt      = 0;
         tie_neu->tempo      = real_tempo;

         tie_neu->next       = GLOB score.tie_pos;
         tie_neu->prev       = tie_pre;

         GLOB score.tie_pos->prev = tie_neu;
         tie_pre->next       = tie_neu;
         }
      }
   else /*  t_alt != 0 */
      {
      if (t_neu == 0)
         {
         /*
         ** event zum Zeitpunkt t_alt loeschen
         */

         if ((t_alt == 1) || (t_alt == 11360))
            {
            graf_mouse(ARROW, NULL);
            form_alert(1,
#ifdef GERMAN
        "[1][Dieses Tempowechsel-Ereignis|darf nicht gel”scht werden][ OK ]");
#else
        "[1][|This tempo change may not |be deleted!][    OK    ]");
#endif
            return(0);
            }

         /*
         ** jetzt ist t_alt in [2..11359]
         */

         GLOB score.tie_pos = GLOB score.tie_beg;
         gefunden      = 0;
         tie_pre       = NULL;

         while ((!gefunden) && (GLOB score.tie_pos != NULL))
            {
            if ((gefunden = (GLOB score.tie_pos->time >= t_alt)) == 0)
               {
               tie_pre       = GLOB score.tie_pos;
               GLOB score.tie_pos = GLOB score.tie_pos->next;
               }
            }

         check0(!gefunden,
           "(t_edit) error 3 in time event queue");

         check(GLOB score.tie_pos->time != t_alt,
           "(t_edit) nothing to delete at time %u", t_alt);

         /*
         ** jetzt ist GLOB score.tie_pos->time == t_alt in [2..11359]
         */

         check0(tie_pre == NULL || GLOB score.tie_pos->next == NULL,
           "(t_edit) error 4 in time event queue");

         /*
         ** GLOB score.tie_pos loeschen
         */

         tie_pre->next             = GLOB score.tie_pos->next;
         GLOB score.tie_pos->next->prev = tie_pre;
         free(GLOB score.tie_pos);
         }

      else
         {
         /*
         ** event zum Zeitpunkt t_alt in (t_neu,tempo) aendern
         */

         GLOB score.tie_pos = GLOB score.tie_beg;
         gefunden      = 0;

         while ((!gefunden) && (GLOB score.tie_pos != NULL))
            if ((gefunden = (GLOB score.tie_pos->time >= t_alt)) == 0)
               GLOB score.tie_pos = GLOB score.tie_pos->next;

         check0(!gefunden,
           "(t_edit) error 5 in time event queue");

         check(GLOB score.tie_pos->time != t_alt,
           "(t_edit) es gibt kein event zur Zeit %u",t_alt);

         /*
         ** jetzt ist GLOB score.tie_pos->time == t_alt in [1..11360]
         */

         if (((t_alt == 1) || (t_alt == 11360)) && (t_alt != t_neu))
            {
            graf_mouse (0,NULL);
            form_alert(1,
#ifdef GERMAN
     "[1][Dieser Tempowechsel darf nur in|der H”he verschoben werden][ OK ]");
#else
     "[1][|This tempo change may only |be moved vertically!][    OK    ]");
#endif

            return 0;
            }

         /*
         ** t_alt ist jetzt in [2..11359]
         */

         /*
         ** Falls t_alt != t_neu ueberpruefen, ob Reihenfolge
         ** gegenueber den Nachbar-Ereignissen korrekt.
         */

         if (t_alt != t_neu)
            {
            check0(GLOB score.tie_pos->next == NULL || GLOB score.tie_pos->prev == NULL,
              "(t_edit) error 6 in time event queue");
            if ((GLOB score.tie_pos->prev->time >= t_neu) ||
                (GLOB score.tie_pos->next->time <= t_neu))
               {
               graf_mouse(ARROW, NULL);
               form_alert(1,
#ifdef GERMAN
     "[1][Dieser Tempowechsel|darf nicht so  weit| verschoben werden ][ OK ]");
#else
     "[1][|This tempo change may not |be moved that far!][    OK    ]");
#endif

               return 0;
               }
            }

         GLOB score.tie_pos->time  = t_neu;
         GLOB score.tie_pos->realt = 0;
         GLOB score.tie_pos->tempo = real_tempo;
         }
      }

   recalc_timemap(TRUE);
   mt_recalc(GLOB xscore.sub_beg, 1, 11360);
   graf_mouse(ARROW, NULL);
   return 1;
   }


/* ----------------------------------------------------------------------- */
/* t_insert()                                                              */
/* ----------------------------------------------------------------------- */

Aint t_insert(unsigned Aint time, Aint count)
{
  Aint i;
  TIME_EVENT *tie_pos, *tie_neu;
  TIME_EVENT *tie_pre = NULL; /* Just to make the compiler happy */

  /*
  ** Wo einf\"ugen?
  ** Zeiger entsprechend initialisieren
  */
  if (count < 0)
  {
    count = -count;
    tie_pos = GLOB key_timemap;
  }
  else
  {
    tie_pos = GLOB score.tie_beg;
  }

  /*
  ** test parameter time
  */
  check(time < 1 || time > 11360, "(t_insert) time falsch %u", time);

  /*
  ** Nur Punkte innerhalb [2..11359] bestimmen
  */
  if (time == 1)
  {
    time++;
    count--;
  }
  if (time + count > 11360)
    count = 11360 - time;

  /*
  ** F\"ur alle gew\"unschten Punkte
  */
  for (i = 0; i < count && tie_pos != NULL; i++, time++)
  {
    while (tie_pos != NULL && tie_pos->time < time)
    {
      /*
      ** tie_pre wird hier gesetzt, damit alle eingef\"ugten Punkt
      ** mit der vollen Genauigkeit berechnet werden.
      ** ACHTUNG: Dadurch ist nach einem eingef\"ugten Punkt tie_pre
      ** nicht dasselbe wie tie_pos->prev!!!
      */
      tie_pre = tie_pos;
      tie_pos = tie_pos->next;
    }

    if (tie_pos != NULL)
    {
      /*
      ** Falls schon ein Punkt existiert, ist nichts zu tun
      */
      if (tie_pos->time != time)
      {
        if ((tie_neu = malloc(sizeof(TIME_EVENT))) == NULL)
        {
          nomem();
          return 0;
        }
        else
        {
          tie_neu->time  = time;
          tie_neu->tempo = tie_pre->tempo + (Aint)
                        (  (double)(time           - tie_pre->time )
                         / (double)(tie_pos->time  - tie_pre->time )
                         * (double)(tie_pos->tempo - tie_pre->tempo));
          tie_neu->realt = 0;

          /*
          ** Und nun verketten
          */
          tie_neu->prev  = tie_pos->prev;
          tie_neu->next  = tie_pos;
          tie_pos->prev->next = tie_neu;
          tie_pos->prev  = tie_neu;
        }
      }
    }
  }
  return 1;
}


/* ----------------------------------------------------------------------- */
/* get_tempo()                                                             */
/* ----------------------------------------------------------------------- */

unsigned Aint get_tempo(unsigned Aint time)
{
  TIME_EVENT *tie_pos;
  TIME_EVENT *tie_pre = NULL; /* Just to make the compiler happy */

  /*
  ** test parameter time
  */
  check(time < 1 || time > 11360, "(get_tempo) time falsch %u", time);

  /*
  ** Zeiger initialisieren
  */
  tie_pos = GLOB score.tie_beg;

  while (tie_pos != NULL && tie_pos->time < time)
  {
      tie_pre = tie_pos;
      tie_pos = tie_pos->next;
  }

  check0(tie_pos == NULL, "(get_tempo) error in time event queue");

  if (tie_pos->time == time)
    return tie_pos->tempo;
  else
    return tie_pre->tempo + (Aint)
          (  (double)(time           - tie_pre->time )
           / (double)(tie_pos->time  - tie_pre->time )
           * (double)(tie_pos->tempo - tie_pre->tempo));
}


/* ----------------------------------------------------------------------- */
/* stom_ctime() berechnet die Zeit f\"ur stom_time                           */
/* ----------------------------------------------------------------------- */

static unsigned long stom_ctime(unsigned Aint time, Aint timemap)
{
  TIME_EVENT *tie_pos;
  double a, b, c, fa, fb, fc, dist;

  /*
  ** Voraussetzung: die Realzeiten der time events sind entsprechend
  ** der aktuellen Score-Startzeit in den time events eingetragen
  ** (durch Aufruf der Funktion set_timemap(t0) ).
  */

  /* Gibt es den Wert ueberhaupt? */
  check(time <= 0 || time > 11360, "(stom_ctime) Bad time %d", time);

  /*
  ** Je nach Parameter "timemap" dient die Timemap des Scores bzw. die
  ** Keyboard-Input-Timemap zur Berechnung
  */
  if (timemap)
    tie_pos = GLOB score.tie_beg;
  else
    tie_pos = GLOB key_timemap;

  /*
  ** Suche den time event, der am naehesten vor time liegt
  */
  while (tie_pos != NULL && tie_pos->time < time)
    tie_pos = tie_pos->next;

  check0(tie_pos == NULL, "(stom_time) error 1 in time event queue");

  if (timemap)
    GLOB score.tie_pos = tie_pos->prev;

  if (tie_pos->time == time)
  {
    /*
    ** Genau zur gefragten Zeit existiert ein time event,
    ** dessen Realzeit schon berechnet wurde.
    */
    return tie_pos->realt;
  }

  /*
  ** Berechne das Zeitintervall zwischen Vorgaenger von "tie_pos"
  ** und "time"
  */
  check0(tie_pos->prev == NULL,
    "(stom_time) error 2 in time event queue");

  /*
  ** zuerst Parameter Tempo testen
  */
  check0(tie_pos->tempo == 0 || tie_pos->prev->tempo == 0,
    "(stom_time) falsches tempo: 0");

  a    = (double)tie_pos->prev->time;
  fa   = (double)tie_pos->prev->tempo;

  c    = (double)tie_pos->time;
  fc   = (double)tie_pos->tempo;

  b    = (double)time;
  fb   = fa + (b - a) / (c - a) * (fc - fa);

  dist = (fa != fb) ? (b - a) * log(fb / fa) / (fb - fa) :
                      (b - a)                /     fa    ;
  /*
  ** "dist" gibt jetzt die reale Dauer eines Score-Zeit-Intervalls
  ** in Minuten an. --> Umrechnung in timer-Intervalle.
  ** 60 * 200 = 12000
  */
  dist *= GLOB scale;

  return tie_pos->prev->realt + (unsigned long)(dist + 0.5);
}


unsigned long stom_time(unsigned Aint time, Aint timemap)
{
  unsigned long realt;
  unsigned long *mt = GLOB miditime;

  if (timemap)
  {
    /* Gibt es den Wert ueberhaupt? */
    check(time <= 0 || time > 11360, "(stom_time) Bad time %d", time);
    
    /*
    ** Existiert der Wert schon in der Tabelle?
    */
    if ((realt = mt[(long) time]) != 0)
      return realt; /* Ja */
    else
    /*
    ** Nein, da berechne ihn und trage ihn in der Tabelle ein
    */
      return (mt[(long) time] = stom_ctime(time, timemap));
  }
  else
    return stom_ctime(time, timemap);
}


/* ----------------------------------------------------------------------- */
/* mtos_time()                                                             */
/* ----------------------------------------------------------------------- */

unsigned Aint mtos_time(unsigned long time, Aint timemap)
{
  double     dist;
  double     a, b, c, fa, fc;
  Aint        gefunden;
  TIME_EVENT *tie_beg, *tie_pos;

  time += GLOB realt_offset;
  /*
  ** Voraussetzung: die Realzeiten der time events sind entsprechend
  ** der aktuellen Score-Startzeit in den time events eingetragen
  ** (durch Aufruf der Funktion set_timemap(t0) ).
  */

  /*
  ** Je nach Parameter "timemap" dient die Timemap des Scores bzw. die
  ** Keyboard-Input-Timemap zur Berechnung
  */
  if (timemap)
     {
     tie_beg = GLOB score.tie_beg;
     tie_pos = GLOB score.tie_pos;
     }
  else
     {
     tie_beg = GLOB key_timemap;
     tie_pos = GLOB key_timemap;
     }

  /*
  ** Test Parameter time
  */
  if (time == 0)
     {
     /*
     ** Das ist eine absolute Ausnahme.
     ** Suche letztes Ereignis mit Realzeit 0
     */

     tie_pos  = tie_beg;
     gefunden = 0;

     while (!gefunden && tie_pos != NULL)
        if ((gefunden = (tie_pos->realt > 0)) == 0)
           tie_pos = tie_pos->next;

     check0(!gefunden || tie_pos->prev == NULL,
       "(mtos_time) error 1 in time event queue");

     return (tie_pos->prev->time);
     }


  /*
  ** Jetzt ist time > 0. Das ist der Normalfall.
  **
  ** Suche in der timemp nach dem time event mit der kleinsten
  ** Real-Zeit >= time
  */

  tie_pos = tie_beg;
  gefunden = 0;

  while (!gefunden && tie_pos != NULL)
     if ((gefunden = (tie_pos->realt >= time)) == 0)
        tie_pos = tie_pos->next;

  if (!gefunden)
    return 0;

  /*
  ** Da das eingelesene St\"uck \"uber die Einsatzzeit 11360 hinausreichen
  ** kann, darf hier keine Fehlermeldung auftreten!
  **
  ** check0(!gefunden,
  **   "(mtos_time) error 2 in time event queue");
  */

  if (tie_pos->realt == time)
     {
     /*
     ** Genau zur gefragten Realzeit existiert ein time event,
     ** dessen Score-Zeit entnommen werden kann.
     */

     return tie_pos->time;
     }

  /*
  ** Berechne das Score-Zeitintervall zwischen Vorgaenger von "tie_pos"
  ** und "time"
  */
  check0(tie_pos->prev == NULL, "(mtos_time) error 3 in time event queue");

  /*
  ** zuerst Parameter Tempo testen
  */
  check0(!tie_pos->tempo || !tie_pos->prev->tempo,
    "(mtos_time) falsches tempo: 0");

  a    = (double)tie_pos->prev->time;
  fa   = (double)tie_pos->prev->tempo;

  c    = (double)tie_pos->time;
  fc   = (double)tie_pos->tempo;

  dist = (double)(time - tie_pos->prev->realt) / GLOB scale;

  if (fa == fc)
    b = dist * fa ;
  else
    b = (c-a) * fa / (fc-fa) * (exp(dist * (fc-fa) / (c-a)) - 1.0);

  /* + 0.5 Rundung trotzdem drin, sonst sind die Noten meist eine EZ zu fr\"uh */
  return tie_pos->prev->time + (unsigned Aint)(b + 0.5 /* [(u Aint) rundet bereits selbst!] */);
}

/* ----------------------------------------------------------------------- */

