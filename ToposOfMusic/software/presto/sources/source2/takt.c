/*
 * takt.c: Verwaltung der Takt- und Orchesterinformationen
 *
 * $Log:        takt.c,v $
 * Revision 14.11  92/06/09  03:22:36  marcel
 * First revision with RCS IDs
 *
 */

#ifndef NORCSID
static char rcsid[] = "$Header: /home/marcel/Atari/Presto/RCS/takt.c,v 14.11 92/06/09 03:22:36 marcel Exp $";
#endif

#include "system.h"

#include "portab.h"
#include <aes.h>
#include <stdlib.h>
#include "ftools.h"
#include <string.h>
#include "presto.h"
#include "musik.h"
#include "mdz71.h"
#include "proto.h"
#include "global.h"

/* ------------------------------------------------------------------------ */
/* Orchestrierung \"andern                                                    */
/* ------------------------------------------------------------------------ */

void orchester(void)
{
  Aint i, index, button;
  Aint h, drum = -1;
  char prog[16];

#ifdef JUNIOR
  GLOB orchest[ORDRT1].ob_flags |= HIDETREE;
  GLOB orchest[ORDRT2].ob_flags |= HIDETREE;
#endif

  /* Von GLOB e_perform in die Dialogbox kopieren (und dabei wandeln) */
  index = 0;
  for (i = OCHAN1; i <= OCHAN8; i += (OCHAN2 - OCHAN1))
  {
    sprintf(PTEXT(GLOB orchest, i), "%d", GLOB e_perform.chan[index]);
    sprintf(PTEXT(GLOB orchest, i + (OPROG1 - OCHAN1)),
            "%d", GLOB e_perform.prog[index]);
    strcpy(PTEXT(GLOB orchest, i + (OINST1 - OCHAN1)), GLOB e_perform.name[index]);
#ifdef JUNIOR
    GLOB orchest[i + ORDR1 - OCHAN1].ob_flags |= HIDETREE;
#else
    if (dm_dm(GLOB e_perform.chan[index], GLOB e_perform.prog[index]))
      GLOB orchest[i + ORDR1 - OCHAN1].ob_spec.obspec = dm_grey;
    else
      GLOB orchest[i + ORDR1 - OCHAN1].ob_spec.obspec = dm_white;
#endif
    index++;
  }
  for (i = OCHAN9; i <= OCHAN16; i += (OCHAN2 - OCHAN1))
  {
    sprintf(PTEXT(GLOB orchest, i), "%d", GLOB e_perform.chan[index]);
    sprintf(PTEXT(GLOB orchest, i + (OPROG1 - OCHAN1)),
            "%d", GLOB e_perform.prog[index]);
    strcpy(PTEXT(GLOB orchest, i + (OINST1 - OCHAN1)), GLOB e_perform.name[index]);
#ifdef JUNIOR
    GLOB orchest[i + ORDR1 - OCHAN1].ob_flags |= HIDETREE;
#else
    if (dm_dm(GLOB e_perform.chan[index], GLOB e_perform.prog[index]))
      GLOB orchest[i + ORDR1 - OCHAN1].ob_spec.obspec = dm_grey;
    else
      GLOB orchest[i + ORDR1 - OCHAN1].ob_spec.obspec = dm_white;
    index++;
#endif
  }
  button = formular(GLOB orchest);
  switch (button)
  {
  case ORDR9:
  case ORDR10:
  case ORDR11:
  case ORDR12:
  case ORDR13:
  case ORDR14:
  case ORDR15:
  case ORDR16:
    /* Wandle in "konforme" Nummer fuer naechste Operation */
    button = button - ORDR9 + ORDR1 + 8 * (ORDR2 - ORDR1);
    /* FALL THROUGH */
  case ORDR1:
  case ORDR2:
  case ORDR3:
  case ORDR4:
  case ORDR5:
  case ORDR6:
  case ORDR7:
  case ORDR8:
    /* ORDR1 -> 0, ORDR2 -> 1, ..., ORDR16 -> 15 */
    drum = (button - ORDR1) / (ORDR2 - ORDR1);
    /* FALL THROUGH */
  case OOK:
    /* OK gedr\"uckt, also zur\"uckkopieren (und wandeln) */
    index = 0;
    for (i = OCHAN1; i <= OCHAN8; i += (OCHAN2 - OCHAN1))
    {
      h = atoi(PTEXT(GLOB orchest, i));
      if (h < 0 || h > 16)
        GLOB e_perform.chan[index] = 0;
      else
        GLOB e_perform.chan[index] = h;
      h = atoi(PTEXT(GLOB orchest, i + (OPROG1 - OCHAN1)));
      if (h <= 0 || h > 128)
        prog[index] = GLOB e_perform.prog[index];
      else
        prog[index] = h;
      strcpy(GLOB e_perform.name[index], PTEXT(GLOB orchest, i + (OINST1 - OCHAN1)));
      index++;
    }
    for (i = OCHAN9; i <= OCHAN16; i += (OCHAN2 - OCHAN1))
    {
      h = atoi(PTEXT(GLOB orchest, i));
      if (h < 0 || h > 16)
        GLOB e_perform.chan[index] = 0;
      else
        GLOB e_perform.chan[index] = h;
      h = atoi(PTEXT(GLOB orchest, i + (OPROG1 - OCHAN1)));
      if (h <= 0 || h > 128)                 /* Eintrag g\"ultig? */
        prog[index] = GLOB e_perform.prog[index]; /* Nein, alten nehmen */
      else
        prog[index] = h;
      strcpy(GLOB e_perform.name[index], PTEXT(GLOB orchest, i + (OINST1 - OCHAN1)));
      index++;
    }
    /*
    ** Unterschiedliche Programmnummern auf demselben Kanal
    ** entfernen, ausser auf Kanal 0 ("Stumm")
    */
    for (index = 0; index < 16; index++)
    {
      if (GLOB e_perform.chan[index] != 0)
        for (i = index + 1; i < 16; i++)
          if (GLOB e_perform.chan[i] == GLOB e_perform.chan[index])
            prog[i] = prog[index]; /* Nimm immer den ersten */
      GLOB e_perform.prog[index] = prog[index];
    }
    break;
  }
#ifndef JUNIOR
  if (drum >= 0)
    dm_edit(GLOB e_perform.chan[drum], GLOB e_perform.prog[drum]);
#endif
}


Aint clear_metronom(TAKT_EVENT *tae_act)
{
  TAKT_EVENT *tae_pre, *tae_pos;
  
  tae_pre = tae_act->prev;
  if (tae_pre == NULL)	/* Erstes darf nicht geloescht werden! */
  {
    form_alert(1, "[1][|This metronome may not |be cleared! ][Cancel]");
    return 0;
  }
  tae_pos = tae_act->next;
  free(tae_act);
  if (tae_pos != NULL)
    tae_pos->prev = tae_pre;
  tae_pre->next = tae_pos;
  return 1;
}

Aint set_metronom(Aint time)
{
  TAKT_EVENT *tae_pos, *tae_pre, *tae_act;
  NOTE_EVENT *noe_pos;
  TIME_EVENT *tie_pos;
  Aint dtempo, tempo, mmm, schluss;
  Aint ret;

  tae_pos = GLOB score.tae_beg;
  tae_pre = NULL;
  while (tae_pos != NULL && tae_pos->time <= time)
  {
    tae_pre = tae_pos;
    tae_pos = tae_pos->next;
  }
  check0(tae_pre == NULL, "(set_metronom) error in takt event queue");
  tae_act = tae_pre;

  if (tae_act->time == time && time != 1)
    GLOB metronom[MLOESCH].ob_state &= ~DISABLED;
  else
    GLOB metronom[MLOESCH].ob_state |= DISABLED;
  dtempo = get_tempo(time);
  if (tae_act->aufloesung == 0)
    tempo = dtempo;
  else
    tempo = dtempo / tae_act->aufloesung;
  sprintf(PTEXT(GLOB metronom, MMM), "%d", tempo);
  sprintf(PTEXT(GLOB metronom, MAUF), "%u", tae_act->aufloesung);
  sprintf(PTEXT(GLOB metronom, MTAKT1), "%2u", tae_act->zaehler);
  sprintf(PTEXT(GLOB metronom, MTAKT2), "%u", tae_act->nenner);
  radio_select(GLOB metronom, MACTIVE, GLOB score.metronom, FALSE);
  ret = formular(GLOB metronom);
  switch (ret)
  {
  case MABB:
    return 0;
  case MOK: /* Mache nichts (ausser der Metronom Ein/Aus \"ubernehmen) */
    break;
  case MLOESCH:
    clear_metronom(tae_act);
    break;
  case MNEU:
    if (tae_act->time != time)
    {
      /*
      ** Neuen allozieren und zusammenh\"angen
      */
      tae_act = (TAKT_EVENT *)malloc(sizeof(TAKT_EVENT));
      if (tae_act == NULL)
      {
        nomem();
        return 0;
      }
      tae_act->prev = tae_pre;
      tae_act->next = tae_pos;
      if (tae_pos != NULL)
        tae_pos->prev = tae_act;
      tae_pre->next = tae_act;

      /*
      ** Zeit eintragen
      */
      tae_act->time = time;
    }

    /*
    ** Werte aus dem Dialog \"ubernehmen
    */
    tae_act->zaehler      = atoi(PTEXT(GLOB metronom, MTAKT1));
    tae_act->nenner       = atoi(PTEXT(GLOB metronom, MTAKT2));
    mmm                   = atoi(PTEXT(GLOB metronom, MMM));
    tae_act->aufloesung   = atoi(PTEXT(GLOB metronom, MAUF));
    if (tae_act->zaehler == 0)
      tae_act->aufloesung = 0;
    /*
    ** mmm == dtempo / aufloesung, nicht
    ** mmm * aufloesung == dtempo, da ja vorher Genauigkeit verloren
    ** gegangen ist (wuerde sonst fast immer das IF durchf\"uhren)
    */
    if (tae_act->aufloesung != 0
        && mmm != (Aint) dtempo / tae_act->aufloesung)
    {
      tempo = mmm * tae_act->aufloesung;
      if (tempo < 32 || tempo > 4260)
      {
        if (tempo)
          form_alert(1,
#ifdef GERMAN
            "[1][Eingegebenes Tempo ung\201ltig!"
            "|Tempo wurde nicht angepasst!][Abbruch]");
#else
            "[1][|New tempo invalid!"
            "|Tempo not changed!][Cancel]");
#endif
      }
      else
      {
        /*
        ** Suche n\"achste Tempoaenderung
        */
        tie_pos = GLOB score.tie_beg;
        while (tie_pos != NULL && tie_pos->time < time)
          tie_pos = tie_pos->next;
        if (tie_pos != NULL)
          schluss = tie_pos->time - 1;
        else
          schluss = 11360;
        /*
        ** Suche n\"achste Note
        */
        noe_pos = GLOB score.noe_beg;
        while (noe_pos != NULL && noe_pos->time < time)
          noe_pos = noe_pos->next;
        /* Ist die Note weiter vorne als die letzte Aenderung? */
        if (noe_pos != NULL && schluss > noe_pos->time - 1)
          schluss = noe_pos->time - 1;
        if (schluss - time > 3)
          blk_chtmap(time, schluss, tempo);
        b_update(BTIMMAPK, scale_time());
      }
    }
    /* Updaten der Information nach Vergessen des Caches */
    GLOB the_takt = -1;
    GLOB the_other_takt = NULL;
    show_time(TAKT, score_time());
    break;
  }

  /* Hole Metronomstatus (f\"ur alle ausser ABBRUCH) */
  GLOB score.metronom = GLOB metronom[MACTIVE].ob_state & SELECTED;
  return 1;
}


Aint calc_takt(Aint x)
{
  TAKT_EVENT *tae_pos, *tae_pre;

  tae_pos = GLOB score.tae_beg;
  tae_pre = NULL;
  while (tae_pos != NULL && tae_pos->time <= x)
  {
    tae_pre = tae_pos;
    tae_pos = tae_pos->next;
  }
  if (tae_pre->aufloesung == 0)
    return 1;
  else
    return (x - tae_pre->time) /
            (tae_pre->zaehler * tae_pre->aufloesung) + 1;
}


TAKT_EVENT *get_takt(Aint time)
{
  TAKT_EVENT *tae_pos, *tae_pre;

  tae_pos = GLOB score.tae_beg;
  tae_pre = NULL;
  while (tae_pos != NULL && tae_pos->time <= time)
  {
    tae_pre = tae_pos;
    tae_pos = tae_pos->next;
  }
  check0(tae_pre == NULL, "(get_takt) error in takt event queue");
  return tae_pre;
}

