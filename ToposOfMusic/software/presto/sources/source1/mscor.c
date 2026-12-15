/*
 * mscore.c: Operationen in der Score
 *
 * $Log:	mscor.c,v $
 * Revision 14.11  92/06/09  03:22:24  marcel
 * First revision with RCS IDs
 * 
 */

#ifndef	NORCSID
static char rcsid[] = "$Header: /home/marcel/Atari/Presto/RCS/mscor.c,v 14.11 92/06/09 03:22:24 marcel Exp $";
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
#include "ftools.h"
#include "proto.h"

#include "update.h"
#include "global.h"

/* ----------------------------------------------------------------------- */
/* del_noe()                                                               */
/* ----------------------------------------------------------------------- */

void del_noe(beg, obj)
NOTE_EVENT **beg;
NOTE_EVENT  *obj;
{
  if (beg != NULL)
  {
    if (obj == *beg)
      if (obj->next == NULL) /*   |-obj-|   */
        *beg = NULL;
      else                   /*   |-obj-... */
      {
        *beg = obj->next;
        obj->next->prev = NULL;
      }
    else
      if (obj->next == NULL) /* ...-obj-|   */
        obj->prev->next = NULL;
      else                   /* ...-obj-... */
      {
        obj->prev->next = obj->next;
        obj->next->prev = obj->prev;
      }
    free(obj);
  }
}


/* ----------------------------------------------------------------------- */
/* crea_noe()                                                              */
/* ----------------------------------------------------------------------- */

NOTE_EVENT *crea_noe()
{
  NOTE_EVENT *noe_neu;

  if ((noe_neu = malloc(sizeof(NOTE_EVENT))) == NULL)
  {
    nomem();
  }
  return noe_neu;
}


/* ----------------------------------------------------------------------- */
/* copy_noe()                                                              */
/* ----------------------------------------------------------------------- */

NOTE_EVENT *copy_noe(original)
NOTE_EVENT *original;
{
  NOTE_EVENT *kopie;

  if ((kopie = (NOTE_EVENT *)malloc(sizeof(NOTE_EVENT))) != NULL)
    *kopie = *original;
  return kopie;
}


/* ----------------------------------------------------------------------- */
/* same_noe()                                                              */
/* ----------------------------------------------------------------------- */

Aint same_noe(a, b)
NOTE_EVENT *a, *b;
{
  /*
  ** In mrgscr_exist() nochmals explizit ausdekodiert!
  */
  return (a->time  == b->time ) &&
         (get_note_wert(a, GLOB grachse) == get_note_wert(b, GLOB grachse)) &&
         (a->sound == b->sound);
}

Aint same_noe_4d(a, b)
NOTE_EVENT *a, *b;
{
  /*
  ** Testet auf alle 4 (eigentlich 5) Koordinaten
  */
  return (a->time  == b->time ) &&
  	 (a->hoehe == b->hoehe) &&
  	 (a->laut  == b->laut ) &&
  	 (a->dauer == b->dauer) &&
         (a->sound == b->sound);
}


/* ----------------------------------------------------------------------- */
/* merge_score()                                                           */
/*                                                                         */
/* Zum Score werden die Events der Keyboard-Input-Ketten vereinigt         */
/* ----------------------------------------------------------------------- */

/* Gibt es diese Note bereits? */
static Aint mrgscr_exist(NOTE_EVENT *noe_pos, NOTE_EVENT *reg_pos)
{
  while (noe_pos != NULL && noe_pos->time == reg_pos->time)
  {
    if (noe_pos->sound == reg_pos->sound &&
        get_note_wert(noe_pos, GLOB grachse) == get_note_wert(reg_pos, GLOB grachse))
      return 1;
    noe_pos = noe_pos->prev;
  }
  return 0;
}

void merge_score(REG *reg)
{
  NOTE_EVENT *reg_saf, *score_lst;
  Aint gefunden;

  GLOB score.noe_pos = GLOB score.noe_beg;
  reg->noe_pos  = reg->noe_beg;

  while (reg->noe_pos != NULL)
  {
    /*
    ** da die reg-event-Kette aufgerissen wird, muss
    ** ein Zeiger auf den Rest der Kette gesetzt werden
    */
    reg_saf = reg->noe_pos->next;

    /*
    ** suche vorwaerts nach dem ersten score-event, der
    ** zeitlich spaeter als der aktuelle reg-event kommt
    */
    gefunden  = 0;
    score_lst = NULL;

    while (!gefunden && GLOB score.noe_pos != NULL)
    {
      gefunden = (GLOB score.noe_pos->time > reg->noe_pos->time);
      if (!gefunden)
      {
        /*
        ** Zeiger auf letztes Element der Score-Kette merken
        */
        score_lst = GLOB score.noe_pos;

        /*
        ** in der Score-Kette weiter
        */
        GLOB score.noe_pos = GLOB score.noe_pos->next;
      }
    }

    if (gefunden) /* Normalfall mitten in der Kette */
    {
      if (mrgscr_exist(GLOB score.noe_pos->prev, reg->noe_pos))
      {
        /*
        ** Existiert schon, also nicht einh\"angen.
        ** Freigeben, damit keine Leiche zur\"uckbleibt.
        */
        free(reg->noe_pos);
      }
      else
      {
        reg->noe_pos->next        = GLOB score.noe_pos;
        reg->noe_pos->prev        = GLOB score.noe_pos->prev;
        GLOB score.noe_pos->prev  = reg->noe_pos;

        if (reg->noe_pos->prev != NULL) /* innerhalb */
          reg->noe_pos->prev->next = reg->noe_pos;
        else  /* Beginn der Score-Kette */
          GLOB score.noe_beg = reg->noe_pos;
      }
    }
    else /* (nicht gefunden) Sonderfall: am Ende der Score-Kette anfuegen */
    {
      if (score_lst != NULL)
      {
        score_lst->next    = reg->noe_pos;
        reg->noe_pos->next = NULL;
        reg->noe_pos->prev = score_lst;
      }
      else /* Score-Kette bisher leer */
      {
        GLOB score.noe_beg = reg->noe_pos;
        reg->noe_pos->next = NULL;
        reg->noe_pos->prev = NULL;
      }

      /*
      ** aktueller Stand in der neuen Score-Kette setzen
      */
      GLOB score.noe_pos = reg->noe_pos;
    }

    /*
    ** weiter in der reg-event-Kette
    */
    reg->noe_pos = reg_saf;
  }

  /*
  ** Register initialisieren, da die Tonereignisse jetzt zum Score gehoeren
  */
  reg->noe_beg = NULL;
  reg->noe_pos = NULL;
  reg->time    = 1;
}


/* ----------------------------------------------------------------------- */
/* key_take()                                                              */
/* ----------------------------------------------------------------------- */

void key_take(void)
{
  /*
  ** Alle flags, die anzeigen, dass diese Toene zum Keyboard-Input
  ** gehoeren, werden rueckgesetzt.
  */

  graf_mouse(HOURGLASS, NULL);
  GLOB score.noe_pos = GLOB score.noe_beg;

  while (GLOB score.noe_pos != NULL)
  {
    if (GLOB score.noe_pos->flag == 1)
      GLOB score.noe_pos->flag = 0;
    GLOB score.noe_pos = GLOB score.noe_pos->next;
  }

  graf_mouse(ARROW, NULL);
}


/* ----------------------------------------------------------------------- */
/* key_delete()                                                            */
/* ----------------------------------------------------------------------- */

void key_delete()
{
  NOTE_EVENT *noe_pre;

  /*
  ** Alle Tonereignisse, die zum Keyboard-Input
  ** gehoeren (also: flag == 1), werden geloescht.
  */

  graf_mouse(HOURGLASS, NULL);

  GLOB score.noe_pos = GLOB score.noe_beg;

  while (GLOB score.noe_pos != NULL)
  {
    if (GLOB score.noe_pos->flag == 1)
    {
      /*
      ** Ton-Ereignis loeschen
      */
      noe_pre       = GLOB score.noe_pos;
      GLOB score.noe_pos = GLOB score.noe_pos->next;

      del_noe(&GLOB score.noe_beg, noe_pre);
    }
    else
      GLOB score.noe_pos = GLOB score.noe_pos->next;
  }
  graf_mouse(ARROW, NULL);
}


/* ----------------------------------------------------------------------- */
/* load_reg()                                                              */
/* ----------------------------------------------------------------------- */

Aint load_reg(REG *reg, unsigned Aint time)
{
  NOTE_EVENT *noe_neu;
  Aint        gefunden;

  /*
  ** alten Register-Inhalt ggf. loeschen
  */

  reg->noe_pos = reg->noe_beg;

  while (reg->noe_pos != NULL)
  {
    noe_neu      = reg->noe_pos;
    reg->noe_pos = reg->noe_pos->next;
    free(noe_neu);
  }

  /*
  ** Register initialisieren
  */

  reg->noe_beg = NULL;
  reg->noe_pos = NULL;
  reg->time    = 1;

  /*
  ** Test Parameter time
  */
  check(time < 1 || time > 11360,
    "(load_reg) invalid parameter time = %u", time);

  /*
  ** printf("loading reg with starting time %d\n",time);
  */

  /*
  ** Der Zeitpunkt, von dem ab Ton-Ereignisse aus dem Score in das Register
  ** geladen werden, wird in der Register-Struktur vermerkt, um bei evtl.
  ** Umwandlung in MIDI-Daten auf die entsprechende Performance und Timemap
  ** zugreifen zu koennen.
  ** Die Tonereignisse selbst bekommen Zeiten von 1 bis 71.
  */

  reg->time = time;

  /*
  ** Suche nach dem ersten Ton-Ereignis ab "time"
  */

  GLOB score.noe_pos = GLOB score.noe_beg;
  gefunden           = 0;

  while ((!gefunden) && (GLOB score.noe_pos != NULL))
  {
    if ((gefunden = (GLOB score.noe_pos->time >= time)) == FALSE)
      GLOB score.noe_pos = GLOB score.noe_pos->next;
  }

  /*
  ** Wenn mindesten ein solches existiert, dann
  ** umspeichern und neue Kette erzeugen bis (time + 70).
  */

  if (gefunden)
  {
    gefunden = 0;
    while ((!gefunden) && (GLOB score.noe_pos != NULL))
    {
      if ((gefunden = (GLOB score.noe_pos->time > time + 70)) == 0)
      {
        /*
        ** Platz fuer Ton-Ereignis
        */

        if ((noe_neu = (NOTE_EVENT *)malloc(sizeof(NOTE_EVENT))) == NULL)
        {
          nomem();
          return 0;
        }

        /*
        ** Daten umspeichern
        */
        noe_neu->time  = GLOB score.noe_pos->time - reg->time + 1;
        noe_neu->dauer = GLOB score.noe_pos->dauer;

        noe_neu->hoehe = GLOB score.noe_pos->hoehe;
        noe_neu->laut  = GLOB score.noe_pos->laut;
        noe_neu->sound = GLOB score.noe_pos->sound;
        noe_neu->flag  = 0;

        /*
        ** Verkettung
        */
        noe_neu->next = NULL;
        noe_neu->prev = reg->noe_pos;

        if (reg->noe_beg == NULL)
          reg->noe_beg = noe_neu;
        else
          reg->noe_pos->next = noe_neu;

        reg->noe_pos = noe_neu;

        /*
        ** weiter zum naechsten Ton-Ereignis der Score-Kette
        */
        GLOB score.noe_pos = GLOB score.noe_pos->next;
      }
    }
  }
  reg->noe_pos = reg->noe_beg;
  return 1;
}


/* ----------------------------------------------------------------------- */
/* akku_reg()                                                              */
/* ----------------------------------------------------------------------- */

Aint akku_reg(REG *reg_von, REG *reg_nach, Aint opcode)
{
  NOTE_EVENT *noe_neu, *noe_pre;
  NOTE_EVENT *tmp_beg = NULL, *tmp_pos = NULL; /* Just to make the compiler happy */
  Aint von_ende, nach_ende, fertig, gefunden, kopieren, weiter, zu_weit;

  /*
  ** Register-Inhalte akkumulieren: reg_nach := opcode (reg_von,reg_nach)
  */

  /*
  ** Vor-Arbeiten je nach opcode:
  */

  switch (opcode)
  {
  case IDEN:                             /* reg_nach := reg_von */
    reg_nach->time    = reg_von->time;
    reg_nach->noe_pos = reg_nach->noe_beg;
    while (reg_nach->noe_pos != NULL)
    {
      noe_pre           = reg_nach->noe_pos;
      reg_nach->noe_pos = reg_nach->noe_pos->next;
      free(noe_pre);
    }
    reg_nach->noe_beg = NULL;
    break;
  case VEREIN:               /* reg_nach := reg_von ODER reg_nach */
    /*
    ** Zielregister behaelt seine Zeit-Position, falls es
    ** schon mit Ton-Ereignissen belegt ist
    */
    if (reg_nach->noe_beg == NULL)
      reg_nach->time = reg_von->time;
    break;
  case SCHNITT:               /* reg_nach := reg_von UND  reg_nach */
    /*
    ** s. o.
    */
    if (reg_nach->noe_beg == NULL)
      reg_nach->time = reg_von->time;
    break;
  case DIFF  :               /* reg_nach := reg_von OHNE reg_nach */
    /*
    ** s.o.
    */
    if (reg_nach->noe_beg == NULL)
      reg_nach->time = reg_von->time;
    /*
    ** Es wird ein neuer Zeiger auf die neu zu erstellende
    ** nach-Kette eingefuehrt
    */
    tmp_beg = NULL;
    tmp_pos = NULL;
    break;
  default:
    check(TRUE, "(akku_reg) wrong opcode %d", opcode);
  }
  fertig            = 0;
  reg_von->noe_pos  = reg_von->noe_beg;
  reg_nach->noe_pos = reg_nach->noe_beg;

  /*--------------------------------------------------------------------- */

  do{
    von_ende  = (reg_von->noe_pos  == NULL);
    nach_ende = (reg_nach->noe_pos == NULL);

    switch (opcode)
    {
    /* -------------------------------------------------------------- */
    case IDEN:
      if ((fertig = von_ende) == 0)
      {
        /*
        ** Speicherplatz allokieren und Daten kopieren
        */
        if ((noe_neu = copy_noe(reg_von->noe_pos)) == NULL)
        {
          nomem();
          return 0;
        }
        noe_neu->next  = NULL;
        noe_neu->prev  = reg_nach->noe_pos;

        if (nach_ende)
          reg_nach->noe_beg = noe_neu;
        else
          reg_nach->noe_pos->next = noe_neu;

        reg_nach->noe_pos = noe_neu;
        reg_von->noe_pos  = reg_von->noe_pos->next;
      }
      break;
      /* -------------------------------------------------------------- */
    case VEREIN:
      if ((fertig = von_ende) == 0)
      {
        /*
        ** Speicherplatz allokieren und Daten kopieren
        */
        if ((noe_neu = copy_noe(reg_von->noe_pos)) == NULL)
        {
          nomem();
          return 0;
        }

        /*
        ** aktuelles Ereignis der von-Kette
        ** in die nach-Kette einfuegen
        */
        gefunden = 0;
        noe_pre  = NULL;

        while (!gefunden && reg_nach->noe_pos != NULL)
        {
          if ((gefunden =
                (reg_nach->noe_pos->time >= reg_von->noe_pos->time)) == 0)
          {
            noe_pre           = reg_nach->noe_pos;
            reg_nach->noe_pos = reg_nach->noe_pos->next;
          }
        }
        if (gefunden)             /* also nicht am Ende der nach-Kette */
        {
          /*
          ** Teste, ob in der nach-Kette schon ein Ereignis mit den
          ** Daten des einzufuegenden existiert
          */
          gefunden = 0;
          noe_pre  = reg_nach->noe_pos;

          while ((!gefunden) && (noe_pre != NULL))
            if ((gefunden = same_noe_4d(noe_pre, noe_neu)) == 0)
              if (noe_pre->time == reg_von->noe_pos->time)
                noe_pre = noe_pre->next;
              else
                noe_pre = NULL;

          if (gefunden)
          {
            /*
            ** Platz von noe_neu freigeben
            */
            free(noe_neu);
          }
          else
          {
            /*
            ** es existiert also noch kein solches Ereignis
            */

            noe_neu->prev           = reg_nach->noe_pos->prev;
            noe_neu->next           = reg_nach->noe_pos;
            reg_nach->noe_pos->prev = noe_neu;

            if (noe_neu->prev != NULL) /* mitten drinn */
              noe_neu->prev->next = noe_neu;
            else                         /* am Anfang der nach-Kette */
              reg_nach->noe_beg = noe_neu;
          }
        }
        else                             /* am Ende der Kette anfuegen */
        {
          noe_neu->next = NULL;
          noe_neu->prev = noe_pre;

          if (noe_pre != NULL)     /* wirklich anfuegen */
            noe_pre->next = noe_neu;
          else                      /* die nach-Kette war bisher leer */
            reg_nach->noe_beg = noe_neu;

          reg_nach->noe_pos = noe_neu;
        }

        reg_von->noe_pos = reg_von->noe_pos->next;
      }
      break;

      /* -------------------------------------------------------------- */

    case SCHNITT:
      if ((fertig = (von_ende || nach_ende)) == 0)
      {
        if (reg_von->noe_pos->time < reg_nach->noe_pos->time)     /* v<n */
          reg_von->noe_pos = reg_von->noe_pos->next;
        else
        {
          if (reg_von->noe_pos->time == reg_nach->noe_pos->time) /* v=n */
          {
            /*
            ** Falls mehrere Ereignisse der von-Kette diese time haben:
            ** Teste, ob eines dabei ist, das die Tonhoehe des
            ** aktuellen Ereignis der nach-Kette hat.
            */
            gefunden = 0;
            zu_weit  = 0;
            noe_pre  = reg_von->noe_pos;

            while ((!gefunden) && (!zu_weit) &&
                    (noe_pre != NULL))
            {
              if ((zu_weit = (noe_pre->time > reg_von->noe_pos->time)) == 0)
              {
                if ((gefunden = same_noe_4d(noe_pre, reg_nach->noe_pos)) == 0)
                  noe_pre = noe_pre->next;
              }
            }

            if (gefunden)
            {
              /*
              ** das aktuelle Ereignis der nach-Kette gehoert
              ** zur Schnittmenge
              */
              reg_nach->noe_pos = reg_nach->noe_pos->next;
            }
            else
            {
              /*
              ** es existiert in der von-Kette kein zu dem aktuellen
              ** Ereignis der nach-Kette passendes Ereignis
              */
              noe_pre           = reg_nach->noe_pos;
              reg_nach->noe_pos = reg_nach->noe_pos->next;
              del_noe (&(reg_nach->noe_beg),noe_pre);
            }
          }
          else                                               /* v>n */
          {
            /*
            ** das aktuelle Ereignis der nach-Kette kommt in
            ** der vor-Kette nicht vor --> loeschen
            */
            noe_pre           = reg_nach->noe_pos;
            reg_nach->noe_pos = reg_nach->noe_pos->next;
            del_noe (&(reg_nach->noe_beg),noe_pre);
          }
        }
      }
      else
      {
        if (!nach_ende)
        {
          /*
          ** Rest-Kette loeschen
          */
          while (reg_nach->noe_pos != NULL)
          {
            noe_pre           = reg_nach->noe_pos;
            reg_nach->noe_pos = reg_nach->noe_pos->next;
            del_noe (&(reg_nach->noe_beg),noe_pre);
          }
        }
      }
      break;

      /* -------------------------------------------------------------- */

    case DIFF:
      if ((fertig = von_ende) == 0)
      {
        /*
        ** falls das aktuelle Ereignis der von-Kette in der nach-Kette
        ** nicht existiert, wird es kopiert und an die temporaere
        ** Kette gehaengt.
        */
        if (!nach_ende)
        {
          if (reg_nach->noe_pos->time > reg_von->noe_pos->time)
          {
            kopieren = 1;
            weiter   = 1;
          }
          else
          {
            if (reg_nach->noe_pos->time < reg_von->noe_pos->time)
            {
              kopieren = 0;
              weiter   = 0;
              reg_nach->noe_pos = reg_nach->noe_pos->next;
            }
            else /* time ist gleich */
            {
              weiter   = 1;
              gefunden = 0;
              noe_pre  = reg_nach->noe_pos;

              while ((!gefunden) && (noe_pre != NULL))
              {
                if ((gefunden = (same_noe_4d(noe_pre, reg_von->noe_pos))) == 0)
                {
                  if (noe_pre->time == reg_von->noe_pos->time)
                    noe_pre = noe_pre->next;
                  else
                     noe_pre = NULL;
                }
              }

              kopieren = (!gefunden);
            }
          }
        }
        else
        {
          /*
          ** nach-Kette schon beendet, also auf jeden Fall kopieren
          */
          kopieren = 1;
          weiter   = 1;
        }

        if (kopieren)
        {
          if ((noe_neu = copy_noe(reg_von->noe_pos)) == NULL)
          {
            nomem();
            return 0;
          }
          noe_neu->next = NULL;
          noe_neu->prev = tmp_pos;

          if (tmp_beg != NULL)
            tmp_pos->next = noe_neu;
          else
            tmp_beg = noe_neu;

          tmp_pos = noe_neu;
        }
        if (weiter)
          reg_von->noe_pos = reg_von->noe_pos->next;
      }
      else
      {
        /*
        ** alte nach-Kette loeschen
        */
        reg_nach->noe_pos = reg_nach->noe_beg;
        while (reg_nach->noe_pos != NULL)
        {
          noe_pre = reg_nach->noe_pos;
          reg_nach->noe_pos = reg_nach->noe_pos->next;
          free(noe_pre);
        }
        /*
        ** Zeiger auf nach-Kette auf die neu erstellte
        ** temporaere Kette umbiegen.
        */
        reg_nach->noe_beg = tmp_beg;
        reg_nach->noe_pos = tmp_beg;
      }
      break;

      /* -------------------------------------------------------------- */
    }
  }while (!fertig);

  return (1);
}


/* ----------------------------------------------------------------------- */
/* back_reg()                                                              */
/* ----------------------------------------------------------------------- */

Aint back_reg(REG *reg, unsigned Aint time)
{
  NOTE_EVENT *noe_lst, *noe_vor, *noe_hin;
  Aint davor, dahinter, i;

  /*
  ** Test, ob Score noch leer ist:
  ** Dann laesst sich naemlich die ganze Register-Kette ohne
  ** Einsortierungen uebernehmen.
  */
  if (GLOB score.noe_beg == NULL)
  {
    GLOB score.noe_beg = reg->noe_beg;
    GLOB score.noe_pos = GLOB score.noe_beg;

    /*
    ** Transformation der Einsatzzeiten
    */
    while (GLOB score.noe_pos != NULL)
    {
      GLOB score.noe_pos->time += time - 1;
      GLOB score.noe_pos        = GLOB score.noe_pos->next;
    }
    GLOB score.noe_pos = GLOB score.noe_beg;

    /*
    ** Register soll nicht mehr auf die Ereignisse zeigen, die jetzt
    ** zum Score gehoeren
    */
    reg->noe_beg  = NULL;
    reg->noe_pos  = NULL;
    reg->time     = 1;
    return 1;
  }

  /*
  ** Hier ist der Score schon mit Ton-Ereignissen belegt
  **
  ** Alte Ton-Ereignisse im Score von
  ** t = reg->time bis t = reg->time + 70 loeschen
  */
  noe_vor  = NULL;
  noe_hin  = NULL;

  GLOB score.noe_pos = GLOB score.noe_beg;
  dahinter      = 0;

  while ((!dahinter) && (GLOB score.noe_pos != NULL))
  {
    davor    = (GLOB score.noe_pos->time < time     );
    dahinter = (GLOB score.noe_pos->time > time + 70);

    if (davor)
    {
      noe_vor       = GLOB score.noe_pos;
      GLOB score.noe_pos = GLOB score.noe_pos->next;
    }
    else
    {
      if (dahinter)
        noe_hin = GLOB score.noe_pos;
      else /* mitten drin */
      {
        /*
        ** dieses Ton-Ereignis freigeben
        */
        noe_lst       = GLOB score.noe_pos;
        GLOB score.noe_pos = GLOB score.noe_pos->next;
        free(noe_lst);
      }
    }
  }

  /*
  ** Ermittlung des letzten Ton-Ereignisses im Register zur Verkettung
  ** und Transformation der relativen Register-Zeiten 1 bis 71 in
  ** Score-Zeiten time bis time + 70.
  */
  reg->noe_pos = reg->noe_beg;
  i = 0;

  while (reg->noe_pos != NULL)
  {
    i++;
    reg->noe_pos->time += time - 1;
    noe_lst             = reg->noe_pos;
    reg->noe_pos        = reg->noe_pos->next;
  }

  /*
  ** printf("reg hat %d events\n",i);
  */

  if (reg->noe_beg == NULL)
  {
    /*
    ** wenn Register leer ist:
    ** nur "noe_vor" mit "noe_hin" verketten
    */
    if (noe_vor != NULL)
      noe_vor->next = noe_hin;
    else
      GLOB score.noe_beg = noe_hin;

    if (noe_hin != NULL)
      noe_hin->prev = noe_vor;
  }
  else
  {
    /*
    ** wenn reg nicht leer ist:
    ** die Ton-Ereignisse des Registers zwischen
    ** "noe_vor" und "noe_hin" einfuegen
    */
    if (noe_vor != NULL)
    {
      noe_vor->next      = reg->noe_beg;
      reg->noe_beg->prev = noe_vor;
    }
    else
      GLOB score.noe_beg = reg->noe_beg;

    if (noe_hin != NULL)
    {
      noe_lst->next = noe_hin;
      noe_hin->prev = noe_lst;
    }
  }

  /*
  ** Register wieder initialisieren (MEMORY LEAK?)
  */
  reg->noe_beg = NULL;
  reg->noe_pos = NULL;
  reg->time    = 1;

  return 1;
}


/* ----------------------------------------------------------------------- */

