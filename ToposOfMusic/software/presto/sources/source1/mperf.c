/*
 * mperf.c : Transfer von Performance-Daten
 *
 * $Log:	mperf.c,v $
 * Revision 14.11  92/06/09  03:22:20  marcel
 * First revision with RCS IDs
 * 
 */

#ifndef	NORCSID
static char rcsid[] = "$Header: /home/marcel/Atari/Presto/RCS/mperf.c,v 14.11 92/06/09 03:22:20 marcel Exp $";
#endif

#include "system.h"

#include "mdz71.h"
#include "midi.h"
#include "musik.h"
#include "presto.h"

#include "portab.h"
#include <tos.h>
#include <aes.h>
#include <vdi.h>
#include <stdlib.h>
#include "ftools.h"
#include <string.h>
#include "proto.h"

#include "update.h"
#include "global.h"

/* ----------------------------------------------------------------------- */
/* score to midi : performance queue                                       */
/* ----------------------------------------------------------------------- */

Aint stom_perf(Aint bild, unsigned Aint time, Aint timemap)
{
  PERF_EVENT *pee_pos, *pee_pre;
  PROG_EVENT *pro_pos, *pro_pre;
  Aint i, ch, anz, revanz;
  unsigned char lastprog[16];

  /*
  ** Test Parameter time
  */
  check(time > 11360 || time < 1,
    "(stom_perf) wrong parameter time %u", time);

  /*
  ** "Letzten" Program-Change-Wert auf Null (ung\"ultig) setzen
  */
  for (i = 0; i < 16; i++)
    lastprog[i] = 0;

  /*
  ** Wenn schon eine Kette mit MIDI-Program-Change-Daten besteht,
  ** dann diese zuerst loeschen
  */
  pro_pos = GLOB midi.pro_beg;
  while (pro_pos != NULL)
  {
    pro_pre = pro_pos;
    pro_pos = pro_pos->next;
    free(pro_pre);
  }

  /*
  ** Initialisierung der Pointer-Kette f\"ur MIDI-Program-Change-Daten
  */
  GLOB midi.pro_beg = GLOB midi.pro_pos = NULL;

  /*
  ** Wenn die Performances f\"ur den Operating-Score
  ** umgewandelt werden sollen, dann nicht die globale Kette der
  ** Performances, sondern nur "GLOB e_perform" transformieren
  */
  if (bild == BOPER)
  {
    /*
    ** Zeiger auf die erste umzuwandelnde Performance
    ** auf GLOB e_perform setzen.
    */
    pee_pos = &GLOB e_perform;
  }
  else /* bild != BOPER */
  {
    /*
    ** Bestimmung des ersten Performance-Events ab Zeitpunkt "time",
    ** das in Program-Change-MIDI-Daten umgewandelt wird.
    ** Existiert genau zum Zeitpunkt "time" keine Performance, so
    ** wird f\"ur diese Stelle die letzte Performance vor "time"
    ** genommen.
    */
    pee_pos = pee_pre = GLOB score.pee_beg;
    while (pee_pos != NULL && pee_pos->time < time)
    {
      pee_pre = pee_pos;
      pee_pos = pee_pos->next;
    }
    GLOB score.pee_pos = pee_pos = pee_pre;

    /*
    ** Wenn die Performance-Kette richtig initialisiert wurde, muss
    ** ein Ereignis zum Score-Zeitpunkt 1 vorhanden sein.
    */
    check0(GLOB score.pee_pos == NULL,
      "(stom_perf) error in perform event queue");
  }

  /*
  ** Schleife \"uber die zu \"ubersetzenden Performance-Events
  */
  pro_pre = NULL;
  while (pee_pos != NULL)
  {
    /*
    ** Speicherplatz f\"ur Ketten-Glied und f\"ur Daten allokieren
    */
    pro_pos = (PROG_EVENT *) malloc(sizeof(PROG_EVENT));
    if (pro_pos == NULL)
    {
      nomem();
      return 0;
    }
    if (GLOB midi.pro_beg == NULL)
    {
      GLOB midi.pro_beg = GLOB midi.pro_pos = pro_pos;
      pro_pos->prev = NULL;
      pro_pos->time = 0;
    }
    else
    {
      pro_pre->next = pro_pos;
      pro_pos->prev = pro_pre;
      pro_pos->time = stom_time(pee_pos->time, timemap);
    }
    pro_pos->next = NULL;
    pro_pre = pro_pos;

    /*
    ** Zeiger zum Original einf\"uhren
    */
    pro_pos->comes_from = pee_pos;

    /*
    ** Jetzt noch die n\"otigen Program Changes bestimmen
    ** Sie werden von hinten nach vorne abgearbeitet, da sie
    ** auch wieder von hinten nach vorne ausgegeben werden.
    */
    anz = 0;
    revanz = 0;
    for (i = 15; i >= 0; i--)
    {
      ch = pee_pos->chan[i];
      if (ch != 0 && GLOB score.enabled[i]
          && lastprog[ch - 1] != pee_pos->prog[i])
      {
        check0(anz > 31, "(stom_perf) array overflow");
        pro_pos->dat[anz++] = PROGCHNG + ch - 1;
        pro_pos->dat[anz++] = pee_pos->prog[i] - 1;
        if (lastprog[ch - 1] != 0)
        {
          /* Inverse Uebersetzung fuer SMTPE */
          pro_pos->revdat[revanz++] = PROGCHNG + ch - 1;
          pro_pos->revdat[revanz++] = lastprog[ch - 1] - 1;
        }
        lastprog[ch - 1] = pee_pos->prog[i];
      }
    }
    pro_pos->anz = anz;
    pro_pos->revanz = revanz;

    /*
    ** weiter in der Score-Kette
    */
    pee_pos = pee_pos->next;
  }

  return 1;
}

/* ----------------------------------------------------------------------- */
/* p_copy()                                                                */
/* ----------------------------------------------------------------------- */

Aint p_copy(unsigned Aint time)
{
  Aint        gefunden;
  PERF_EVENT *pee_pre;

  /*
  ** Biene zeigen
  */
  graf_mouse(HOURGLASS, NULL);

  /*
  ** Test Parameter time"
  */
  check(time < 1 || time > 11360,
    "(p_copy) wrong time %u", time);

  /*
  ** Suche Performance-Ereignis mit groesster Einsatzzeit <= "time"
  */
  GLOB score.pee_pos = GLOB score.pee_beg;
  pee_pre            = NULL;
  gefunden           = FALSE;

  while (GLOB score.pee_pos != NULL)
  {
    if (GLOB score.pee_pos->time >= time)
    {
      gefunden = TRUE;
      break;
    }
    else
    {
      pee_pre            = GLOB score.pee_pos;
      GLOB score.pee_pos = GLOB score.pee_pos->next;
    }
  }

  if (!gefunden)
  {
    /*
    ** Die Kette der Performance-Ereignisse endet vor "time".
    */
    check0(pee_pre == NULL, /* es gibt gar kein Ereignis */
      "(p_copy) error in perf event queue");

    /*
    ** Das letzte Ereignis der Kette nehmen
    */
    GLOB score.pee_pos = pee_pre;
  }
  else /* gefunden */
  {
    if (GLOB score.pee_pos->time != time)
    {
      /*
      ** Zur gefragten Zeit existiert kein Performance-Ereignis.
      ** Also den Vorgaenger nehmen.
      */
      GLOB score.pee_pos = GLOB score.pee_pos->prev;
    }
  }

  /*
  ** Jetzt zeigt "GLOB score.pee_pos" auf das gesuchte Ereignis
  ** Also Daten nach GLOB e_perform kopieren.
  */
  GLOB e_perform = *GLOB score.pee_pos; /* Structure Assignment */

  GLOB e_perform.next = NULL;
  GLOB e_perform.prev = NULL;
  GLOB e_perform.time = 1;

  /*
  ** Pfeil zeigen
  */
  graf_mouse(ARROW, NULL);

  return 1;
}

/* ----------------------------------------------------------------------- */
/* p_insert()                                                              */
/* ----------------------------------------------------------------------- */

Aint p_insert(unsigned Aint time)
{
  PERF_EVENT *pee_pre, *pee_neu, *snext, *sprev;
  Aint gefunden, wahl;

  /*
  ** Biene zeigen
  */
  graf_mouse(HOURGLASS, NULL);

  /*
  ** Test Parameter "time"
  */
  check(time < 1 || time > 11360,
    "(p_insert) wrong time %u", time);

  /*
  ** Suche nach der richtigen Position in der Kette
  */
  GLOB score.pee_pos = GLOB score.pee_beg;
  pee_pre       = NULL;
  gefunden      = FALSE;

  while (GLOB score.pee_pos != NULL)
  {
    if (GLOB score.pee_pos->time >= time)
    {
      gefunden = TRUE;
      break;
    }
    else
    {
      pee_pre       = GLOB score.pee_pos;
      GLOB score.pee_pos = GLOB score.pee_pos->next;
    }
  }

  if (!gefunden)
  {
    /*
    ** Die Kette der Performance-Ereignisse endet vor "time".
    ** Also hinten anf\"ugen.
    */

    /*
    ** Speicherplatz f\"ur das neue Ereignis
    */
    if ((pee_neu = (PERF_EVENT *)malloc(sizeof(PERF_EVENT))) == NULL)
    {
      nomem();
      return 0;
    }

    /*
    ** Erst Daten kopieren (und zwar die editierte Performance des OpScores)
    ** und dann verketten:
    */
    *pee_neu = GLOB e_perform;
    check0(pee_pre == NULL,
      "(p_insert) error in perf event queue");

    pee_neu->time = time;
    pee_pre->next = pee_neu;
    pee_neu->prev = pee_pre;
    pee_neu->next = NULL;
  }
  else
  {
    /*
    ** Test, ob es zu dieser Zeit schon ein Ereignis gibt:
    */
    if (GLOB score.pee_pos->time == time)
    {
      graf_mouse(ARROW, NULL);
      if (GLOB score.pee_pos == GLOB score.pee_beg)
      {
        wahl = form_alert(1,
#ifdef GERMAN
 "[1][|Hier existiert schon|eine Orchestrierung][Ersetzen|Abbruch]");
#else
 "[1][|An orchestration already |exists at this time.][Replace|Cancel]");
#endif
        if (wahl == 2)
          wahl = 3;
      }
      else
        wahl = form_alert (1,
#ifdef GERMAN
 "[1][|Hier existiert schon|eine Orchestrierung][Ersetzen|L\224schen|Abbruch]");
#else
 "[1][|An orchestration already |exists at this time.][Replace|Delete|Cancel]");
#endif

      switch (wahl)
      {
      case 1: /* Daten des neuen Ereignisses zum alten \"ubertragen */
        snext = GLOB score.pee_pos->next;
        sprev = GLOB score.pee_pos->prev;
        *GLOB score.pee_pos = GLOB e_perform;
        GLOB score.pee_pos->time = time;
        GLOB score.pee_pos->next = snext;
        GLOB score.pee_pos->prev = sprev;
        break;
      case 2: /* altes Ereignis loeschen */
        /*
        ** umketten und loeschen
        */
        GLOB score.pee_pos->prev->next = GLOB score.pee_pos->next;
        if (GLOB score.pee_pos->next != NULL)
          GLOB score.pee_pos->next->prev = GLOB score.pee_pos->prev;
        free (GLOB score.pee_pos);
        GLOB score.pee_pos = GLOB score.pee_beg;
        break;
      }
      graf_mouse(ARROW, NULL);
      return 1;
    }

    /*
    **  neues Ereignis zwischen "pee_pre" und "GLOB score.pee_pos" einf\"ugen.
    */
    if ((pee_neu = (PERF_EVENT *)malloc(sizeof(PERF_EVENT))) == NULL)
    {
      nomem();
      return 0;
    }

    /*
    ** Erst Daten kopieren (und zwar die editierte Performance des OpScores)
    ** und dann verketten:
    */
    *pee_neu = GLOB e_perform;

    /*
    ** Zwischen "pee_pre" und "GLOB score.pee_pos" einf\"ugen.
    */
    pee_neu->time       = time;
    pee_neu->next       = GLOB score.pee_pos;
    pee_neu->prev       = pee_pre;

    pee_pre->next       = pee_neu;
    GLOB score.pee_pos->prev = pee_neu;
  }

  /*
  ** Pfeil zeigen
  */
  graf_mouse(ARROW, NULL);

  return 1;
}


/* ----------------------------------------------------------------------- */
/* p_update()                                                              */
/* ----------------------------------------------------------------------- */

Aint p_update(unsigned Aint time)
{
  /*
  ** Maus verstecken
  */
  v_hide_c(GLOB vdi_hand);

  /*
  ** Test Parameter time
  */
  check(time < 1 || time > 10793, /* 10793 == 11360-568+1 */
    "(p_update) invalid parameter time = %u", time);

  /*
  ** Kette durchwandern und ggf. Pixel ausgeben
  */

  /*
  ** Suche nach dem ersten Performance-Ereignis mit t >= time
  */
  GLOB score.pee_pos  = GLOB score.pee_beg;
  while (GLOB score.pee_pos != NULL)
  {
    if (GLOB score.pee_pos->time >= time)
      break;
    else
      GLOB score.pee_pos = GLOB score.pee_pos->next;
  }

  while (GLOB score.pee_pos != NULL)
  {
    if (GLOB score.pee_pos->time > time + 567)
      break;
    else
    {
      p_line(GLOB score.pee_pos->time - time + 1);
      GLOB score.pee_pos = GLOB score.pee_pos->next;
    }
  }

  /*
  ** Maus wieder zeigen
  */
  v_show_c(GLOB vdi_hand, 1);

  return 1;
}

/* ----------------------------------------------------------------------- */
/* p_duplicate()                                                           */
/* Stellt sicher, dass zum angegebenen Zeitpunkt auch eine Performance     */
/* existiert und liefert einen Zeiger darauf.                              */
/* ----------------------------------------------------------------------- */

PERF_EVENT *p_duplicate(unsigned Aint time)
{
  PERF_EVENT *pee_pos, *pee_pre, *pee_neu;

  /*
  ** Suche die richtige Stelle
  */
  pee_pos = GLOB score.pee_beg;
  pee_pre = NULL;
  while (pee_pos != NULL && pee_pos->time <= time)
  {
    pee_pre = pee_pos;
    pee_pos = pee_pos->next;
  }

  check0(pee_pre == NULL, "(p_duplicate) error in performance queue");

  /*
  ** genau getroffen?
  */
  if (pee_pre->time == time)
    return pee_pre;
  else
  {
    pee_neu = malloc(sizeof(PERF_EVENT));
    if (pee_neu == NULL)
    {
      nomem();
      return NULL;
    }
    *pee_neu = *pee_pre; /* Structure assignment */

    /*
    ** Einketten
    */
    pee_neu->time = time;
    pee_neu->prev = pee_pre;
    pee_neu->next = pee_pos;

    pee_pre->next = pee_neu;
    if (pee_pos != NULL)
      pee_pos->prev = pee_neu;

    return pee_neu;
  }
}

/* ----------------------------------------------------------------------- */

