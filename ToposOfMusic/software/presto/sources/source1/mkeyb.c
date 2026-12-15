/*
 * mkeyb.c : Keyboard-Input und -Output
 *
 * $Log:	mkeyb.c,v $
 * Revision 14.11  92/06/09  03:22:14  marcel
 * First revision with RCS IDs
 * 
 */

#ifndef	NORCSID
static char rcsid[] = "$Id: /home/marcel/Atari/Presto/RPresto/RCS/mkeyb.c,v 14.11 92/06/09 03:22:14 marcel Exp $";
#endif

#include "system.h"

#include "midi.h"
#include "musik.h"
#include "update.h"
#include "mdz71.h"

#include "presto.h"
#include "portab.h"
#include "ftools.h"
#include <stdlib.h>
#include <aes.h>
#include <vdi.h>
#include <tos.h>
#include <linea.h>
#include "proto.h"

#include "timemap.h"
#include "global.h"


#define	SKIP		100	/* 0.5 Sekunden */
#define	IDLETIME	100	/* 0.5 Sekunden */

static REC_EVENT *mii_neu;
static Aint curspos = 0;


void o_oneplay(noe_pos)
NOTE_EVENT *noe_pos;
{
  char dat[3];
  char chan, prog;
  long ssp;

  if (GLOB playuntil != 0L)
  {
    GLOB playuntil = 0L; /* Disable Interrupt */
    Midiws(2, GLOB playing);
  }
  if (GLOB autoplay && noe_pos != NULL)
  {
    chan = GLOB e_perform.chan[noe_pos->sound - 1];
    prog = GLOB e_perform.prog[noe_pos->sound - 1];
    if (GLOB score.enabled[noe_pos->sound - 1] && chan != 0)
    {
      dat[0] = PROGCHNG + chan - 1;
      dat[1] = prog - 1;
      Midiws(1, dat);

      dat[0] = NOTEON + chan - 1;
      GLOB playing[0] = NOTEOFF + chan - 1;
#ifdef JUNIOR
      dat[1] = GLOB playing[1] = stom_hoehe(noe_pos->hoehe);
#else
      dat[1] = GLOB playing[1] = dm_stom_hoehe(chan, prog, noe_pos->hoehe);
#endif
      dat[2] = stom_laut(noe_pos->laut);
      GLOB playing[2] = 0x40;
      Midiws(2, dat);
      ssp = Super(NULL);
      GLOB playuntil = vbclock() + 100; /* Dauer: 1/2 s */
      Super((void *)ssp);
    }
  }
}

/* ----------------------------------------------------------------------- */
/* MIDI-Basis-Funktionen                                                   */
/* ----------------------------------------------------------------------- */

char get_midi()
{
  Aint  t;

  t = 0;
  while( !Bconstat(3) && t++ < TIMEOUT);
  if (Bconstat(3))
    return (char)Bconin(3);
  else
    return 0;
}


void clear_inprogress()
{
  Aint channel, sound;

  for (channel = 0; channel < 16; channel++)
    for (sound = 0; sound < 128; sound++)
      GLOB inprogress[channel][sound] = 0;
}


/* ----------------------------------------------------------------------- */
/* clear_midi()                                                            */
/* MIDI-Eingabe-Datenpuffer leeren.                                        */
/* Wenn ein MIDI-Empfaenger undefinierte Daten empfangen hat, koennen alle */
/* noch aktiven Toene mit clear_midi() auf dem entsprechende Kanal ge-     */
/* loescht werden                                                          */
/* ----------------------------------------------------------------------- */

void clear_midi()
{
  char dat[3];
  Aint  channel;
  Aint  sound;

  /*
  * Eingabe-Puffer leeren
  */
  while (Bconstat(3))
    Bconin(3);

  o_oneplay(NULL); /* Einzelnote ausschalten */

  for (channel = 0; channel < 16; channel++)
    for (sound = 0; sound < 128; sound++)
      while (GLOB inprogress[channel][sound] > 0)
      {
        dat[0] = NOTEOFF | channel;
        dat[1] = sound;
        dat[2] = 0;
        Midiws(2, dat);
        GLOB inprogress[channel][sound]--;
      }
}


/* ----------------------------------------------------------------------- */
/* scan_tri() dekodiert MIDI-Daten und schreibt sie in den angegebenen     */
/*            MIDI_EVENT-struct. Es werden nur bis zu drei Bytes zu einer  */
/*            message zusammengefasst, d.h.: system-exclusiv-messages      */
/*            werden unterdrueckt. "modus" bestimmt, ob die Daten von der  */
/*            Schnittstelle, oder aus dem Speicher gelesen werden und      */
/*            "message" bestimmt, welche messages registriert werden.      */
/* ----------------------------------------------------------------------- */


long scan_tri(mid_ev, message)
REC_EVENT *mid_ev;
long message;
{
  Aint    dat2_schon_da;

  mid_ev->dat[0] = get_midi();
  if (STATUSBYTE(mid_ev->dat[0]))
  {
    /*
     * Statusbyte empfangen --> Datenbytes abholen und
     * neuen Scanner-Status setzen.
     */
    dat2_schon_da = 0;

    GLOB status = MESSTAT(mid_ev->dat[0], FIRSTBYTE);
  }
  else				/* Datenbyte */
  {
    /*
     * Datenbyte empfangen --> falls Scanner-Status != NULL, wird
     * es als erstes Datum zu diesem Status interpretiert.
     */
    dat2_schon_da = 1;

    if (GLOB status != 0)
    {
      /*
       * in die neue Struktur das alte Status-Byte eintragen
       */
      mid_ev->dat[1] = mid_ev->dat[0];
      mid_ev->dat[0] = GLOB status;
    }
    else
    {
      /*
       * GLOB midi error
       **
       * Wird neuerdings ignoriert
       **
       * v_show_c(vdi_hand, 1);
       * graf_mouse(ARROW, NULL);
       * form_alert(1, "[1][MIDI-Fehler beim Empfang!][  OK  ]");
       * graf_mouse(HOURGLASS, NULL);
       */
      mid_ev->anz = 0;
      return 0;
    }
  }

  switch (GLOB status)
  {
    /* channel voice messages */
  case NOTEOFF:
    if (!dat2_schon_da)
      mid_ev->dat[1] = get_midi();
    mid_ev->dat[2] = get_midi();
    mid_ev->anz  = 3;
    return message & XNOTEOFF;
  case NOTEON:
    if (!dat2_schon_da)
      mid_ev->dat[1] = get_midi();
    mid_ev->dat[2] = get_midi();
    mid_ev->anz  = 3;
    return message & XNOTEON;
  case POLYPRES:
    if (!dat2_schon_da)
      mid_ev->dat[1] = get_midi();
    mid_ev->dat[2] = get_midi();
    mid_ev->anz  = 3;
    return message & XPOLYPRES;
  case CNTRCHNG:
    if (!dat2_schon_da)
      mid_ev->dat[1] = get_midi();
    mid_ev->dat[2] = get_midi();
    mid_ev->anz  = 3;
    if (CHNMOD(mid_ev->dat[1]))
    {
      /* channel mode message */
      switch(MESSTAT(mid_ev->dat[1], SECNDBYTE))
      {
      case LOCLCNTR:
	return message & XLOCLCNTR;
      case ALLNOFF:
	return message & XALLNOFF;
      case OMNIOFF:
	return message & XOMNIOFF;
      case OMNION:
	return message & XOMNION;
      case MONOON:
	return message & XMONOON;
      case POLYON:
	return message & XPOLYON;
      default:
	/* wrong channel mode message */
	return message & 0;
      }
    }
    else
    {
      /* channel voice message */
      return message & XCNTRCHNG;
    }
  case PROGCHNG:
    if (!dat2_schon_da)
      mid_ev->dat[1] = get_midi();
    mid_ev->anz  = 2;
    return message & XPROGCHNG;
  case CHANPRES:
    if (!dat2_schon_da)
      mid_ev->dat[1] = get_midi();
    mid_ev->anz  = 2;
    return message & XCHANPRES;
  case PITCCHNG:
    if (!dat2_schon_da)
      mid_ev->dat[1] = get_midi();
    mid_ev->dat[2] = get_midi();
    mid_ev->anz  = 3;
    return message & XPITCCHNG;
    /* system messages */
  case SONGPOS:
    if (!dat2_schon_da)
      mid_ev->dat[1] = get_midi();
    mid_ev->dat[2] = get_midi();
    mid_ev->anz  = 3;
    return message & XSONGPOS;
  case SONGSEL:
    if (!dat2_schon_da)
      mid_ev->dat[1] = get_midi();
    mid_ev->anz  = 2;
    return message & XSONGSEL;
  case TUNEREQ:
    mid_ev->anz  = 1;
    return message & XTUNEREQ;
  case EOX:
    mid_ev->anz  = 1;
    return message & XEOX;

    /* real time messages */

  case TIMECLCK:
    mid_ev->anz  = 1;
    return message & XTIMECLCK;
  case START:
    mid_ev->anz  = 1;
    return message & XSTART;
  case CONTSTRT:
    mid_ev->anz  = 1;
    return message & XCONTSTRT;
  case STOP:
    mid_ev->anz  = 1;
    return message & XSTOP;
  case ACTSEN:
    mid_ev->anz  = 1;
    return message & XACTSEN;
  case SYSRES:
    mid_ev->anz  = 1;
    return message & XSYSRES;

    /* system exclusiv messages */

  case SYSEXC:
    if (!dat2_schon_da)
      mid_ev->dat[1] = get_midi();
    do{
      mid_ev->dat[1] = get_midi();
    }while (MESSTAT(mid_ev->dat[1], SECNDBYTE) != EOX);
    mid_ev->anz  = 2;
    return message & 0;

    /* wrong message */
  default:
    return message & 0;
  }
}


static Aint enqueue(void)
{
  /*
  * neue message in die Event-Kette einfuegen
  * bzw neue Kette anlegen, falls Kette bisher leer
  */
  if (GLOB midi.ree_beg == NULL)
    GLOB midi.ree_beg       = mii_neu;
  else
    GLOB midi.ree_pos->next = mii_neu;

  mii_neu->next = NULL;
  mii_neu->prev = GLOB midi.ree_pos;
  GLOB midi.ree_pos  = mii_neu;

  /*
  * Platz fuer neuen MIDI-Event anfordern
  */
  if ((mii_neu =(REC_EVENT *)malloc(sizeof(REC_EVENT))) == NULL)
  {
    nomem();
    return 0;
  }
  return 1;
}

static void sound_out(unsigned char sound, Aint anz, unsigned char dat[3], bool reverse)
{
  unsigned char command;
  unsigned char out[3];
  
  if (sound)
  {
    command = dat[0] & 0xF0;
    if (reverse)
      switch (command)
      {
      case NOTEON:	command = NOTEOFF;
      			check_(dat[2] == 0,
			       "sound_out: NOTEON (%d) mit Lautstaerke 0", dat[1]);
			break;
      case NOTEOFF:	command = NOTEON;
      			break;
    }

    /* Assemble output packet */
    out[0] = command | (sound - 1);
    out[1] = dat[1];
    out[2] = dat[2] & 0x7f;	/* Mausbit loeschen */

    if (command == NOTEOFF)
    {
      /* Play NOTEOFF only if there is still a note pending (nice for SMPTE) */
      if (GLOB inprogress[dat[0] & 0x0F][dat[1]] > 0)
      {
        GLOB inprogress[dat[0] & 0x0F][dat[1]]--;
	NOTEOFF_DEFAULT_VELOCITY(&out[2]);
        Midiws(anz-1, out);
      }
    }
    else
      if (command == NOTEON)
      {
        GLOB inprogress[dat[0] & 0x0F][dat[1]]++;
        Midiws(anz-1, out);
      }
      else
      {
        Midiws(anz-1, out);
      }
  }
}

/* ----------------------------------------------------------------------- */
/* record()                                                                */
/* ----------------------------------------------------------------------- */

Aint record(Aint cue, Aint rec)
{
   long          message, ssp;
   unsigned char dat[3];
   unsigned long time, prevtime;
   unsigned Aint  stime;
   Aint		 mx = -1, my = -1, mb = -1, oldx = -1, oldy = -1, oldb = 0;
   unsigned char score_hoehe;
   unsigned char command, sound, prog;
   PROG_EVENT    *pro_pos;
   METR_EVENT    *met_pos = GLOB midi.met_beg;

   /*
   * Wenn GLOB midi-in-Kette schon existiert, dann zuerst
   * diese l\"oschen
   */
   GLOB midi.ree_pos = GLOB midi.ree_beg;

   while (GLOB midi.ree_pos != NULL)
   {
      mii_neu = GLOB midi.ree_pos;
      GLOB midi.ree_pos = GLOB midi.ree_pos->next;
      free(mii_neu);
   }

   /*
   * midi-in-Kette initialisieren
   */
   GLOB midi.ree_beg = NULL;
   GLOB midi.ree_pos = NULL;

   /*
   * Zeiger auf GLOB midi-out-Ketten auf Anfang positionieren
   */
   GLOB midi.ple_pos = GLOB midi.ple_beg;

   /*
   * Hier wird definiert, welche messages bei der Aufnahme
   * registriert werden.
   */
   message = XNOTEON | XNOTEOFF; /* | XPROGCHNG | XPITCCHNG | XACTSEN; */

   /*
   * In-Progress Flags l\"oschen
   */
   clear_inprogress();
   clear_midi();

   /*
   * Platz fuer den ersten MIDI-Event allokieren
   */
   if ((mii_neu = (REC_EVENT *)malloc(sizeof(REC_EVENT))) == NULL)
   {
      nomem();
      graf_mouse(ARROW, NULL);
      return 0;
   }

   /*
   * Wenn zum Zeitpunkt null eine Performance zu uebertragen ist
   * (dass sollte immer der Fall sein!), dann wird diese
   * Performance schon jetzt vor der eigentlichen Output-Schleife
   * uebertragen.
   */
   pro_pos = GLOB midi.pro_beg;
   sound = GLOB score.sound; /* Default */
   if (pro_pos != NULL && pro_pos->time <= GLOB realt_offset)
   {
     if (pro_pos->anz > 0)
       Midiws(pro_pos->anz - 1, pro_pos->dat);
     sound = pro_pos->comes_from->chan[GLOB score.sound - 1];
     prog  = pro_pos->comes_from->prog[GLOB score.sound - 1];
     pro_pos = pro_pos->next;
   }

   /*
   * Die Funktion zum Test, ob die Stop-Taste gedrueckt wurde, initialisieren
   */
   key_ende(1);

   /*
   * Alle MIDI-Daten, die schon jetzt auf
   * dem Eingabe-Puffer stehen, konsumieren.
   */
   clear_midi();

   /*
   * Maus wieder als Pfeil zeigen
   */
   graf_mouse(ARROW, NULL);

   if (rec || cue)
   {
      /*
      * Warten auf das Startzeichen des Benutzers
      */
      if (form_alert(1,
#ifdef GERMAN
           "[0][Beginn der Aufnahme|mit Druck auf Start ][START|ABBRUCH]") == 2)
#else
           "[0][|Record now? ][Start|Cancel]") == 2)
#endif
         return 0;
   }

   /*
   * Marke fuer Ende des Scores setzen
   */
   stime = 1;

   /*
   * Nochmal: alle MIDI-Daten, die schon jetzt auf
   * dem Eingabe-Puffer stehen, konsumieren.
   */
   clear_midi();

   ssp = Super(NULL);

   /*
   * Soundchip vorbereiten
   */
   gi_init();

   /*
   * Zeit laeuft:
   */
   reset_timer();
   prevtime = GLOB realt_offset;
   Super((void *)ssp);

   /* Midi Clock start */
   Bconout(3, START);

   /*
   * Keyboard-Input-Schleife
   */
   do{
      /*
      * abwechselnd Input und Output servieren:
      * (in Abhaengigkeit von "rec" und "cue")
      */
      time = Supexec((long (*)())get_time);

      /*
      * Midiclocks ausgeben (Bresenham)
      */
      if (met_pos != NULL)
      {
        while (prevtime < time)
        {
          prevtime++;
          if (met_pos->g >= 0)
          {
            Bconout(3, TIMECLCK);
            met_pos->g += met_pos->inc2;
          }
          else
            met_pos->g += met_pos->inc1;
        }
      }

      /*
      * Test, ob zu diesem Zeitpunkt ein Klickevent
      * f\"ur den Soundchip existiert
      */
      if (met_pos != NULL && time >= met_pos->time)
      {
        ssp = Super(NULL);
        gi_play(met_pos->dat, (void *)0xfff99872L);
        Super((void *)ssp);
        met_pos = met_pos->next;
      }

      /*
      * Wenn der Score-Inhalt abgespielt werden soll:
      */
      if (cue)
      {
         /*
         * Test, ob zu diesem Zeitpunkt eine message auf der
         * Midi-output-Kette fuer Ton-Ereignisse existiert
         */
         if (pro_pos != NULL && time >= pro_pos->time)
         {
           /*
           * Program Change
           */
           if (pro_pos->anz > 0)
             Midiws(pro_pos->anz - 1, pro_pos->dat);

           sound = pro_pos->comes_from->chan[GLOB score.sound - 1];
           prog  = pro_pos->comes_from->prog[GLOB score.sound - 1];
           pro_pos = pro_pos->next;
         }
         while (GLOB midi.ple_pos != NULL && time >= GLOB midi.ple_pos->time)
         {
            /*
            * message ausgeben
            */
            Midiws(GLOB midi.ple_pos->anz-1, GLOB midi.ple_pos->dat);
            command = GLOB midi.ple_pos->dat[0] & 0xF0;
            if (command == NOTEOFF
                || (command == NOTEON && GLOB midi.ple_pos->dat[2] == 0))
              GLOB inprogress[GLOB midi.ple_pos->dat[0] & 0x0F][GLOB midi.ple_pos->dat[1]]--;
            else
              if (command == NOTEON)
                GLOB inprogress[GLOB midi.ple_pos->dat[0] & 0x0F][GLOB midi.ple_pos->dat[1]]++;
            GLOB midi.ple_pos = GLOB midi.ple_pos->next;
         }
      }

      /* record */
      {
         /*
         * In diesem Fall soll wirklich aufgezeichnet werden:
         **
         * Test, ob zu diesem Zeitpunkt eine message im
         * Midi-input-buffer angekommen ist
         */
         if (Bconstat(3))
         {
            /*
            * Jetzt liegt ein Zeichen an der MIDI-
            * Schnittstelle an. Zeit messsen
            */
            mii_neu->time = time - GLOB realt_offset;

            /*
            * Es wird die vollstaendige message
            * dekodiert und ggf. gespeichert
            */
            if (scan_tri(mii_neu, message))
            {
               /*
               * Test, ob der Ton bei nachfolgender Transformation
               * im Bereich [1..71] liegen wird.
               * Wenn nicht, dann ist er nicht hoerbar.
               */
               score_hoehe = mtos_hoehe(mii_neu->dat[1]);

               if (score_hoehe < 1 || score_hoehe > 71
                || (GLOB keyboard.ta_keybd
                   && !GLOB keyboard.ta_mask[score_hoehe - 1]))
               {
                 /*
                 * diesen Ton nicht nach MIDI-OUT schreiben und auch
                 * nicht einketten
                 */
               }
               else /* Score-Tonhoehe im Bereich [1..71] */
               {
                  /*
                  * Diese message ueber MIDI-OUT zum Synthesizer senden:
                  * channel und Lautstaerke werden modifiziert.
                  */
                  dat[0] = mii_neu->dat[0];
                  dat[1] = mii_neu->dat[1];

                  /*
                  * wenn velocity == 0 (und dat[0]==NOTEON) dann bedeutet das
                  * NOTEOFF. Daher darf velocity nur transformiert werden
                  * wenn ungleich null!
                  */
                  if (mii_neu->dat[2])
                     dat[2] = stom_laut(mtos_laut(mii_neu->dat[2]));
                  else
                     dat[2] = 0;

		  /*
		  * Auf Ausgabekanal wechseln
		  */
		  sound_out(sound, 3, dat, FALSE);

                  /* Einf\"ugen */
                  if (rec)
                    if (!enqueue())
                      return 0;

               } /* end of "Tonhoehentest" */
            }  /* end of "if scantri()" */
         } /* end of "if (Bconstat(3))" */


	 /*
	 * Einspielen mit der Maus
	 */         
         /* Bestimme aktuelle Koordinaten */
         vq_mouse(GLOB vdi_hand, &mb, &mx, &my);
         mb &= 0x01;
         mx = (mx - O_XMIN + 1)/ 5;
         if (mx > 71 || mx < 1)
           mx = -1;
         else
         {
           if (mx < GLOB ppp)
             mx = GLOB ppp;
           if (mx > GLOB fff)
             mx = GLOB fff;
         }

	 my = (O_YMAX + 1 - my) / 5;
	 if (my > 71 || my < 1 || mx < 0)
	   my = -1;
	 if (my < 0)
	   mx = -1;

	 /* Hat sich etwas ge\"andert? */
         if (oldb != mb || mx != oldx || my != oldy)
         {
           /* War vorher die Taste gedr\"uckt? */
           if (oldb & 0x01 && oldx > 0 && oldy > 0)
           {
             /* NOTEOFF generieren */
             mii_neu->time   = time - GLOB realt_offset;
             mii_neu->anz    = 3;
             mii_neu->dat[0] = NOTEOFF;
#ifdef JUNIOR
             mii_neu->dat[1] = stom_hoehe(oldy);
#else
             mii_neu->dat[1] = dm_stom_hoehe(sound, prog, oldy);
#endif
             mii_neu->dat[2] = stom_laut(oldx);
             if (!GLOB keyboard.ta_maus || GLOB keyboard.ta_mask[oldy - 1])
             {
               sound_out(sound, 3, mii_neu->dat, FALSE);
               if (rec)
                 if (!enqueue())
                   return 0;
             }
           }
           
           /* Ist jetzt eine Taste gedr\"uckt? */
           if (mb & 0x01 && mx > 0 && my > 0)
           {
             /* NOTEON generieren */
             mii_neu->time   = time - GLOB realt_offset;
             mii_neu->anz    = 3;
             mii_neu->dat[0] = NOTEON;
#ifdef JUNIOR
             mii_neu->dat[1] = stom_hoehe(my);
#else
             mii_neu->dat[1] = dm_stom_hoehe(sound, prog, my);
#endif
             mii_neu->dat[2] = stom_laut(mx) | 0x80; /* Kennzeichen fr Mausevent */
             if (!GLOB keyboard.ta_maus || GLOB keyboard.ta_mask[my - 1])
             {
               sound_out(sound, 3, mii_neu->dat, FALSE);
               if (rec)
                 if (!enqueue())
                   return 0;
             }
           }

	   /* Jetzt neu Fadenkreuz? */
           if (oldx < 0 && mx > 0)
           {
             v_hide_c(GLOB vdi_hand);
           }

           /* Fadenkreuz bewegen und Werte altern lassen */
           vswr_mode(GLOB vdi_hand, MD_XOR);
           if (mx != oldx)
	   {
	     if (mx > 0)
	       o_xcross(5 * mx + O_XMIN - 1);
	     if (oldx >= 0) /* Alte Position nur loeschen, wenn dort etwas ist */
	       o_xcross(5 * oldx + O_XMIN - 1);
	   }
	   if (my != oldy)
	   {
	     if (my > 0)
	       o_ycross(O_YMAX - 5 * my + 1);
	     if (oldy >= 0)
	       o_ycross(O_YMAX - 5 * oldy + 1);
	   }
	   vswr_mode(GLOB vdi_hand, MD_REPLACE);

	   /* Fadenkreuz soll verschwinden? */
           if (oldx > 0 && mx < 0)
           {
             v_show_c(GLOB vdi_hand, 0);
           }

           oldb = mb;
           oldx = mx;
           oldy = my;
         }
      }

      /*
      * GEM fragen, ob auf STOP-Button gedrueckt wurde, oder ob
      * das Score-Ende erreicht wurde (bzw. kurz vorher).
      */
   }while (!(key_ende(0) || stime > 11310));

   /* Stop MIDI clock */
   Bconout(3, STOP);

   /* Fadenkreuz war da, soll aber verschwinden? */
   if (oldx > 0 && mx < 0)
   {
     o_xcross(5 * oldx + O_XMIN - 1);
     o_ycross(O_YMAX - 5 * oldy + 1);
     v_show_c(GLOB vdi_hand, 0);
   }

   /*
   * gets (buffer);
   */
   clear_midi();


   /*
   * Maus wieder als Biene zeigen
   */
   graf_mouse (HOURGLASS, NULL);

   return 1;
}


/* ----------------------------------------------------------------------- */
/* play midi events                                                        */
/* ----------------------------------------------------------------------- */

void play(PLAY_EVENT *mie_beg, bool smpte)
{
  bool reverse = FALSE;
  Aint maxcurs = 568;	/* aktueller Maximalwert */
  Aint mc2 = 0;
  long time, ssp, prevtime, oldtime, lastsmptetime;
  bool skip = FALSE, onceskip = FALSE, fertig;
  Aint lastcurs;
  PLAY_EVENT *mie_pos, *mie_last;
  PROG_EVENT *pro_pos, *pro_last;
  MC_EVENT   *mc_pos,  *mc_last;
  METR_EVENT *met_pos = GLOB midi.met_beg, *met_last;

  /*
   * Zeiger auf Anfang der Queues setzen
   */
  mie_pos = mie_beg;
  pro_pos = GLOB midi.pro_beg;
  mc_pos  = GLOB midi.mc_beg;

  /* Alte Cursorposition l”schen */
  if (curspos != 0)
    vline((curspos - 1) % 568, Vdiesc->bytes_lin);

  /* Nix zu tun */
  if (mie_pos == NULL || pro_pos == NULL)
    return;

  /*
   * Zeiger ans Ende bestimmen (fuer SMPTE)
   * In diesen Queues hat es immer mindestens ein Element!
   */
  mie_last = mie_pos;
  while (mie_last->next != NULL)
    mie_last = mie_last->next;
  pro_last = pro_pos;
  while (pro_last->next != NULL)
    pro_last = pro_last->next;

  met_last = met_pos;
  if (met_last != NULL) /* It is possible that we have no metronome at all */
    while (met_last->next != NULL)
      met_last = met_last->next;
  
  mc_last = mc_pos;
  if (mc_last != NULL) /* It is possible that we have no controller data at all */
    while (mc_last->next != NULL)
      mc_last = mc_last->next;

  /*
   * Suche Beginn
   */

  curspos = 0;
  while (GLOB curstime[curspos] == 0 && curspos < NCURS*568+2)
    curspos++;
  if (curspos == NCURS*568+2)
    curspos = lastcurs = 0;
  else
  {
    lastcurs = curspos;
    while (GLOB curstime[lastcurs + 1] != 0) /* Am Ende steht 0 */
      lastcurs++;
  }
  if (curspos != 0)
    vline((curspos - 1) % 568,  GLOB Vdiesc->bytes_lin);

  fertig = 0;

  clear_inprogress();

  /*
   * Wenn zum Zeitpunkt null eine Performance zu uebertragen ist
   * (dass sollte immer der Fall sein !), dann wird das schon jetzt
   * vor der eigentlichen Output-Schleife getan.
   */
  if (pro_pos != NULL && pro_pos->time <= GLOB realt_offset)
  {
    if (pro_pos->anz > 0)
      Midiws(pro_pos->anz - 1, pro_pos->dat);
    pro_pos = pro_pos->next;
  }
  /* Dito mit Controllerdaten, aber dort alle zum Zeitpunkt 0 */
  while (mc_pos != NULL && mc_pos->time == 0)
  {
    if (mc_pos->anz > 0)
      Midiws(mc_pos->anz - 1, mc_pos->dat);
    mc_pos = mc_pos->next;
  }

  ssp = Super(NULL);

  /*
   * Soundchip vorbereiten
   */
  gi_init();

  /*
   * Timer initialisieren
   */
  if (smpte)
    smpte_reset_timer();
  reset_timer();
  prevtime = GLOB realt_offset;
  oldtime = time = -1;

  /* MIDI clock starten */
  Bconout(3, START);
   
  /*
   * Output-Schleife
   */
  while (!fertig)
  {
    /*
     * abwechselnd in Ton-Ereignis-Kette und in Performance-Kette
     * nachsehen, ob die Zeit zum ausgeben gekommen ist
     */
    fertig = !smpte && (mie_pos == NULL);
    if (!fertig)
    {
      if (smpte)
      {
        oldtime = time;
        time = smpte_get_time();
        skip = FALSE;
        if (oldtime < time)
        {
          reverse = FALSE;
          if (oldtime + SKIP < time)	/* Mehr als eine Sekunde Differenz */
            skip = onceskip = TRUE;
        }
        if (oldtime > time)
        {
          onceskip = reverse = TRUE;
          if (oldtime - SKIP > time)	/* Mehr als eine Sekunde Differenz */
            skip = onceskip = TRUE;
        }

        /* If >= 0.5 seconds nothing is received, we clear all notes */
        if (oldtime != time)
          lastsmptetime = get_time();
        else
          if (get_time() - lastsmptetime > IDLETIME)
            clear_midi();

        if (skip)
          clear_midi();
      }
      else
        time = get_time();

      /*
       * Midiclocks ausgeben (Bresenham)
       * Nur, falls immer linear gespielt wurde
       */
      if (met_pos != NULL && !onceskip)
      {
	while (prevtime < time)
	{
	  prevtime++;
	  if (met_pos->g >= 0)
	  {
	    Bconout(3, TIMECLCK);
	    met_pos->g += met_pos->inc2;
	  }
	  else
	    met_pos->g += met_pos->inc1;
	}
      }

      if (reverse)
      {
        /*
         * Test, ob zu diesem Zeitpunkt ein Klickevent
         * f\"ur den Soundchip existiert
         */
	if (met_pos == NULL && met_last != NULL && time < met_last->time)
	{
	  met_pos = met_last;
          if (!skip)
  	    gi_play(met_pos->dat, (void *)0xfff9fcf8L);
	}
        while (met_pos != NULL && met_pos->prev != NULL
            && time < met_pos->prev->time)
        {
          met_pos = met_pos->prev;
          if (!skip)
  	    gi_play(met_pos->dat, (void *)0xfff9fcf8L);
        }

        /* Muss letzter ausgegeben werden? */
        if (pro_pos == NULL && time < pro_last->time)
        {
          pro_pos = pro_last;
          if (pro_pos->anz > 0)
	    Midiws(pro_pos->anz - 1, pro_pos->dat);
        }
        while (pro_pos != NULL && pro_pos->prev != NULL
            && time < pro_pos->prev->time)
        {
          pro_pos = pro_pos->prev;
   	  /*
	   * Program Change (auch bei SKIP)
	   */
	  if (pro_pos->anz > 0)
	    Midiws(pro_pos->anz - 1, pro_pos->dat);
        }

        /* Muss letzter ausgegeben werden (Queue kann auch leer sein)? */
        if (mc_pos == NULL && mc_last != NULL && time < mc_last->time)
        {
          mc_pos = mc_last;
          if (mc_pos->anz > 0)
	    Midiws(mc_pos->anz - 1, mc_pos->dat);
        }
        while (mc_pos != NULL && mc_pos->prev != NULL
            && time < mc_pos->prev->time)
        {
          mc_pos = mc_pos->prev;
   	  /*
	   * Program Change (auch bei SKIP)
	   */
	  if (mc_pos->anz > 0)
	    Midiws(mc_pos->anz - 1, mc_pos->dat);
        }
        
	if (mie_pos == NULL && time < mie_pos->prev->time)
	{
	  mie_pos = mie_last;
	  if (!skip)
	    sound_out((mie_pos->dat[0] & 0x0F) + 1, mie_pos->anz, mie_pos->dat,
	              reverse);
	}
        while (mie_pos != NULL && mie_pos->prev != NULL
            && time < mie_pos->prev->time)
        {
          mie_pos = mie_pos->prev;
  	  /*
	   * Ton-Ereignis ausgeben
	   */
	  if (!skip)
	    sound_out((mie_pos->dat[0] & 0x0F) + 1, mie_pos->anz, mie_pos->dat,
	              reverse);
        }

        if (curspos == 0 && lastcurs != 0 && time < GLOB curstime[lastcurs])
        {
          curspos = lastcurs;
          vline(curspos++ - maxcurs + 568, Vdiesc->bytes_lin);
        }
        while (curspos > maxcurs - 568 && time < GLOB curstime[curspos - 2])
        {
          vline((curspos - 1) - maxcurs + 568, Vdiesc->bytes_lin);
	  curspos -= 2;
	  if (GLOB curstime[curspos] != 0)
	    vline(curspos++ - maxcurs + 568, Vdiesc->bytes_lin);
	  else
	    curspos = 0;
	}
      }
      else /* !reverse */
      {
        /*
         * Test, ob zu diesem Zeitpunkt ein Klickevent
         * f\"ur den Soundchip existiert
         */
        while (met_pos != NULL && time >= met_pos->time)
        {
          if (!skip)
  	    gi_play(met_pos->dat, (void *)0xfff9fcf8L);
  	  met_pos = met_pos->next;
        }

        while (pro_pos != NULL && time >= pro_pos->time)
        {
   	  /*
	   * Program Change (auch bei SKIP)
	   */
	  if (pro_pos->anz > 0)
	    Midiws(pro_pos->anz - 1, pro_pos->dat);
	  pro_pos = pro_pos->next;
        }
        while (mc_pos != NULL && time >= mc_pos->time)
        {
   	  /*
	   * Controller Change (auch bei SKIP)
	   */
	  if (mc_pos->anz > 0)
	    Midiws(mc_pos->anz - 1, mc_pos->dat);
	  mc_pos = mc_pos->next;
        }
        while (mie_pos != NULL && time >= mie_pos->time)
        {
  	  /*
	   * Ton-Ereignis ausgeben
	   */
	  if (!skip)
	    sound_out((mie_pos->dat[0] & 0x0F) + 1, mie_pos->anz, mie_pos->dat,
	              reverse);
	  mie_pos = mie_pos->next;
        }
        if (curspos > maxcurs - 568 && (time <= 0 ? 0 : time) >= GLOB curstime[curspos])
        {
          vline(curspos - 1 - maxcurs + 568, Vdiesc->bytes_lin);	/* Hide old */
          if (curspos > maxcurs)
          {
            /* N-ter Scoreteil wird gezeichnet ("mitlaufende Score") */
            Aint xy[8];

            xy[0] = 1 + mc2;
            xy[1] = 1;
            xy[2] = 568 + mc2;
            xy[3] = 71;
            xy[4] = FORM_X + 1;
            xy[5] = 399 - SCORE_Y - 71;
            xy[6] = FORM_X + 568;
            xy[7] = 399 - SCORE_Y - 1;
            vro_cpyfm(GLOB vdi_hand, S_ONLY, xy, &hidden, &screen);
            maxcurs += 568;
            mc2     += 568 + 8;
          }
	  if (GLOB curstime[curspos] != 0)	/* Show new */
	    vline(curspos++ - maxcurs + 568, Vdiesc->bytes_lin);
	  else
	    curspos = 0;
	}
      }
    }

    /*
     * "GEM" fragen, ob Maus-Button gedrueckt wurde.
     * wenn ja --> ende.
     */
    fertig |= (maus_status() & (0x02 | 0x01));
  }

  /* Midi Clock stoppen */
  Bconout(3, STOP);

  /*
   * Cursor bleibt stehen, falls mit der rechten Maustaste abgebrochen
   * wurde.
   */
  if (curspos != 0 && !(maus_status() & (0x02 | 0x01)))
  {
    vline((curspos - 1) % 568, Vdiesc->bytes_lin);
    curspos = 0;
  }
  clear_midi();

  Super((void *)ssp);

  if (maxcurs != 568)
  {
    /* N-ter "Bildschirm" angezeigt: Wieder zurueckschalten */
    set_slider(GLOB cursstart + curspos);
    GLOB redraw_graphinp = TRUE;
  }
}


void reset_curspos(void)
{
  curspos = 0;
}


/* ----------------------------------------------------------------------- */

