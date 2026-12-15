/*
 * mreg.c: Operationen auf den Registern
 *
 * $Log:	mreg.c,v $
 * Revision 14.11  92/06/09  03:22:22  marcel
 * First revision with RCS IDs
 * 
 */

#ifndef	NORCSID
static char rcsid[] = "$Id: /home/marcel/Atari/Presto/RPresto/RCS/mreg.c,v 14.11 92/06/09 03:22:22 marcel Exp $";
#endif

#include "system.h"

#include "musik.h"
#include "mdz71.h"
#include "presto.h"
#include "update.h"

#include "portab.h"
#include <aes.h>
#include <vdi.h>
#include "ftools.h"
#include <stdlib.h>

#include "global.h"
#include "proto.h"

/* ----------------------------------------------------------------------- */
/* b_play()                                                                */
/* ----------------------------------------------------------------------- */

Aint b_play(Aint bild, unsigned Aint time,
	    unsigned Aint ende, Aint timemap, Aint tempo)
{
  NOTE_EVENT *noe_beg;
  PERF_EVENT *pee_beg;
  unsigned Aint t_map, t_offset, lasttime;
  Aint error, smpte = 0;

  /*
   ** busy
   */
  graf_mouse(HOURGLASS, NULL);

  error = 0;
  lasttime = 11360;

  if (bild == BSCORE || bild == BTIMESCA || bild == BTIMMAPG)
  {
    /*
     ** Sonderbehandlung zur Transformation von Score-Daten
     ** nach MIDI ab Score-Zeitpunkt time
     */

    /*
     ** Test Parameter time
     */
    check(time < 1 || time > 11360, 
	  "(b_play) wrong parameter time %u", time);
    t_map = time;
    t_offset = 0;

    /*
     ** Suche nach dem ersten Ereignis mit t >= time,
     ** an dem die Transformation in MIDI-Daten erfolgt
     */
    noe_beg = GLOB score.noe_beg;
    while (noe_beg != NULL)
    {
      if (noe_beg->time >= time)
        break;
      else
        noe_beg = noe_beg->next;
    }

    /*
     ** nur bei Score relevant: "ende"-Zeitspanne
     */
    if (bild == BSCORE || bild == BTIMMAPG)
    {
      lasttime = time + ende;
      check2(lasttime > 11360,
	     "(b_play) wrong parameter ende %u (time=%u)", ende, time);
    }
  }
  else
  {
    /*
     ** Transformation von Registern nach MIDI
     */
    switch (bild)
    {
    case BOPER: noe_beg = GLOB  oper.noe_beg;
      t_map   = GLOB  oper.time;
      break;
    case BREGA: noe_beg = GLOB reg_a.noe_beg;
      t_map   = GLOB reg_a.time;
      break;
    case BREGB: noe_beg = GLOB reg_b.noe_beg;
      t_map   = GLOB reg_b.time;
      break;
    case BREGC: noe_beg = GLOB reg_c.noe_beg;
      t_map   = GLOB reg_c.time;
      break;
    case BREGD: noe_beg = GLOB reg_d.noe_beg;
      t_map   = GLOB reg_d.time;
      break;
    case BREGE: noe_beg = GLOB reg_e.noe_beg;
      t_map   = GLOB reg_e.time;
      break;
    case BREGF: noe_beg = GLOB reg_f.noe_beg;
      t_map   = GLOB reg_f.time;
      break;
    default:
      check(TRUE, "(b_play) wrong parameter bild %d", bild);
    }
    t_offset = t_map - 1;
    lasttime = t_map + 71;
    time = t_map;
  }

#ifdef DEMO
  if (lasttime > t_offset + 2*568)
    lasttime = t_offset + 2*568;
#endif

  /*
   ** Setzen der Real-Zeiten in der timemap.
   ** Dafuer werden in Abhaengigkeit von "timemap" entweder die Tempi der
   ** Timemap-Ereignisse oder das vom Benutzer gewaehlte "tempo" genommen.
   ** Dem Score-Zeitpunkt "t_map" wird die Realzeit 0 zugeordnet.
   */
  if (!timemap)
  {
    /*
     ** Test Parameter "tempo"
     */
    check(tempo < 32 || tempo > 4260,
	  "(b_play) tempo falsch: %d", tempo);

    /*
     ** Eintrag in die Keyboard-Timemap
     */
    GLOB key_timemap->tempo       = tempo;
    GLOB key_timemap->next->tempo = tempo;
  }
  if (!error) error = !set_timemap(timemap, t_map);

  /*
   ** Umwandeln der Performance-Ereignisse nach
   ** MIDI-Program-Change-Daten ab Score-Zeitpunkt "t_map"
   ** Wenn "bild" == BOPER, dann wird die Performance
   ** "GLOB e_perform" genommen.
   */
  if (!error) error = !stom_perf(bild, t_map, timemap);

  /*
   ** Umwandeln der Ton-Ereignis-Kette in MIDI-Daten.
   ** Der Zeiger "noe_beg" zeigt auf das erste umzuwandelnde Ereignis.
   */
  if (bild == BOPER)
    pee_beg = &GLOB e_perform;
  else
    pee_beg = GLOB score.pee_beg;
  if (!error) error = !stom_noe_queue(pee_beg, noe_beg, lasttime,
                                      t_offset, timemap);
  if (!error) error = !cd_stom_contdata(time, lasttime, t_offset);
  if (!error)
    if (bild == BSCORE || bild == BTIMESCA || bild == BTIMMAPG)
      error = !stom_curstime(scale_time(), time, lasttime);
    else
      error = !stom_curstime(0, 0, 0);

  /*
   ** Noch Klickliste generieren
   */
  if (!error) error = !stom_takt(time, lasttime, timemap, 0);

  /*
   ** Abfrage, ob auch wirklich gespielt werden soll
   */
  if (!error && (bild == BSCORE || bild == BTIMESCA))
  {
#ifdef SMPTE
#ifdef GERMAN
    if ((smpte = form_alert(1, "[2][|Abspielen?][Start|Synchron|Abbruch]")) == 3)
#else
    if ((smpte = form_alert(1, "[2][|Play?][Start|Slave|Cancel]")) == 3)
#endif
#else
#ifdef GERMAN
    if (form_alert(1, "[2][|Abspielen?][Start|Abbruch]") == 2)
#else
    if (form_alert(1, "[2][|Play?][Start|Cancel]") == 2)
#endif
#endif
      error = TRUE;
    v_hide_c(GLOB vdi_hand);
  }

  /*
   ** Abspielen der erzeugten MIDI-Daten
   */
  if (!error) play(GLOB midi.ple_beg, smpte == 2);

  v_show_c(GLOB vdi_hand, 1);
  /*
   ** clear MIDI device
   */
  clear_midi();

  /*
   ** Timemap von den durch "set_timemap()" zusaetzlich
   ** eingefuegten events bereinigen.
   */
  t_garcol();
  clear_mt(1, 11360);

  /*
   ** ready
   */
  graf_mouse(ARROW, NULL);

  return 1;
}


/* ----------------------------------------------------------------------- */
/* b_record()                                                              */
/* ----------------------------------------------------------------------- */

Aint b_record(Aint cue, Aint rec, unsigned Aint time, Aint tempo)
{
  Aint error, timemap;
  TIME_EVENT *tie_pos, *tie_pre;

  /* ------------------------------------------------------------------- */

  /*
   ** Maus als Biene darstellen
   */
  graf_mouse(HOURGLASS, NULL);

  error = 0;

  /*
   ** Test Parameter time
   */
  check(time < 1 || time > 11360,
	"(b_record) time falsch: %u", time);

  /*
   ** Bestimmung des Modus zum
   ** Setzen der Real-Zeiten in der timemap.
   */
  if (cue)
  {
    /*
     ** Fall 1: das Tempo der timemap ist relevant
     */
    timemap = 1;
  }
  else
  {
    /*
     ** Fall 2: aktuelles Tempo ist relevant
     */
    timemap = 0;

    /*
     ** Test Parameter tempo
     */
    check(tempo < 32 || tempo > 4260,
	  "(b_record) tempo falsch: %d", tempo);

    /*
     ** Eintrag in die Keyboard-Timemap
     */
    GLOB key_timemap->tempo       = tempo;
    GLOB key_timemap->next->tempo = tempo;
    
    /*
     ** Hier wird die Tempokurve gewechselt,
     ** also muss der Miditimecache f\"ur ung\"ultig erkl\"art werden.
     ** (Eigentlich m\"usste das nur bei einem Wechsel zwischen
     ** cue und !cue gemacht werden, aber da die Wandelfunktion
     ** bei !cue sowieso sehr schnell ist...
     */
    clear_mt(1, 11360);
  }

  /*
   ** Setzen der Real-Zeiten in der timemap.
   ** Dem Score-Zeitpunkt "time" wird die Realzeit 0 zugeordnet.
   */
  error = !set_timemap(timemap, time);
  
  /*
   ** Wenn der Score-Inhalt mitgehoert werden soll, muss
   ** er nach Midi transformiert werden
   */
  if (cue)
  {
    /*
     ** Suche nach dem ersten Ereignis mit t >= time,
     ** an dem die Transformation in MIDI-Daten erfolgt
     */
    GLOB score.noe_pos = GLOB score.noe_beg;
    while (GLOB score.noe_pos != NULL)
    {
      if (GLOB score.noe_pos->time >= time)
        break;
      else
        GLOB score.noe_pos = GLOB score.noe_pos->next;
    }

    /*
     ** Umwandeln der Ton-Ereignis-Kette in MIDI-Daten. Der Zeiger
     ** "GLOB score.noe_pos" zeigt auf das erste umzuwandelnde Ereignis.
     ** Da Score-Daten umgewandelt werden ist der time-offset 0.
     */
    if (!error) error = !stom_noe_queue(&GLOB e_perform, GLOB score.noe_pos,
                                        11360, 0, timemap);

    /*
     ** Umwandeln der Performance-Ereignisse nach
     ** Programmchanges ab Score-Zeitpunkt "time"
     */
    if (!error) error = !stom_perf(BSCORE, time, timemap);
  }
  else				/* !cue */
  {
    /*
     ** Hier wird die GLOB e_perform gesendet
     */
    if (!error) error = !stom_perf(BKEY, time, timemap);
  }

  /*
   ** Taktinformation generieren, mindestens bis Blockende
   */
  if (!error) error = !stom_takt(time, GLOB ende, timemap, 1);

  /* ------------------------------------------------------------------- */

  /*
   ** Aufnehmen neuer MIDI-Daten und ggf. gleichzeitiges Abspielen
   ** der eben erzeugten MIDI-Daten in Abhaengigkeit von
   ** "cue" und "rec".
   */
  if (!error) error = !record(cue, rec);

  /*
   ** clear MIDI device
   */
  clear_midi();

  /* ------------------------------------------------------------------- */

  if (rec)
  {
    /*
     ** Transformation der aufgenommenen MIDI-Daten in Score-Daten
     ** des internen Registers KEY. Dem Realzeitpunkt 0 wird die
     ** Score-Zeit time zugeordnet.
     */
    if (!error) error = !mtos_key(timemap, TRUE);

    /*
     ** Einfuegen der Ton-Ereignisse des Registers KEY in die Kette
     ** der Ton-Ereignisse des Scores.
     */
    if (!error) merge_score(&GLOB key);
  }

  /*
   ** Timemap von den durch "set_timemap()" zusaetzlich
   ** eingefuegten events bereinigen.
   */
  t_garcol();

  /*
   ** Miditime-Cache wird hier im Gegensatz zum b_play() nicht
   ** gel\"oscht, da er w\"ahrend dem Einspieldialog nicht f\"ur ung\"ultig
   ** erkl\"art werden kann (Verschieben des Startzeitpunktes,
   ** \"Andern des Tempos). Also clear_mt() erst in KEYINPUT.C.
   ** AUSSER... es sei gerade !cue aktiv gewesen... (siehe weiter oben)
   */
  if (!cue)
  {
    clear_mt(1, 11360);

    /*
     ** Der zus\"atzlich eingef\"ugt St\"utzpunkt muss gel\"oscht werden
     */
    tie_pre = GLOB key_timemap->next;

    /*
     ** Ist wirklich eingef\"ugt worden?
     */
    tie_pos = tie_pre->next;
    if (tie_pos != NULL)
    {
      free(tie_pre);
      GLOB key_timemap->next = tie_pos;
      tie_pos->prev = GLOB key_timemap;
    }
  }

  /*
   ** Maus wieder als Pfeil darstellen
   */
  graf_mouse(ARROW, NULL);

  /* ------------------------------------------------------------------- */

  return 1;
}


/* ----------------------------------------------------------------------- */
/* b_move()                                                                */
/* ----------------------------------------------------------------------- */

Aint b_move(Aint von, Aint nach, Aint opcode, unsigned Aint time)
{
  REG *reg_von=NULL, *reg_nach=NULL; /* Just to make the compiler happy */
  REG reg_tmp;
  NOTE_EVENT *noe_pre;
  Aint gefunden, error;

  /*
   ** Wirkungsweise: "nach" := opcode("von", "nach")
   */

  /*
   ** nichts zu tun?
   */
  if (von == nach)
    return 1;

  /*
   ** busy
   */
  graf_mouse(HOURGLASS, NULL);

  error = 0;

  if (von != BSCORE)
  {
    switch (von)
    {
    case BOPER: reg_von = &GLOB oper;  break;
    case BREGA: reg_von = &GLOB reg_a; break;
    case BREGB: reg_von = &GLOB reg_b; break;
    case BREGC: reg_von = &GLOB reg_c; break;
    case BREGD: reg_von = &GLOB reg_d; break;
    case BREGE: reg_von = &GLOB reg_e; break;
    case BREGF: reg_von = &GLOB reg_f; break;
    case BUNDO: reg_von = &GLOB undo;  break;
    default:
      check(TRUE, "(b_move) wrong parameter von %d", von);
    }

    /*
     ** "vorsichtshalber" sortieren
     */
    sort_reg(reg_von);
  }

  if (nach != BSCORE)
  {
    switch (nach)
    {
    case BREGA: reg_nach = &GLOB reg_a; break;
    case BREGB: reg_nach = &GLOB reg_b; break;
    case BREGC: reg_nach = &GLOB reg_c; break;
    case BREGD: reg_nach = &GLOB reg_d; break;
    case BREGE: reg_nach = &GLOB reg_e; break;
    case BREGF: reg_nach = &GLOB reg_f; break;
    case BOPER: reg_nach = &GLOB oper;  break;
    case BUNDO: reg_nach = &GLOB undo;  break;
    default:
      check(TRUE, "(b_move) wrong parameter nach %d", nach);
    }

    /*
     ** "vorsichtshalber" sortieren
     */
    check_all();
    sort_reg(reg_nach);
    check_all();
  }
  
  if (von == BSCORE)
  {
    /*
     ** Test Parameter time
     */
    check(time < 1 || time > 11290,
	  "(b_move) wrong parameter time %u", time);

    /*
     ** Lade Score-Inhalt in ein temporaeres Register
     ** und von dort: Verknuepfung mit Ziel-Register
     */
    reg_tmp.time    = 0;
    reg_tmp.noe_beg = NULL;
    reg_tmp.noe_pos = NULL;

    check_all();
    check_reg(reg_tmp.noe_beg, "reg_tmp");
    load_reg(&reg_tmp, time);
    check_all();
    check_reg(reg_tmp.noe_beg, "reg_tmp");
    akku_reg(&reg_tmp, reg_nach, opcode);
    check_all();
    check_reg(reg_tmp.noe_beg, "reg_tmp");

    /*
     ** Evt. noch die Orchestrierung kopieren
     */
    if (nach == BOPER)
      p_copy(GLOB oper.time);

    graf_mouse(ARROW, NULL);

    return 1;
  }

  if (nach == BSCORE)
  {
    /*
     ** Test Parameter time
     */
    check(time < 1 || time > 11290,
	  "(b_move) wrong parameter time %u", time);

    /*
     ** vereinfachtes Verfahren, wenn diese Funktion zum Loeschen des
     ** Scores benutzt wird, wenn also das Register "von" leer ist
     */
    if (opcode == IDEN && reg_von->noe_beg == NULL)
    {
      GLOB score.noe_pos = GLOB score.noe_beg;
      gefunden           = FALSE;

      while (GLOB score.noe_pos != NULL)
      {
        if (GLOB score.noe_pos->time >= time)
        {
          gefunden = TRUE;
          break;
        }
        else
          GLOB score.noe_pos = GLOB score.noe_pos->next;
      }

      if (gefunden)
      {
        while (GLOB score.noe_pos != NULL)
        {
          if (GLOB score.noe_pos->time > time + 70)
            break;
          else
          {
            noe_pre            = GLOB score.noe_pos;
            GLOB score.noe_pos = GLOB score.noe_pos->next;
            del_noe(&GLOB score.noe_beg, noe_pre);
          }
        }
      }
    }
    else
    {
      /*
       ** Lade Score-Inhalt in ein temporaeres Register
       ** und dort: Verknuepfung mit Quell-Register
       */
      reg_tmp.time    = 1;
      reg_tmp.noe_beg = NULL;
      reg_tmp.noe_pos = NULL;

      if (!error) error = !load_reg(&reg_tmp, time);
      check_all();
      check_reg(reg_tmp.noe_beg, "reg_tmp");
      if (!error) error = !akku_reg(reg_von, &reg_tmp, opcode);
      check_all();
      check_reg(reg_tmp.noe_beg, "reg_tmp");

      /*
       ** Schreibe temporaeres Register zurueck in den Score
       */
      if (!error) error = !back_reg(&reg_tmp, time);
      check_all();
      check_reg(reg_tmp.noe_beg, "reg_tmp");
    }

    graf_mouse(ARROW, NULL);
    return 1;
  }

  /*
   ** Hier ist "von" und "nach" immer ein Register
   ** Akkumuliere Registerinhalte:
   */
  check_all();
  if (!error) error = !akku_reg(reg_von, reg_nach, opcode);
  check_all();

  /*
   ** evt. noch Orchestrierung kopieren
   */
  if (!error && nach == BOPER)
    p_copy(GLOB oper.time);

  /*
   ** Pfeil wieder zeigen
   */
  graf_mouse(ARROW, NULL);

  return 1;
}

/* ----------------------------------------------------------------------- */
/* reg_time()                                                              */
/* ----------------------------------------------------------------------- */

unsigned Aint reg_time(Aint bild)
{
  switch(bild)
  {
  case BOPER: return GLOB oper.time;
  case BREGA: return GLOB reg_a.time;
  case BREGB: return GLOB reg_b.time;
  case BREGC: return GLOB reg_c.time;
  case BREGD: return GLOB reg_d.time;
  case BREGE: return GLOB reg_e.time;
  case BREGF: return GLOB reg_f.time;
  case BSCORE:return score_time();
  default:    check(TRUE,
                "(reg_time) wrong parameter bild %d", bild);
  }
}

/* ----------------------------------------------------------------------- */

