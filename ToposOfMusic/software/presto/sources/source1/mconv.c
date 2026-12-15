/*
 * mconv.c: Konvertierung zwischen MIDI und Score
 *
 * $Log:	mconv.c,v $
 * Revision 14.12  92/06/23  00:35:52  marcel
 * NeXTified, so that it can be compiled on a NeXT
 * 
 * Revision 14.11  92/06/09  03:22:06  marcel
 * First revision with RCS IDs
 * 
 */

#ifndef	NORCSID
static char rcsid[] = "$Id: /home/marcel/Atari/Presto/RPresto/RCS/mconv.c,v 14.12 92/06/23 00:35:52 marcel Exp $";
#endif

#include "system.h"

#include "midi.h"
#include "musik.h"
#include "presto.h"
#include "mdz71.h"
#include "update.h"
#include "gisound.h"

#include "portab.h"
#include <aes.h>
#include <vdi.h>
#include <stdlib.h>
#include <string.h>
#include "ftools.h"
#include <limits.h>
#include "proto.h"

#include "global.h"

/*
** Anzahl 200stel-Sekunden, bis zu denen die Zeitskala bei Midifiles
** gerundet wird
*/
#define RUNDUNG 5


/* ----------------------------------------------------------------------- */
/* mtos_hoehe()                                                            */
/* ----------------------------------------------------------------------- */

unsigned char mtos_hoehe(unsigned char hoehe)
{
   /*
   ** [0..127] --> [1..71] mit (i) --> (i - 26)
   **
   ** Falls dadurch ein ung\"ultiger Wert entsteht, wird 0 eingesetzt
   **
   ** Vorheriger Zustand: siehe stom_hoehe
   */
   hoehe -= 26;
   if (hoehe < 1 || hoehe > 71)
     return 0;
   else
     return hoehe;
}


/* ----------------------------------------------------------------------- */
/* mtos_laut()                                                             */
/* ----------------------------------------------------------------------- */

unsigned char mtos_laut(unsigned char laut)
{
  Aint val;

  /*
  ** [0..127] --> [GLOB keyboard.ppp..GLOB keyboard.fff] e [1..71]
  */
  val  = ((Aint)(laut & 0x7f) * (GLOB keyboard.fff - GLOB keyboard.ppp))
          / 127 + GLOB keyboard.ppp;
  /*
  ** laut hat 0x80 hinzugeodert, falls es ein Mausevent ist
  **
  ** val  = (double)laut / 127.0 ;
  ** val *= (double)(GLOB keyboard.fff - GLOB keyboard.ppp);
  ** val += (double)GLOB keyboard.ppp;
  */
  return (unsigned char) val;
}

/* ----------------------------------------------------------------------- */
/* mtos_sound()                                                            */
/* Sucht zu einem bestimmten Midikanal eine noch freie Ikonennummer        */
/* R\"uckgabe: 0: nicht gefunden; 1..16: freies Ikon                       */
/* ACHTUNG: Greift \"uber GLOB score.pee_pos zu!!!!!!!!                    */
/* ----------------------------------------------------------------------- */

unsigned char mtos_sound(unsigned char channel)
{
  Aint i, j;

  /*
  ** [0..15] -> [1..16]
  */
  channel++;

  /*
  ** Existiert schon ein Eintrag in der Tabelle?
  */
  for (i = 0; i < 16; i++)
  {
    if (GLOB msoundtable[i] == channel)
      return i + 1;
  }

  /*
  ** Nein, dann versuche einen zu erzeugen
  */
  for (i = 0; i < 16; i++)
  {
    if (GLOB score.enabled[i] && GLOB msoundtable[i] == 0)
    {
      GLOB msoundtable[i] = channel;

      /*
      ** Evt. Programmnummer eines weiteren Ikons desselben Kanals
      ** holen (geh\"orte eigentlich nicht hierhin, aber es l\"asst
      ** sich nicht anderswo l\"osen, da sp\"ater vielleicht schon
      ** Programchanges zu diesem Kanal durchgef\"uhrt worden sind)
      */
      GLOB score.pee_pos->chan[i] = channel;
      for (j = 0; j < 16; j++)
      {
        if (GLOB score.pee_pos->chan[j] == channel)
          GLOB score.pee_pos->prog[i] = GLOB score.pee_pos->prog[j];
      }
      return i + 1;
    }
  }
  
  /*
  ** Kein freier Eintrag mehr...
  */
  return 0;
}

/* ----------------------------------------------------------------------- */
/* mtos_key(): midi to score converter for keyboard input queue            */
/* kbd ist ein Flag, ob das Ganze vom Keyboard (TRUE) oder aus einem       */
/* Midifile (FALSE) kommt.                                                 */
/* ----------------------------------------------------------------------- */

Aint mtos_key(Aint timemap, Aint kbd)
{
   REC_EVENT             *mii_neu;
   NOTE_EVENT            *lookback;
   NOTE_EVENT            *key_neu, *noe_pos;
   Aint                   gefunden;
   unsigned char         hoehe, sound;
   long			 delta = 0, time, lasttime = -1;
   Aint                   keytime, lastkeytime = -1;
   Aint			lastmouse = 0; /* Letzte Scorezeit mit Mausevent */
   bool			killed = FALSE;

   /*
   ** wenn noetig, Keyboard-Input-Kette freigeben
   */
   noe_pos = GLOB key.noe_beg;

   while (noe_pos != NULL)
   {
     key_neu = noe_pos;
     noe_pos = noe_pos->next;
     free(key_neu);
   }

   /*
   ** Keyboard-Input-Score-Event-Kette initialisieren
   */
   GLOB key.noe_beg = GLOB key.noe_pos = NULL;
   noe_pos = NULL;

   /*
   ** Platz fuer ersten Score-Event anfordern
   */
   if ((key_neu = (NOTE_EVENT *)malloc(sizeof(NOTE_EVENT))) == NULL)
   {
     nomem();
     return 0;
   }


   /*
   ** Position auf Beginn der MIDI-Kette setzen
   */
   GLOB midi.ree_pos = GLOB midi.ree_beg;

   /*
   ** Schleife ueber die MIDI-Events
   */
   while (GLOB midi.ree_pos != NULL)
      {
         keytime = mtos_time(GLOB midi.ree_pos->time + delta, timemap);
         /* Reicht es hinten ueber die Gl. Score hinaus? -> Abbrechen */
         if (keytime == 0)
           break;
         
	 /*
	 ** Timemap anpassen
	 */
         time = mt_stom_time(keytime, timemap,
                             kbd ? GLOB score.sound :
                              mtos_sound(GLOB midi.ree_pos->dat[0] & 0x0f))
              - GLOB realt_offset;
         if (!kbd && keytime != lastkeytime && keytime > 1 && keytime < 11359)
         {
           long rund;

           if (lasttime - time > 16 * RUNDUNG)
             rund = (lasttime - time) / 16;
           else
             rund = RUNDUNG;
           
           if (time > GLOB midi.ree_pos->time + delta)
           {
             if (time < GLOB midi.ree_pos->time + delta + rund)
             {
               delta = (signed long)((time - GLOB midi.ree_pos->time) + 3*delta) / 4;
/*		delta = time - GLOB midi.ree_pos->time; */
             }
             else
               delta++;
           }

           if (time < GLOB midi.ree_pos->time + delta)
           {
             if (time > GLOB midi.ree_pos->time + delta - rund)
             {
               /* doppelter Vorzeichenwechsel, damit gegen 0 gerundet wird */
               delta = (signed long)((time - GLOB midi.ree_pos->time) + 3*delta) / 4;
/*		delta = time - GLOB midi.ree_pos->time; */
             }
             else
               delta--;
           }
         }
         lasttime = time;

      /*
      ** Test, ob Note-on event und Test der velocity
      */
      if (MESSTAT(GLOB midi.ree_pos->dat[0], FIRSTBYTE) == NOTEON
          && GLOB midi.ree_pos->dat[2] != 0)
         {
         /* note-on mit velocity > 0 */

         /* Evt. delta geaendert */
         key_neu->time = mtos_time(GLOB midi.ree_pos->time + delta, timemap);

         if (kbd)
           key_neu->sound = GLOB score.sound;
         else
           key_neu->sound = mtos_sound(GLOB midi.ree_pos->dat[0] & 0x0f);

         /*
         ** Tohh\"ohe bestimmen
         */
         key_neu->hoehe = mtos_hoehe(GLOB midi.ree_pos->dat[1]);
         key_neu->laut  = mtos_laut(GLOB midi.ree_pos->dat[2]);
         
         /*
         ** G\"ultige Tonh\"ohe/Kanalnummer eingelesen?
         ** Zu nahe aufeinanderfolgende Mausevents (gleiche Scorezeit)
         ** werden auch uebersprungen
         */
         if (key_neu->laut != 0 && key_neu->sound != 0
             && key_neu->time != 0)
         {
           /* Soll dieser Mausevent uebersprungen werden? */
           if (((GLOB midi.ree_pos->dat[2] & 0x80) != 0 && key_neu->time == lastmouse))
             killed = TRUE;
           else
           {
             /* Ein Maus-NOTEON-event? Setze lastmouse! */
             if ((GLOB midi.ree_pos->dat[2] & 0x80) != 0
              && (GLOB midi.ree_pos->dat[0] & 0xf0) == NOTEON
              && (GLOB midi.ree_pos->dat[0] & 0x7f) != 0)
               lastmouse = key_neu->time;
           
             key_neu->dauer = 0; /* Default-Wert, kann erst richtig bestimmt */
                                 /* werden, wenn die zugehoerige OFF-message */
                                 /* dekodiert wird.                          */
                                 /* Wird spaeter auf mindestens 1 gesetzt    */
             key_neu->flag = kbd;/* Keyboard-Input-Flag */

             /*
             ** Vorw\"arts- und R\"uckw\"arts-Verkettung
             ** bzw Initialisierung der Kette
             */
             if (GLOB key.noe_beg == NULL)
             {
               GLOB key.noe_beg = key_neu;
               key_neu->prev    = NULL;
             }
             else
             {
               noe_pos->next = key_neu;
               key_neu->prev = noe_pos;
             }

             key_neu->next = NULL;
             noe_pos       = key_neu;

             /*
             ** Platz fuer neuen Score-Event anfordern
             */
             if ((key_neu = (NOTE_EVENT *)malloc(sizeof(NOTE_EVENT))) == NULL)
             {
               nomem();
               /*
               ** Freigegebene Kettenglieder nicht nochmals freizugeben
               ** versuchen!!!!
               */
               GLOB midi.ree_beg = GLOB midi.ree_pos;
               return 0;
             }
           }
         }
      }
      else
      {
         /*
         ** note-off bzw note-on mit velocity == 0
         */
         lookback = noe_pos;

         /*
         ** Suche nach dem zugeh\"origen note-on-event:
         ** Das ist r\"uckwarts der n\"achstliegende event
         ** gleichen channels und gleicher Tonh\"ohe.
         **
         ** Da der channel bei der Umwandlung vom Keyboard
         ** ignoriert wird, wird dort nur nach gleicher
         ** Tonh\"ohe getestet.
         */
         hoehe = mtos_hoehe(GLOB midi.ree_pos->dat[1]);
         if (hoehe != 0)
         {
           if (kbd)
             sound = GLOB score.sound;
           else
             sound = mtos_sound(GLOB midi.ree_pos->dat[0] & 0x0f);

           gefunden = 0;
           /* Wurde vorhin ein Maus-NOTEON-event gekillt?
           ** Dann den dazugehoerigen OFF-Event auch killen
           ** (nur einen Nachfolger killen!)
           ** funktioniert nicht 100%ig
           */
           if (killed && (GLOB midi.ree_pos->dat[2] & 0x80) != 0)
             killed = FALSE;
           else
           {
             while (!gefunden && lookback != NULL)
             {
               gefunden = (lookback->hoehe == hoehe)
                          && (lookback->sound == sound)
                          && (lookback->dauer == 0);
  
               if (!gefunden) /* weiter zur\"uck */
                 lookback = lookback->prev;
             }
           }

           if (gefunden)
           {
             /*
             ** Ton-Dauer eintragen. Sie muss im Intervall [1..71] liegen.
             */
             lookback->dauer = mtos_time(GLOB midi.ree_pos->time + delta, timemap)
                               - lookback->time;

             if (lookback->dauer <  1)
               lookback->dauer = 1;
             else
               if (lookback->dauer > 71)
                 lookback->dauer = 71;
           }
        }
      }

      /*
      ** weiter in der MIDI-Kette und alten Platz freigeben
      */
      mii_neu = GLOB midi.ree_pos->next;
      free(GLOB midi.ree_pos);
      GLOB midi.ree_pos = mii_neu;
      }

   /*
   ** MIDI-Datenstruktur wieder initialisieren
   ** und alle MIDI-Daten, die schon jetzt auf
   ** dem Eingabe-Puffer stehen, konsumieren.
   */
   GLOB midi.ree_beg = GLOB midi.ree_pos = NULL;

   /*
   ** \"Uberz\"ahlig allozierter Buffer freigeben
   */
   free(key_neu);

   /*
   ** Alle Null-Laengen auf 1 setzen (sollten eigentlich kaum welche sein...)
   */
   noe_pos = GLOB key.noe_beg;
   while (noe_pos != NULL)
   {
     if (noe_pos->dauer == 0)
       noe_pos->dauer = 1;
     noe_pos = noe_pos->next;
   }

   clear_midi();

   return 1;
}


/* ----------------------------------------------------------------------- */
/* stom_hoehe()                                                            */
/* ----------------------------------------------------------------------- */

unsigned char stom_hoehe(unsigned char hoehe)
{
  /*
  ** [1..71] --> [1 + GLOB keyboard.transpose .. 71 + GLOB keyboard.transpos] e [0..127]
  */
  return hoehe + 26;
}


/* ----------------------------------------------------------------------- */
/* stom_laut()                                                             */
/* ----------------------------------------------------------------------- */

unsigned char stom_laut(unsigned char laut)
{
  /*
  ** [1..71] --> [1..127]
  */
  return (char) ((Aint) laut - 1) * 127 / 71 + 1;
}


/* ----------------------------------------------------------------------- */
/*  stom_sound                                                             */
/* ----------------------------------------------------------------------- */

unsigned char stom_sound(unsigned char sound)
{
  /*
  ** [1..8] --> [0..7]
  */
  return sound - 1;
}


/* ----------------------------------------------------------------------- */
/* stom_noe_queue() score to midi converter for any note event queue       */
/* ----------------------------------------------------------------------- */

bool stom_noe_queue(PERF_EVENT *pee_beg, NOTE_EVENT *noe_beg,
		    unsigned Aint lasttime, unsigned Aint t_offset,
		    Aint timemap)
{
  PERF_EVENT *pee_pos;
  NOTE_EVENT *noe_pos;
  PLAY_EVENT *mon_neu, *mof_neu, *mon_lst, *mio_pre;
  unsigned Aint t_on, t_off;
  Aint gefunden, fertig, i, chan, sound;
  unsigned char hoehe;

  /*
  ** Performancezeit initialisieren
  */
  pee_pos = pee_beg;

  /*
  ** Wenn midi-out-Kette schon existiert, dann zuerst diesen
  ** Speicherplatz freigeben
  */
  GLOB midi.ple_pos = GLOB midi.ple_beg;

  while (GLOB midi.ple_pos != NULL)
  {
    mio_pre           = GLOB midi.ple_pos;
    GLOB midi.ple_pos = GLOB midi.ple_pos->next;
    free(mio_pre);
  }

  /*
  ** GLOB midi-out-Kette initialisieren
  */
  GLOB midi.ple_beg = NULL;
  GLOB midi.ple_pos = NULL;
  mon_lst      = GLOB midi.ple_beg;

  i       = 0;
  noe_pos = noe_beg;
  fertig  = 0;

  while (!fertig && noe_pos != NULL)
  {
    fertig = (noe_pos->time > lasttime);
    if (!fertig)
    {
      /*
      ** Zugehoerige Performance suchen
      */
      while (pee_pos->next != NULL && pee_pos->next->time < (noe_pos->time + t_offset))
        pee_pos = pee_pos->next;

      /*
      ** Soll die Note \"uberhaupt gespielt werden?
      */
      sound = noe_pos->sound - 1;
      chan = pee_pos->chan[sound];
      if (chan != 0)
#ifdef JUNIOR
        hoehe = stom_hoehe(noe_pos->hoehe);
#else
        hoehe = dm_stom_hoehe(chan, pee_pos->prog[sound], noe_pos->hoehe);
#endif
      if (GLOB score.enabled[sound] && chan != 0 && hoehe <= 127)
      {
        /*
        ** Speicherplatz fuer note-on- und note-off-event holen
        */
        mon_neu = (PLAY_EVENT *)malloc(sizeof(PLAY_EVENT));
        mof_neu = (PLAY_EVENT *)malloc(sizeof(PLAY_EVENT));

        if (mon_neu == NULL || mof_neu == NULL)
        {
          nomem();
          return 0;
        }

        /*
        ** neue structs fuellen
        */
        t_on  = noe_pos->time + t_offset;
        if (t_on  > 11360)
          t_on  = 11360;
        t_off = t_on + noe_pos->dauer;
        if (t_off > 11360)
          t_off = 11360;

        i++;
        mon_neu->time = mt_stom_time(t_on, timemap, sound);
        mon_neu->anz  = 3;
        mon_neu->dat[0] = NOTEON | (chan - 1);
        mon_neu->dat[1] = hoehe;
        mon_neu->dat[2] = stom_laut(noe_pos->laut);
        i++;
        mof_neu->time = mt_stom_time(t_off, timemap, sound);
        mof_neu->anz  = 3;
        mof_neu->dat[0] = NOTEOFF | (chan - 1);
        mof_neu->dat[1] = mon_neu->dat[1];
        mof_neu->dat[2] = mon_neu->dat[2];
	/* Fuer Rueckwaertsspielen bei SMPTE */

        /*
        ** Verkettung in chronologischer Reihenfolge
        */
        if (mon_lst != NULL) /* mitten in der Kette */
        {
          mio_pre           = mon_lst;
          GLOB midi.ple_pos = mon_lst->next;

          /*
          ** Suche ab letzer note-on message nach zeitlich richtigem
          ** Platz fuer neue note-on message
          */
          gefunden = FALSE;

	  /*
	  ** Bei mehreren Tempokurven kommen die Events nicht unbedingt
	  ** in ihrer natuerlichen Reihenfolge. Falls es ruecklaeufig
	  ** ist, wird hier die Suche einfach wieder von Anfang her
	  ** aufgenommen. DIES IST NICHT DIE ZEITLICH OPTIMALE LOESUNG!!
	  */
	  if (GLOB midi.ple_pos == NULL)
	    GLOB midi.ple_pos = GLOB midi.ple_beg;
	  /* Suche bis zu einem Event vor der gesuchten Zeit */
	  if (GLOB midi.ple_pos != NULL
	   && GLOB midi.ple_pos->time > mon_neu->time)
	  {
	    /** Ergibt evt. die spezielle Kennung
	     **   gefunden = TRUE, ple_pos = NULL
	     */
	    gefunden = TRUE;
	    mio_pre = NULL;
	    while (GLOB midi.ple_pos != NULL
	        && GLOB midi.ple_pos->time > mon_neu->time)
	      GLOB midi.ple_pos = GLOB midi.ple_pos->prev; 
	  }
	  
          while (GLOB midi.ple_pos != NULL)
          {
            if (GLOB midi.ple_pos->time > mon_neu->time)
            {
              gefunden = TRUE;
              break;
            }
            else
            {
              mio_pre           = GLOB midi.ple_pos;
              GLOB midi.ple_pos = GLOB midi.ple_pos->next;
            }
          }
          if (gefunden)
          {
            /*
            ** neue note-on message zwischen pre und pos einfuegen
            */
            mon_neu->prev       = mio_pre;
            if (mio_pre != NULL)
            {
              mio_pre->next      = mon_neu;
              mon_neu->next      = GLOB midi.ple_pos;
              GLOB midi.ple_pos->prev = mon_neu;
            }
            else
            {
              /* Spezielle Kennung: zuvorderst einfuegen */
              mon_neu->next	  = GLOB midi.ple_beg;
              GLOB midi.ple_beg   = mon_neu;
              GLOB midi.ple_pos   = mon_neu;
            }
            mio_pre            = mon_neu;

            /*
            ** Suche ab neuer note-on message nach zeitlich
            ** richtiger Position fuer neue note-off message
            */
            gefunden = FALSE;

            while (GLOB midi.ple_pos != NULL)
              if (GLOB midi.ple_pos->time < mof_neu->time)
              {
                mio_pre      = GLOB midi.ple_pos;
                GLOB midi.ple_pos = GLOB midi.ple_pos->next;
              }
              else
              {
                gefunden = TRUE;
                break;
              }

            if (gefunden)
            {
              /*
              ** neue note-off message zwischen pre und pos einfuegen
              */
              mio_pre->next      = mof_neu;
              mof_neu->next      = GLOB midi.ple_pos;
              mof_neu->prev      = mio_pre;
              GLOB midi.ple_pos->prev = mof_neu;
            }
            else
            {
              /*
              ** neue note-off message nach pre anfuegen
              */
              mio_pre->next = mof_neu;
              mof_neu->next = NULL;
              mof_neu->prev = mio_pre;
            }
          }
          else
          {
            /*
            ** neue note-on message nach pre anfuegen
            ** und neue note-off message gleich dahinter anfuegen
            */
            mio_pre->next = mon_neu;
            mon_neu->next = mof_neu;
            mon_neu->prev = mio_pre;
            mof_neu->next = NULL;
            mof_neu->prev = mon_neu;
          }
        }
        else
        {
          /*
          ** Kette eroeffnen
          */
          mon_neu->next = mof_neu;
          mon_neu->prev = NULL;
          mof_neu->next = NULL;
          mof_neu->prev = mon_neu;
          GLOB midi.ple_beg  = mon_neu;
          GLOB midi.ple_pos  = mof_neu;
        }

        /*
        ** Zeiger auf die letzte note-on message aktualisieren
        */
        mon_lst = mon_neu;
      }

      /*
      ** weiter zum naechsten score event
      */
      noe_pos = noe_pos->next;
    }
  }

  /*
  ** printf("%d midi messages created.\n", i);
  */

  return TRUE;
}

/* ----------------------------------------------------------------------- */
/* stom_takt() generiert die Klickliste f\"ur den Monitorlautsprecher        */
/* ----------------------------------------------------------------------- */

Aint stom_takt(Aint time, Aint last, Aint timemap, Aint algorithmus)
{
  TAKT_EVENT *tae_pos, *tae_pre;
  METR_EVENT *met_pos, *met_pre;
  NOTE_EVENT *noe_pos;
  unsigned Aint acttime, endtime, lasttime, x;
  Aint dx, dy;
  long prevreal, nowreal;

  /*
  ** Nun die Kette l\"oschen
  */
  met_pos = GLOB midi.met_beg;
  while (met_pos != NULL)
  {
    met_pre = met_pos;
    met_pos = met_pos->next;
    free(met_pre);
  }
  GLOB midi.met_beg = GLOB midi.met_pos = met_pre = NULL;

  /*
  ** Muss das Metronom \"uberhaupt generiert werden?
  */
  if (!GLOB score.metronom)
    return 1;

  /*
  ** Default...
  */
  lasttime = time + 568;
  
  /* Unn\"otig, aber so motzt der Compiler nicht mehr... */
  nowreal = 0.0;

  /*
  ** Suche letzte Note vor einem Leerraum >= 568 Einsatzzeiten
  */
  noe_pos = GLOB score.noe_beg;
  while (noe_pos != NULL && noe_pos->time < time)
    noe_pos = noe_pos->next;

  /*
  ** Suche nach dem Zwischenraum oder dem Ende
  */
  while (noe_pos != NULL && noe_pos->time < lasttime
         && noe_pos->time < GLOB ende)
  {
    lasttime = noe_pos->time + 568;
    noe_pos = noe_pos->next;
  }

  if (lasttime >= 11360 - 71)
    lasttime = 11360 - 71 -1;

  /*
  ** Auch wenn "last" angegeben ist, h\"ochstens bis "lasttime" spielen
  */
  if (!algorithmus)
  {
    if (last > lasttime)
      last = lasttime;
  }
  else
  {
    /* Mindestens bis last spielen */
    if (lasttime < last)
      lasttime = last;
  }

  /*
  ** So, jetzt wird es endlich erzeugt!
  */
  tae_pos = GLOB score.tae_beg;
  tae_pre = NULL;
  while (tae_pos != NULL && tae_pos->time <= time)
  {
    tae_pre = tae_pos;
    tae_pos = tae_pos->next;
  }
  acttime = time;
  do{
    /*
    ** Wahrscheinlich bis zum Ende
    */
    endtime = lasttime;

    /*
    ** Vermutung war falsch, es folgt vorher noch ein neuer Takt
    */
    if (tae_pos != NULL && tae_pos->time < endtime)
      endtime = tae_pos->time;
    if (tae_pre->aufloesung != 0)
    {
      for (x = acttime; x < endtime; x++)
      {
        if ((x - tae_pre->time) % tae_pre->aufloesung == 0)
        {
          if ((met_pos = malloc(sizeof(METR_EVENT))) == NULL)
          {
            nomem();
            return 0;
          }
          /*
          ** Einh\"angen
          */
          prevreal = nowreal;
          nowreal = mt_stom_time(x, timemap, -1);
          met_pos->time = nowreal;
          met_pos->next = NULL;
          met_pos->prev = met_pre;
          if (met_pre != NULL)
            met_pre->next = met_pos;
          else
            GLOB midi.met_beg = GLOB midi.met_pos = met_pos;
          
          /*
          ** Sounddaten eintrage
          */
          if (((x - tae_pre->time) / tae_pre->aufloesung) % tae_pre->zaehler)
            met_pos->dat[0] = TIEFPIEPS;
          else
            met_pos->dat[0] = HOCHPIEPS;
          met_pos->dat[1] = HUELLKURVE;
          met_pos->inc1 = met_pos->inc2 = met_pos->g = 0;
          if (met_pre != NULL)
          {
            dy = (Aint) (nowreal - prevreal);
            dx = 96 / tae_pre->nenner;
            met_pre->inc1 = 2 * dy;
            met_pre->inc2 = 2 * (dy - dx);
            met_pre->g    = 2 * dy - dx;
          }
          met_pre = met_pos;
        }
      }
    }
    tae_pre = tae_pos;
    if (tae_pos != NULL)
    {
      acttime = tae_pos->time;
      tae_pos = tae_pos->next;
    }
  }while (tae_pre != NULL && acttime < lasttime);
  return 1;
}


/* ----------------------------------------------------------------------- */
/* stom_curstime() berechnet die Cursorzeiten                              */
/* ----------------------------------------------------------------------- */

Aint stom_curstime(Aint scale, Aint a, Aint e)
{
  Aint i, va;

  GLOB curstime[0] = 1;
  GLOB cursstart = a;

  for (i = 1; i < NCURS*568+2; curstime[i++] = 0)
    ; /* l\"oschen */

  if (scale == 0)
    return 1;

  a = a - scale + 1;
  e = e - scale + 1;

  if (a >= NCURS*568)
    return 1;
  if (e <= 0)
    return 1;

  if (a <= 0)
    a = 1;
  if (e >= NCURS*568)
    e = NCURS*568;

  /* Virtuelle Screens fuellen */
  va = scale + 568;
  i = 1;
  GLOB hidden.fd_addr = hiddenbuf;
  memset(hiddenbuf, 0, sizeof(hiddenbuf));
  while (scale + e >= va)
  {
    b_update(BVSCORE, va);
    (char *)GLOB hidden.fd_addr += (568 + 8)/8; /* in Bytes */
    va += 568;
    i++;
  }
  GLOB hidden.fd_addr = hiddenbuf;

  i = 0;
  while (i < a)
    GLOB curstime[i++] = 0;
  while (i < e)
    GLOB curstime[i++] = mt_stom_time(i + scale - 1, TRUE, -1);
  GLOB curstime[i] = 0;

  return 1;
}


/* ----------------------------------------------------------------------- */

