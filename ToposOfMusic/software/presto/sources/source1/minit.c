/*
 * minit.c: Alle Initialisierungsroutinen
 *
 * $Log:	minit.c,v $
 * Revision 14.11  92/06/09  03:22:13  marcel
 * First revision with RCS IDs
 * 
 */

#ifndef	NORCSID
static char rcsid[] = "$Id: /home/marcel/Atari/Presto/RPresto/RCS/minit.c,v 14.11 92/06/09 03:22:13 marcel Exp $";
#endif

#include "system.h"

#include "midi.h"
#include "musik.h"

#include "portab.h"
#include "ftools.h"
#include <stdlib.h>
#include <string.h>
#include <aes.h>
#include <tos.h>
#include "proto.h"

#include "update.h"
#include "global.h"


void term_noe(NOTE_EVENT *noe_pos)
{
  NOTE_EVENT *noe_pre;

  while (noe_pos != NULL)
  {
    noe_pre = noe_pos;
    noe_pos = noe_pos->next;
    free(noe_pre);
  }
}

/* ----------------------------------------------------------------------- */
/* init_score()                                                            */
/* ----------------------------------------------------------------------- */

Aint term_score(void)
{
  TIME_EVENT *tie_neu;
  PERF_EVENT *pee_neu;
  TAKT_EVENT *tae_neu;

  /*
  * eventuell Platz fuer alte Event-Ketten freigeben
  */
  term_noe(GLOB score.noe_beg);

  GLOB score.pee_pos = GLOB score.pee_beg;
  while (GLOB score.pee_pos != NULL)
  {
    pee_neu            = GLOB score.pee_pos;
    GLOB score.pee_pos = GLOB score.pee_pos->next;
    free(pee_neu);
  }

  GLOB score.tie_pos = GLOB score.tie_beg;
  while (GLOB score.tie_pos != NULL)
  {
    tie_neu            = GLOB score.tie_pos;
    GLOB score.tie_pos = GLOB score.tie_pos->next;
    free(tie_neu);
  }

  GLOB score.tae_pos = GLOB score.tae_beg;
  while (GLOB score.tae_pos != NULL)
  {
    tae_neu            = GLOB score.tae_pos;
    GLOB score.tae_pos = GLOB score.tae_pos->next;
    free(tae_neu);
  }

  /*
  * Initialisierung des Pointer-Ketten
  */
  GLOB score.noe_beg  = NULL;
  GLOB score.noe_pos  = NULL;
  GLOB score.pee_beg  = NULL;
  GLOB score.pee_pos  = NULL;
  GLOB score.tie_beg  = NULL;
  GLOB score.tie_pos  = NULL;
  GLOB score.tae_beg  = NULL;
  GLOB score.tae_pos  = NULL;

  return 1;
}


Aint init_score(void)
{
  /*
  * editierbare Performance setzen
  */
  GLOB e_perform = s_perform;
  GLOB e_perform.next = NULL;
  GLOB e_perform.prev = NULL;

  return reinit_score();
}

Aint reinit_score(void)
{
  TIME_EVENT *tie_beg_neu, *tie_end_neu;
  PERF_EVENT *pee_neu;
  TAKT_EVENT *tae_neu;
  Aint i;

  /*
  * Globale Scoremerkmale
  */
  for (i = 0; i < 16; GLOB score.enabled[i++] = TRUE);
  GLOB score.metronom = FALSE;
  GLOB score.sound = 1;

  /*
  * Noten-Kette initialisieren
  */
  GLOB score.noe_beg  = NULL;
  GLOB score.noe_pos  = NULL;
  GLOB score.anz_note = 0;

  /*
  * Performance-Kette initialisieren:
  * Platz fuer erstes Standard-Ereignis schaffen
  */
  if ((pee_neu = (PERF_EVENT *)malloc(sizeof(PERF_EVENT))) == NULL)
  {
    nomem();
    graf_mouse(HOURGLASS, NULL);

    GLOB score.pee_beg  = NULL;
    GLOB score.pee_pos  = NULL;
    GLOB score.anz_perf = 0;
    return 0;
  }

  GLOB score.pee_beg  = pee_neu;
  GLOB score.pee_pos  = pee_neu;
  GLOB score.anz_perf = 1;

  /*
  * Daten vom Standard-Ereignis in das Ereignis der Kette kopieren
  */
  *pee_neu = s_perform;

  pee_neu->next = NULL;
  pee_neu->prev = NULL;

  /*
  * Tempowechsel-Kette initialisieren:
  * Platz fuer erstes Standard-Ereignis schaffen
  */
  if (((tie_beg_neu = (TIME_EVENT *)malloc(sizeof(TIME_EVENT))) == NULL) ||
      ((tie_end_neu = (TIME_EVENT *)malloc(sizeof(TIME_EVENT))) == NULL))
  {
    nomem();
    graf_mouse(HOURGLASS, NULL);

    GLOB score.tie_beg  = NULL;
    GLOB score.tie_pos  = NULL;
    GLOB score.anz_time = 0;
    return 0;
  }

  GLOB score.tie_beg  = tie_beg_neu;
  GLOB score.tie_pos  = tie_beg_neu;
  GLOB score.anz_time = 2;

  /*
  * Daten der Standard-Ereignisse in die Ereignisse der Kette kopieren
  */
  *tie_beg_neu =  s_beg_time;
  *tie_end_neu =  s_end_time;

  tie_beg_neu->prev = NULL;
  tie_beg_neu->next = tie_end_neu;
  tie_end_neu->prev = tie_beg_neu;
  tie_end_neu->next = NULL;

  /*
  * Taktwechsel-Kette initialisieren:
  * Platz fuer erstes Standard-Ereignis schaffen
  */
  if ((tae_neu = (TAKT_EVENT *)malloc(sizeof(TIME_EVENT))) == NULL)
  {
    nomem();
    graf_mouse(ARROW, NULL);

    GLOB score.tae_beg  = NULL;
    GLOB score.tae_pos  = NULL;
    GLOB score.anz_takt = 0;
    return 0;
  }

  GLOB score.tae_beg  = tae_neu;
  GLOB score.tae_pos  = tae_neu;
  GLOB score.anz_time = 1;

  *tae_neu = s_takt;
  tae_neu->prev = NULL;
  tae_neu->next = NULL;

  /* Subtempo initialiseren */
  if (GLOB xscore.sub_beg != NULL)
    mt_init(GLOB xscore.sub_beg);
  GLOB xscore.sub_beg = GLOB xscore.sub_pos = NULL;

  /* Controllerdaten etc. auch */
  cd_init();
  tx_init();
  dm_init();

  return 1;
}


/* ----------------------------------------------------------------------- */
/* init_oper()                                                             */
/* ----------------------------------------------------------------------- */

void init_oper(void)
{
  Aint i;

  GLOB oper.noe_beg  = NULL;
  GLOB oper.noe_pos  = NULL;
  GLOB oper.time     = 1;

  GLOB ton_default.time  = 36;
  GLOB ton_default.dauer =  1;
  GLOB ton_default.hoehe = 36;
  GLOB ton_default.laut  = 36;
  GLOB ton_default.flag  =  0;
  GLOB ton_default.sound =  1;

  /*
  * Die Arbeits-Matrix wird als Einheitsmatrix initialisiert
  */
  GLOB matrix.a  = 1;
  GLOB matrix.b  = 0;
  GLOB matrix.c  = 0;
  GLOB matrix.d  = 1;

  GLOB vektor.t0 = 0;
  GLOB vektor.t1 = 0;

  trafos[0].m = matrix;
  trafos[0].v = vektor;
#ifdef GERMAN
  strcpy(trafos[0].name, " Entwurf");
#else
  strcpy(trafos[0].name, " Draft");
#endif

  for (i = 1; i < 9; i++)
  {
    trafos[i].m = matrix;
    trafos[i].v = vektor;
#ifdef GERMAN
    strcpy(trafos[i].name, " Trafo 0");
#else
    strcpy(trafos[i].name, " Trans 0");
#endif
    trafos[i].name[7] += i;
  }

  for (i = 0; i < 4; i++)
  {
    strcpy(kombi[i].formel, "");
#ifdef GERMAN
    strcpy(kombi[i].name, " Kombi 1");
#else
    strcpy(kombi[i].name, " Combi 1");
#endif GERMAN
    kombi[i].name[7] += i;
  }

  /*
  * Initialisierung der Variablen fuer Ornament-Operationen
  */
  GLOB motiv.noe_beg  = NULL;
  GLOB motiv.noe_pos  = NULL;
  GLOB motiv.time     = 1;

  GLOB netz.v1.t0     = 0;
  GLOB netz.v1.t1     = 0;

  GLOB netz.v2.t0     = 0;
  GLOB netz.v2.t1     = 0;

  GLOB netz.v1_min    = 0;
  GLOB netz.v1_max    = 0;
  GLOB netz.v2_min    = 0;
  GLOB netz.v2_max    = 0;
  
  GLOB netz.start.t0  = 0;
  GLOB netz.start.t1  = 0;
  GLOB netz.defined   = 0;	/* Anzahl gesetzter Punkte */
  
  GLOB zeigen	      = TRUE;
  
  for (i = 0; i < NMOTIVE; i++)
  {
    GLOB motive.reg[i] = GLOB motiv;
    sprintf(GLOB motive.name[i], " Motif %d", i+1);
  }
  for (i = 0; i < NNETZE; i++)
  {
    GLOB netze.netz[i] = GLOB netz;
    sprintf(GLOB netze.name[i], " Grid %d", i+1);
  }
}


/* ----------------------------------------------------------------------- */
/* init_regs()                                                             */
/* ----------------------------------------------------------------------- */

void init_regs(void)
{
  GLOB key.noe_beg   = NULL;
  GLOB key.noe_pos   = NULL;
  GLOB key.time      = 1;

  GLOB reg_a = GLOB reg_b = GLOB reg_c = GLOB reg_d =
    GLOB reg_e = GLOB reg_f = GLOB undo = GLOB key;
}


/* ----------------------------------------------------------------------- */
/* init_midi()                                                             */
/* ----------------------------------------------------------------------- */

void term_record(void)
{
  REC_EVENT *ree_pos, *ree_pre;
  
  ree_pos = midi.ree_beg;
  while (ree_pos != NULL)
  {
    ree_pre = ree_pos;
    ree_pos = ree_pos->next;
    free(ree_pre);
  }

  midi.ree_beg = midi.ree_pos = NULL;
}


void init_midi(void)
{
  /*
  * MIDI-Event-Ketten initialisieren
  */
  GLOB midi.ree_beg = NULL;  /* Zeiger auf Input-Kette fuer record */
  GLOB midi.ree_pos = NULL;

  GLOB midi.ple_beg = NULL;  /* Zeiger auf Output-Kette fuer play  */
  GLOB midi.ple_pos = NULL;

  GLOB midi.pro_beg = NULL;
  GLOB midi.pro_pos = NULL;

  GLOB midi.met_beg = NULL;
  GLOB midi.met_pos = NULL;

  /*
  * MIDI-Input-Datenpuffer leeren
  */
  while (Bconstat(3))
    Bconin(3);
}


/* ----------------------------------------------------------------------- */
/* init_keyb()                                                             */
/* ----------------------------------------------------------------------- */

Aint init_keyb(void)
{
  TIME_EVENT *tie_beg_neu, *tie_end_neu;
  Aint i;

  /*
  * Alle Groessen zur Beschreibung der MIDI-Score Transformationen
  * initialisieren
  */
  GLOB keyboard.ppp       = 1;
  GLOB keyboard.fff       = 71;
  GLOB keyboard.rec       = TRUE;
  GLOB keyboard.cue       = TRUE;
  GLOB keyboard.ta_maus   = TRUE;
  GLOB keyboard.ta_keybd  = FALSE;
  /* memset geht nicht, da enum ints gibt */
  for (i = 0; i < 71; i++)
    GLOB keyboard.ta_mask[i] = TRUE;

  /*
  * Initialisierung der Timemap, die speziell zur Transformation
  * von Keyboard-Input bei vom Benutzer gewaehltem Tempo dient.
  **
  * Platz fuer erstes Standard-Ereignis schaffen
  */
  if (((tie_beg_neu = (TIME_EVENT *)malloc(sizeof(TIME_EVENT))) == NULL) ||
      ((tie_end_neu = (TIME_EVENT *)malloc(sizeof(TIME_EVENT))) == NULL))
  {
    nomem();
    graf_mouse(HOURGLASS, NULL);

    GLOB key_timemap = NULL;
    return 0;
  }

  GLOB key_timemap = tie_beg_neu;

  /*
  * Daten der Standard-Ereignisse in die Ereignisse der Kette kopieren
  */
  *tie_beg_neu = s_beg_time;
  *tie_end_neu = s_end_time;

  tie_beg_neu->prev = NULL;
  tie_beg_neu->next = tie_end_neu;

  tie_end_neu->prev = tie_beg_neu;
  tie_end_neu->next = NULL;

  return 1;
}


/* ----------------------------------------------------------------------- */
/* init_musik() : Haupt-Routine zur Initialisierung                        */
/* ----------------------------------------------------------------------- */

Aint init_musik(void)
{
  Aint err;

  /*
  * Biene zeigen
  */
  graf_mouse(HOURGLASS, NULL);

  /*
  * Initialisierungs-Routinen aufrufen
  */
  err = !init_score();
  init_oper();
  init_regs();
  init_midi();
  err |= !init_keyb();

  /*
  * Pfeil zeigen
  */
  graf_mouse(ARROW, NULL);

  return err;
}


/* ----------------------------------------------------------------------- */
/* term_musik()                                                            */
/* ----------------------------------------------------------------------- */


Aint term_musik(void)
{
  PERF_EVENT *pee_pre;
  TIME_EVENT *tie_pre;
  REC_EVENT  *ree_pre;
  PLAY_EVENT *ple_pre;
  METR_EVENT *met_pre;
  PROG_EVENT *pro_pre;

  /*
  * Biene zeigen
  */
  graf_mouse(HOURGLASS, NULL);

  /*
  * Score-Ketten freigeben
  */
  term_noe(GLOB score.noe_beg);

  GLOB score.pee_pos = GLOB score.pee_beg;
  while (GLOB score.pee_pos != NULL)
  {
    pee_pre            = GLOB score.pee_pos;
    GLOB score.pee_pos = GLOB score.pee_pos->next;
    free(pee_pre);
  }

  GLOB score.tie_pos = GLOB score.tie_beg;
  while (GLOB score.tie_pos != NULL)
  {
    tie_pre            = GLOB score.tie_pos;
    GLOB score.tie_pos = GLOB score.tie_pos->next;
    free(tie_pre);
  }

  /*
  * Register-Ketten freigeben
  */
  term_noe(GLOB key.noe_beg);
  term_noe(GLOB oper.noe_beg);
  term_noe(GLOB reg_a.noe_beg);
  term_noe(GLOB reg_b.noe_beg);
  term_noe(GLOB reg_c.noe_beg);
  term_noe(GLOB reg_d.noe_beg);
  term_noe(GLOB reg_e.noe_beg);
  term_noe(GLOB reg_f.noe_beg);

  /*
  * Motiv-Kette freigeben
  */
  term_noe(GLOB motiv.noe_beg);

  /*
  * MIDI-Ketten freigeben
  */
  GLOB midi.ree_pos = GLOB midi.ree_beg;
  while (GLOB midi.ree_pos != NULL)
  {
    ree_pre           = GLOB midi.ree_pos;
    GLOB midi.ree_pos = GLOB midi.ree_pos->next;
    free(ree_pre);
  }

  GLOB midi.ple_pos = GLOB midi.ple_beg;
  while (GLOB midi.ple_pos != NULL)
  {
    ple_pre           = GLOB midi.ple_pos;
    GLOB midi.ple_pos = GLOB midi.ple_pos->next;
    free(ple_pre);
  }

  GLOB midi.pro_pos = GLOB midi.pro_beg;
  while (GLOB midi.pro_pos != NULL)
  {
    pro_pre            = GLOB midi.pro_pos;
    GLOB midi.pro_pos  = GLOB midi.pro_pos->next;
    free(pro_pre);
  }

  GLOB midi.met_pos = GLOB midi.met_beg;
  while (GLOB midi.met_pos != NULL)
  {
    met_pre            = GLOB midi.met_pos;
    GLOB midi.met_pos  = GLOB midi.met_pos->next;
    free(met_pre);
  }

  /*
  * Pfeil zeigen
  */
  graf_mouse(ARROW, NULL);

  return 1;
}


/* ----------------------------------------------------------------------- */

