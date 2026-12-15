/*
 * block.c: Blockoperationen
 *
 * $Log: block.c,v $
 * Revision 14.12  92/06/23  00:35:43  marcel
 * NeXTified, so that it can be compiled on a NeXT
 *
 * Revision 14.11  92/06/09  03:21:54  marcel
 * First revision with RCS IDs
 *
 */

#ifndef  NORCSID
static char rcsid[] = "$Header: /home/marcel/Atari/Presto/RCS/block.c,v 14.12 92/06/23 00:35:43 marcel Exp $";
#endif

#include "system.h"

#include "presto.h"
#include "musik.h"
#include "update.h"
#include "mdz71.h"

#include "portab.h"
#include "ftools.h"
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <aes.h>
#include <vdi.h>
#include <tos.h>

#include "global.h"
#include "proto.h"

/* ------------------------------------------------------------------------ */

/*
** Folgende #defines sind f\"ur Zugriffe auf Strukturen, die nicht selbst
** bekannt sind, sondern nur deren Offsets
** PTR(zeiger, feld) entspricht zeiger->feld, falls feld selbst ein Zeiger ist
** INT(zeiger, feld) entspricht zeiger->feld, falls feld ein Integer ist
*/
#define PTR(base, offset) (*((void **) (((char *)base) + (offset))))
#define INT(base, offset) (*((Aint   *) (((char *)base) + (offset))))

/*
** blk2_xxx() sind interne Funktionen
*/

/* ------------------------------------------------------------------------ */
















/* Illegal Opcode */
#ifdef Atari
static void illegal(void) 0x4afc;
#endif

Aint check_reg(NOTE_EVENT *pos, char *comment)
{
#if !0
#ifndef NDEBUG
  NOTE_EVENT *prev;

  prev = NULL;
  while (pos != NULL)
  {
#if !0
    check2(pos->prev != prev, "(check_reg) prev falsch (NOTE_EVENT %p in %s)", (void*)pos, comment);
#else
    if (pos->prev != prev)
      illegal();
#endif
    if (prev != NULL)
#if !0
      check2(prev->time > pos->time, "(check_reg) Zeit nicht aufsteigend (NOTE_EVENT %p in %s)", (void*)pos, comment);
#else
      if (prev->time > pos->time)
        illegal();
#endif
    prev = pos;
    pos = pos->next;
  }
#endif
#endif
  return 0;
}

void check_all(void)
{
#define CHECK_REG(x) check_reg(x.noe_beg, #x)
  CHECK_REG(GLOB oper);
  CHECK_REG(GLOB reg_a);
  CHECK_REG(GLOB reg_b);
  CHECK_REG(GLOB reg_c);
  CHECK_REG(GLOB reg_d);
  CHECK_REG(GLOB reg_d);
  CHECK_REG(GLOB reg_e);
  CHECK_REG(GLOB reg_f);
  CHECK_REG(GLOB score);
#undef CHECK_REG

  /* Teste die Subtempos (mt_remove() loescht ungueltige Subtempos) */
  mt_remove(0,0);
  checklicense();	/* Teste noch den Lizenzstring */
  mt_check_st(GLOB xscore.sub_beg, NULL, 1, 11360);
}















void blk2_check(void)
{
  TIME_EVENT *tie_pos;
  Aint i = 0;

  tie_pos = GLOB score.tie_beg;
  while (tie_pos->next != NULL)
  {
    check_(tie_pos->next->time <= tie_pos->time,
           "(blk2_check) Zeit erh\224ht sich nicht (Punkt %hu)", tie_pos->time);
    i++;
    tie_pos = tie_pos->next;
  }
  check_(tie_pos->time != 11360,
         "(blk2_check) letzte Zeit: %hu", tie_pos->time);
}


void blk_show(Aint bild, Aint time, Aint a, Aint e)
/*
** Bedeutung von bild:
** B(V)SCORE:   Nur die Score neu zeichnen
** BTIMMAPK: Nur das Tempo neu zeichnen
** sonst:    beide neu zeichnen
*/
{
  Aint xy[8];

  if (a != 0 && time != 0)
  {
    v_hide_c(GLOB vdi_hand);
    /*
    ** Parameter clippen
    */
    a -= time;
    e -= time;
    if (a < 0)
      a = 0;
    if (e > 568)
      e = 568;

    /*
    ** Zeichnen
    */
    if (a < e)
    {
      xy[0] = xy[4] = FORM_X + 1 + a;
      xy[2] = xy[6] = FORM_X + e;
      if (bild != BSCORE && bild != BVSCORE)
      {
        xy[1] = xy[5] = 399 - TIMEMAPK_Y - 2 - 44;
        xy[3] = xy[7] = 399 - TIMEMAPK_Y - 2;
        vro_cpyfm(GLOB vdi_hand, D_INVERT, xy, &scr_mfdb, &scr_mfdb);
      }
      if (bild != BTIMMAPK)
      {
        if (bild == BVSCORE)
        {
          xy[0] = xy[4] = 1 + a;
          xy[2] = xy[6] = e;
          xy[1] = xy[5] = 1;
          xy[3] = xy[7] = 71;
          vro_cpyfm(GLOB vdi_hand, D_INVERT, xy, &hidden, &hidden);
        }
        else
        {
          xy[1] = xy[5] = 399 - SCORE_Y - 1 - 70;
          xy[3] = xy[7] = 399 - SCORE_Y - 1;
          vro_cpyfm(GLOB vdi_hand, D_INVERT, xy, &scr_mfdb, &scr_mfdb);
        }
      }
    }
    v_show_c(GLOB vdi_hand, 1);
  }
}


void blk2_draw(Aint time, Aint a, Aint e)
{
  v_hide_c(GLOB vdi_hand);
  if (e > 11360)
    e = 11360;
  if (GLOB anfang != 0) /* Vorher schon ein Block */
  {
    if (a == e) /* Leerer Block */
    {
      blk_show(0, time, GLOB anfang, GLOB ende); /* Verstecken */
      GLOB anfang = GLOB ende = 0;
    }
    else /* Sonst beide Enden verl\"angern/verk\"urzen */
    {
      if (a < GLOB anfang)
        blk_show(0, time, a, GLOB anfang);
      if (a > GLOB anfang)
        blk_show(0, time, GLOB anfang, a);
      if (e < GLOB ende)
        blk_show(0, time, e, GLOB ende);
      if (e > GLOB ende)
        blk_show(0, time, GLOB ende, e);
      GLOB anfang = a;
      GLOB ende = e;
    }
  }
  else /* Noch kein Block vorher */
  {
    if (a == e)
      GLOB anfang = GLOB ende = 0;
    else
    {
      blk_show(0, time, a, e);
      GLOB anfang = a;
      GLOB ende = e;
    }
  }
  blk_menu(GLOB anfang != 0); /* Men\"us erlauben/verbieten */
#ifdef TEMP_AWAY
  blk_graphinp(GLOB anfang != 0);
#endif
  v_show_c(GLOB vdi_hand, 1);
}


void blk_start(Aint time, Aint a)
{
  if (GLOB anfang == 0)
    blk2_draw(time, a, time + 568);
  else
    if (a >= GLOB ende)
    { /* Neues Ende setzen, da sonst GLOB anfang > GLOB ende */
      blk_hide(time);
      blk2_draw(time, a, time + 568);
    }
    else
      blk2_draw(time, a, GLOB ende);
}


void blk_end(Aint time, Aint e)
{
  if (GLOB anfang == 0)
    blk2_draw(time, time, e);
  else
    if (e <= GLOB anfang)
    { /* Neuen Anfang setzen */
      blk_hide(time);
      blk2_draw(time, time, e);
    }
    else
      blk2_draw(time, GLOB anfang, e);
}


/*
** Wenn schon versteckt, dann wird der vorherige Block wieder aktiviert
*/
void blk_hide(Aint time)
{
  if (GLOB anfang != 0)
  {
    GLOB old_anf = GLOB anfang;
    GLOB old_end = GLOB ende;
    blk2_draw(time, 0, 0);
  }
  else
  {
    /*
    ** Nicht zur\"uckholen beim Einladen
    */
    if (time != 0)
      blk2_draw(time, GLOB old_anf, GLOB old_end);
  }
}


void blk_ltmap(Aint time)
{
  Aint setto;

  /*
  ** \"Uberhaupt ein Block definiert?
  */
  if (GLOB anfang == 0)
    return;

  switch (formular(GLOB tmapclr))
  {
  case TMCLEAR:   setto = 0; break;
  case TMSET:     setto = atoi(PTEXT(GLOB tmapclr, TMVALUE));
                  if (setto < 32)
                    setto = 32;
                  if (setto > 4096)
                    setto = 4096;
                  break;
  default:        return;
  }
  blk2_ltmap(time, setto);
}

void blk2_ltmap(Aint time, Aint setto)
{
  TIME_EVENT *pos, *nachher, *next;
  Aint a = GLOB anfang;
  Aint e = GLOB ende;

  mt_split_at(a);
  mt_split_at(e);
  mt_remove(a, e);
  
  graf_mouse(HOURGLASS, NULL);
  pos = GLOB score.tie_beg;

  /*
  ** Parameter anpassen (1. und letzter d\"urfen nicht gel\"oscht werden)
  ** oder St\"utzpunkte setzen
  */
  if (setto == 0)
  {
    if (a == 1)
      a = 2;
    else
      t_insert(a - 1, 1);
    if (e >= 11360)
      e = 11359;
    else
      t_insert(e, 1);
  }
  else
  {
    if (a == 1)
      t_insert(a, 1);
    else
      t_insert(a - 1, 2);
    if (e >= 11360)
    {
      e = 11360;
      t_insert(e - 1, 1);
    }
    else
      t_insert(e - 1, 2);
    a++;
    e--;
  }

  /*
  ** Anfang suchen
  */
  while (pos->time < a)
    pos = pos->next;
  nachher = pos->prev;

  /*
  ** l\"oschen (der letzte Event bleibt immer bestehen)
  */
  while (pos->time < e)
  {
    next = pos->next;
    free(pos);
    pos  = next;
  }

  /*
  ** Zusammenh\"angen
  */
  pos->prev = nachher;
  nachher->next = pos;

  /*
  ** Wert wenn n\"otig anpassen
  */
  if (setto != 0)
  {
    pos->tempo = nachher->tempo = setto;
  }

  t_garcol();
  mt_recalc_all(a, e);
  if (GLOB anfang < time + 568 && GLOB ende > time && time != 0)
    b_update(BTIMMAPK, time);

  blk2_check();
  graf_mouse(ARROW, NULL);
}


/*
** Keine eigentliche Blockoperation, aber von \"ahnlichem Aufbau
*/
void blk_chtmap(Aint a, Aint e, Aint tempo)
{
  TIME_EVENT *pos, *vorher, *next;

  graf_mouse(HOURGLASS, NULL);
  mt_split_at(a);
  mt_split_at(e);

  /*
  ** Parameter anpassen (1. und letzter d\"urfen nicht gel\"oscht werden)
  ** oder St\"utzpunkte setzen
  */
  if (a > 1)
    t_insert(a - 1, 2);
  else
    a = 2;
  if (e < 11360)
    t_insert(e, 2);
  else
    e = 11359;

  /*
  ** Anfang suchen
  */
  pos = GLOB score.tie_beg;
  while (pos->time <= a)
    pos = pos->next;
  vorher = pos->prev;

  /*
  ** l\"oschen (der letzte Event bleibt immer bestehen)
  */
  while (pos->time < e)
  {
    next = pos->next;
    free(pos);
    pos = next;
  }

  /*
  ** Zusammenh\"angen
  */
  pos->prev = vorher;
  vorher->next = pos;

  /*
  ** Zeit des letzten Ereignisses anpassen
  */
  pos->tempo = vorher->tempo = tempo;
  t_garcol();
  mt_recalc_all(a, e);
  blk2_check();
  graf_mouse(ARROW, NULL);
}


double tt_dialog(void)
{
  double faktor;
  Aint i;
  char   *input;

  /*
  ** \"Uberhaupt ein Block definiert?
  */
  if (GLOB anfang == 0)
    return 0.0;

  /*
  ** Eingabe machen (lassen)
  */
  if (formular(GLOB tempot) == TTABB)
    return 0.0;

  /*
  ** Hinter dem logischen Stringende mit \0-en auff\"ullen
  */
  input  = PTEXT(GLOB tempot, TTWERT);
  for (i = 0; i < 4; i++)
    if (input[i] == '\0')
      input[i+1] = '\0';

  /*
  ** In eine Fliesskommazahl umrechnen
  */
  /* Zwei Vorkommastellen */
  if (*input >= '0' && *input <= '9')
    faktor = (double) (*input - '0');
  else
    faktor = 0.0;
  input++;
  if (*input >= '0' && *input <= '9')
    faktor = 10.0 * faktor + (double) (*input - '0');
  input++;
  if (*input >= '0' && *input <= '9')
    faktor += 0.1 * (double) (*input - '0');
  input++;
  if (*input >= '0' && *input <= '9')
    faktor += 0.01 * (double) (*input - '0');
  input++;
  if (*input >= '0' && *input <= '9')
    faktor += 0.001 * (double) (*input - '0');

  if (faktor == 0.0)
  {
#ifdef GERMAN
    form_alert(1, "[1][|Ung\201ltiger Wert!][Cancel]");
#else
    form_alert(1, "[1][|Invalid value!][Cancel]");
#endif
    return 0.0;
  }

  if (GLOB tempot[TTINVERS].ob_state & SELECTED)
    faktor = (double) 1.0 / faktor;
  return faktor;
}



void blk2_ttmap(Aint time, double faktor)
{
  TIME_EVENT *pos;

  if (faktor <= 0.0)
    return;

  mt_split_at(GLOB anfang);
  mt_split_at(GLOB ende);

  graf_mouse(HOURGLASS, NULL);
  pos = GLOB score.tie_beg;

  /*
  ** St\"utzpunkte setzen
  */
  if (GLOB anfang != 1)
    t_insert(GLOB anfang - 1, 2);
  if (GLOB ende <= 11360)
    t_insert(GLOB ende - 1, 2);

  /*
  ** Anfang suchen
  */
  while (pos != NULL && pos->time < GLOB anfang)
    pos = pos->next;

  /*
  ** Transponieren (letzter u.U. auch, deshalb Test auf pos != NULL)
  */
  while (pos != NULL && pos->time < GLOB ende)
  {
    pos->tempo = (unsigned Aint) ((double) pos->tempo * faktor);
    if ((unsigned) pos->tempo < 32)
      pos->tempo = 32;
    if ((unsigned) pos->tempo > 4260)
      pos->tempo = 4260;
    pos = pos->next;
  }

  t_garcol();
  mt_recalc_all(GLOB anfang, GLOB ende);
  if (GLOB anfang < time + 568 && GLOB ende > time && time != 0)
    b_update(BTIMMAPK, time);
  graf_mouse(ARROW, NULL);
}

void blk_ttmap(Aint time)
{
  double faktor;

  faktor = tt_dialog();
  if (faktor > 0.0)
    blk2_ttmap(time, faktor);
}


static void blk2_erase(Aint a, Aint e)
{
  NOTE_EVENT *noe_pos, *noe_pre, *noe_next;
  TIME_EVENT *tie_pos, *tie_pre, *tie_next;
  Aint i;

  /*
  ** \"Uberhaupt ein Block definiert?
  */
  if (a == 0)
    return;

  mt_split_at(a);
  mt_split_at(e);

  /*
  ** Zuerst die Noten l\"oschen
  */
  noe_pos = GLOB score.noe_beg;
  while (noe_pos != NULL && noe_pos->time < a)
    noe_pos = noe_pos->next;

  if (noe_pos != NULL)
  {
    noe_pre = noe_pos->prev;

    /*
    ** L\"oschen (alle Noten!)
    */
    while (noe_pos != NULL && noe_pos->time < e)
    {
      noe_next = noe_pos->next;
      free(noe_pos);
      noe_pos = noe_next;
    }

    /*
    ** Wieder zusammenh\"angen
    */
    if (noe_pre != NULL)
      noe_pre->next = noe_pos;
    else
      GLOB score.noe_beg = GLOB score.noe_pos = noe_pos;
    if (noe_pos != NULL)
      noe_pos->prev = noe_pre;

    /*
    ** Zeiten aller nachfolgenden Noten korrigieren
    */
    while (noe_pos != NULL)
    {
      noe_pos->time -= (e - a);
      noe_pos = noe_pos->next;
    }
  }


  /*
  ** Und jetzt noch das Tempo l\"oschen
  */

  /*
  ** St\"utzpunkte setzen (falls n\"otig)
  */
  if (a != 1)
    t_insert(a - 1, 1);
  if (e < 11360)
    t_insert(e, 1);

  /*
  ** Anfang suchen
  */
  tie_pos = GLOB score.tie_beg;
  while (tie_pos->time < a)
    tie_pos = tie_pos->next;

  if (tie_pos != NULL)
  {
    tie_pre = tie_pos->prev;

    /*
    ** l\"oschen
    */
    while (tie_pos != NULL && tie_pos->time < e)
    {
      tie_next = tie_pos->next;
      free(tie_pos);
      tie_pos = tie_next;
    }

    /*
    ** Zusammenh\"angen
    */
    if (tie_pre != NULL)
      tie_pre->next = tie_pos;
    else
      GLOB score.tie_beg = GLOB score.tie_pos = tie_pos;
    if (tie_pos != NULL)
      tie_pos->prev = tie_pre;

    /*
    ** Zeiten aller nachfolgenden Tempowechsel korrigieren
    */
    while (tie_pos != NULL)
    {
      tie_pos->time -= (e - a);
      tie_pos = tie_pos->next;
    }

    /*
    ** Eventuell gel\"oschter erster Event wieder einrichten
    ** (Nur n\"otig, wenn ganzer Bereich [1..11360] gel\"oscht wurde)
    */
    tie_pos = GLOB score.tie_beg;
    if (tie_pos == NULL)
    {
      GLOB score.tie_beg = GLOB score.tie_pos = tie_pos =
        (TIME_EVENT *) malloc(sizeof(TIME_EVENT));
      if (tie_pos == NULL)
      {
        nomem();
        return;
      }
      *tie_pos = s_beg_time;
    }

    /*
    ** Neuen letzten Event einrichten, dazu bisherigen letzten
    ** Event kopieren und neu verketten
    */
    while (tie_pos->next != NULL)
      tie_pos = tie_pos->next;
    tie_next = (TIME_EVENT *) malloc(sizeof(TIME_EVENT));
    if (tie_next == NULL)
    {
      nomem();
      tie_next->time = 11360; /* Rettungsversuch (Was soll das ausser Bomben?) */
      return;
    }
    *tie_next = *tie_pos;
    tie_next->time = 11360;
    tie_next->prev = tie_pos;
    tie_next->next = NULL;
    tie_pos->next = tie_next;
  }

  mt_split_at(a);
  mt_split_at(e);
/* falsch! mt_split_at(11360 - (e - a)); */
  mt_remove(a, e);
  /* Aus irgendwelchen Gruenden kann e 11361 werden... */
  if (e < 11360)
    mt_move(e, 11360, a);

  /*
  ** Die Controllerdaten l\"oschen
  */
  for (i = 0; i < CONTENTRIES; i++)
    cd_delete(a, e, i, TRUE);

  /*
  ** Performance und Takte l\"oschen
  */
  blk_ptdel(a == 1 ? 2 : a, e);
  mt_recalc_all(a, e);
}


void blk_erase(Aint time)
{
  /*
  ** \"Uberhaupt ein Block definiert?
  */
  if (GLOB anfang == 0)
    return;

  graf_mouse(HOURGLASS, NULL);

  blk2_erase(GLOB anfang, GLOB ende);

  GLOB anfang = GLOB ende = 0; /* Blockmarken l\"oschen */
  blk_menu(FALSE);
#ifdef TEMP_AWAY
  blk_graphinp(FALSE);
#endif
  t_garcol();
  if (time != 0)
  {
    b_update(BTIMESCA, 0);
    b_update(BMETRO, time);
    b_update(BSCORE, time);
    p_update(time);
    b_update(BTIMMAPK, time);
  }
  blk2_check();
  graf_mouse(ARROW, NULL);
}


static bool warn(const char *text, bool *warned)
{
  char buf[200];

  if (!*warned)
  {
    *warned = TRUE;
    strcpy(buf, "[1][|");
    strcat(buf, text);
#ifdef GERMAN
    strcat(buf, "][ Weiter |Cancel]");
#else
    strcat(buf, "][Continue|Cancel]");
#endif
    if (form_alert(2, buf) == 2)
      return FALSE;
    else
      return TRUE;
  }
  else
    return TRUE;
}

static TAKT_EVENT *dup_takt(Aint time)
{
  TAKT_EVENT *tae_neu, *tae;

  tae = get_takt(time);
  if (tae->time != time)/* Nur dann neu generieren */
  {
    tae_neu = (TAKT_EVENT *) malloc(sizeof(TAKT_EVENT));
    if (tae_neu == NULL)
    {
      nomem();
      return NULL;
    }
    tae_neu->time = time;
    tae_neu->zaehler = tae->zaehler;
    tae_neu->nenner  = tae->nenner;
    tae_neu->aufloesung=tae->aufloesung;
    tae_neu->prev = tae;
    tae_neu->next = tae->next;
    if (tae->next != NULL)
      tae->next->prev   = tae_neu;
    tae->next     = tae_neu;
    return tae_neu;
  }
  else
    return tae;
}

void blk2_dtmap(Aint time)
{
  bool dehn;
  Aint  faktor, delta, i;
  NOTE_EVENT *noe_pos, *noe;
  TIME_EVENT *tie_pos, *tie;
  TAKT_EVENT *tae_pos, *tae;
  PERF_EVENT *pee_pos, *pee;
  CONT_EVENT *coe;

  if (GLOB anfang == 0)
    return;
  if (formular(GLOB tempod) != TDOK)
    return;

  mt_split_at(GLOB anfang);
  mt_split_at(GLOB ende);

  dehn   = GLOB tempod[TDDEHN].ob_state & SELECTED;
  faktor = atoi(PTEXT(GLOB tempod, TDFAKTOR));
  if (faktor <= 1)
  {
#ifdef GERMAN
    form_alert(1, "[1][|Dieser Faktor ist unsinnig! ][Cancel]");
#else
    form_alert(1, "[1][|Invalid value! ][Cancel]");
#endif
    return;
  }

  /* Get pos of first interesting Takt Event */
  tae_pos = get_takt(GLOB anfang);

  /* Get pos of first interesting Perf Event */
  pee_pos = GLOB score.pee_beg;
  while (pee_pos != NULL && pee_pos->time <= GLOB anfang)
    pee_pos = pee_pos->next;

  /* Get pos of first interesting Note Event */
  noe_pos = GLOB score.noe_beg;
  while (noe_pos != NULL && noe_pos->time < GLOB anfang)
    noe_pos = noe_pos->next;

  /* Get pos of first interesting Time Event */
  /*
  ** St\"utzpunkte setzen
  */
  if (GLOB anfang != 1)
    t_insert(GLOB anfang - 1, 2);
  if (GLOB ende <= 11360)
    t_insert(GLOB ende - 1, 2);
  tie_pos = GLOB score.tie_beg;
  while (tie_pos != NULL && tie_pos->time < GLOB anfang)
    tie_pos = tie_pos->next;

  /* Save them for later */
  noe = noe_pos;
  tie = tie_pos;
  tae = tae_pos;
  pee = pee_pos;

  /* Perform some sanity checks */
  if (dehn)
  {
    bool dauer_warn = FALSE, fast_warn = FALSE;

    if (GLOB anfang + (GLOB ende - GLOB anfang) * faktor > 11360)
    {
#ifdef GERMAN
      form_alert(1, "[1][|Block zu lang |f\201r diesen Faktor!][Cancel]");
#else
      form_alert(1, "[1][|Block too long |for this factor!][Cancel]");
#endif
      return;
    }
    while (tae != NULL && tae->time < GLOB ende)
    {
      if (tae->aufloesung * faktor > 99)  /* Platz im Textfeld */
      {
#ifdef GERMAN
        form_alert(1, "[1][|Taktaufl\224sung zu hoch |f\201r diesen Faktor!][Abbruch]");
#else
        form_alert(1, "[1][|Bar resolution too |high for this factor!][Cancel]");
#endif
        return;
      }
      tae = tae->next;
    }
    while (noe != NULL && noe->time < GLOB ende)
    {
      if (noe->dauer * faktor > 71)
#ifdef GERMAN
        if (!warn("Noten m\201ssen gek\201rzt |werden!", &dauer_warn))
#else
        if (!warn("Notes have to be |shortened!", &dauer_warn))
#endif
          return;
      noe = noe->next;
    }
    if (noe != NULL)
    {
      while (noe->next != NULL)
        noe = noe->next;
      /* Letzte Note testen */
      if (noe->time + (GLOB ende - GLOB anfang) * (faktor - 1) > 11360)
      {
#ifdef GERMAN
        form_alert(1, "[1][|Noten w\201rden \201ber das Ende |der Score hinausgeschoben! ][Abbruch]");
#else
        form_alert(1, "[1][|Notes would be moved beyond |then end of the global score! ][Cancel]");
#endif
        return;
      }
    }
    while (tie != NULL && tie->time < GLOB ende)
    {
      if (tie->tempo * faktor > 4260)
#ifdef GERMAN
        if (!warn("Die Geschwindigkeit muss |stellenweise verringert werden!", &fast_warn))
#else
        if (!warn("The tempo needs to be |slowed down partially!", &fast_warn))
#endif
          return;
      tie = tie->next;
    }
  }
  else /* stauch */
  {
    bool dauer_warn = FALSE, ez_warn = FALSE, slow_warn = FALSE, time_warn = FALSE;
    Aint  offset, last;

    if ((GLOB ende - GLOB anfang) < faktor)
    {
#ifdef GERMAN
      form_alert(1, "[1][|Block zu kurz f\201r |diesen Faktor!][Abbruch]");
#else
      form_alert(1, "[1][|Block too short for |this factor!][Cancel]");
#endif
      return;
    }
    while (tae != NULL && tae->time < GLOB ende)
    {
      if (tae->aufloesung < faktor) /* Platz im Textfeld */
      {
#ifdef GERMAN
        form_alert(1, "[1][|Taktaufl\224sung zu niedrig |f\201r diesen Faktor! ][Abbruch]");
#else
        form_alert(1, "[1][|Bar resolution too |low for this factor! ][Cancel]");
#endif
        return;
      }
      tae = tae->next;
    }

    if (noe != NULL)
      offset = (noe->time - GLOB anfang) % faktor;
    while (noe != NULL && noe->time < GLOB ende)
    {
      if (noe->dauer % faktor != 0)
#ifdef GERMAN
        if (!warn("Notendauern werden gerundet! ", &dauer_warn))
#else
        if (!warn("Note lengths will |be rounded! ", &dauer_warn))
#endif
          return;
      if ((noe->time - GLOB anfang) % faktor != offset)
#ifdef GERMAN
        if (!warn("Einsatzzeiten werden gerundet |und k\224nnen dabei zusammenfallen!", &ez_warn))
#else
        if (!warn("Onsets will be rounded |and may fall together!", &ez_warn))
#endif
          return;
      noe = noe->next;
    }

    last = -faktor;  /* Zu klein, um mit irgendwas zusammenzufallen */
    while (tie != NULL && tie->time < GLOB ende)
    {
      if (tie->tempo / faktor < 32)
#ifdef GERMAN
        if (!warn("Die Geschwindigkeit muss |stellenweise erh\224ht werden!", &slow_warn))
#else
        if (!warn("The tempo will be |accelerated partially!", &slow_warn))
#endif
          return;
      if ((last - GLOB anfang) / faktor == (tie->time - GLOB anfang) / faktor
          && GLOB ende - last < faktor)
#ifdef GERMAN
        if (!warn("Punkte der Tempokurve |werden zusammenfallen!", &time_warn))
#else
        if (!warn("Points in the tempo |will fall together!", &time_warn))
#endif
          return;
      last = tie->time;
      tie = tie->next;
    }
  }

  graf_mouse(HOURGLASS, NULL);

  /* Get most of them back */
  noe = noe_pos;
  tie = tie_pos;
  pee = pee_pos;

  /* Der Benutzer hat sich mit allem zufriedengegeben: Do it! */
  if (dehn)
  {
    /* Differenz f\201r alle Events hinter GLOB ende */
    delta = (GLOB ende - GLOB anfang) * (faktor - 1);

    /* Letzten Teil "reinigen" */
    blk2_erase(11360 - delta, 11360);

    /* Takte generieren */
    if (dup_takt(GLOB ende) == NULL)
      return;
    tae = dup_takt(GLOB anfang);
    if (tae == NULL)
      return;
    /* Takte anpassen */
    while (tae != NULL && tae->time < GLOB ende)
    {
      tae->time += (tae->time - GLOB anfang) * (faktor - 1);
      tae->aufloesung *= faktor;
      tae = tae->next;
    }
    while (tae != NULL)
    {
      tae->time += delta;
      tae = tae->next;
    }

    /* Noten anpassen */
    while (noe != NULL && noe->time < GLOB ende)
    {
      noe->time  += (noe->time - GLOB anfang) * (faktor - 1);
      noe->dauer *= faktor;
      if (noe->dauer > 71)
        noe->dauer = 71;
      noe = noe->next;
    }
    while (noe != NULL)
    {
      noe->time += delta;
      noe = noe->next;
    }

    /* Tempo anpassen */
    while (tie != NULL && tie->time < GLOB ende)
    {
      /* Letzten Stuetzpunkt bis gerade vor das Ende schieben */
      /* Wunsch Mundigl */
      if (tie->time == GLOB ende - 1)
        tie->time  += (tie->time - GLOB anfang + 1) * (faktor - 1);
      else
        tie->time  += (tie->time - GLOB anfang) * (faktor - 1);
      tie->tempo *= faktor;
      if (tie->tempo > 4260)
        tie->tempo = 4260;
      tie = tie->next;
    }
    while (tie != NULL)
    {
      tie_pos = tie->next;
      if (tie->time < 11360)
        tie->time += delta;
      check_(tie->time > 11360, "(blk2_dtmap) Tempozeit zu gross (%hu)", tie->time);
      if (tie->time == 11360 && tie->next != NULL)
      {
        /* Aush\"angen */
        tie->prev->next = tie->next;
        tie->next->prev = tie->prev;
        free(tie);
      }
      tie = tie_pos;
    }
    
    /* Controller anpassen */
    for (i = 0; i < CONTENTRIES; i++)
    {
      coe = GLOB xscore.coe_beg[i];
      while (coe != NULL && coe->time < GLOB anfang)
        coe = coe->next;
      while (coe != NULL && coe->time < GLOB ende)
      {
        coe->time += (coe->time - GLOB anfang) * (faktor - 1);
        coe = coe->next;
      }
      while (coe != NULL)
      {
        coe->time += delta;
        coe = coe->next;
      }
    }

    /* Subtempo anpassen */
    mt_dehn(GLOB anfang, GLOB ende, faktor, delta);

    /* Performances anpassen */
    while (pee != NULL && pee->time < GLOB ende)
    {
      pee->time  += (pee->time - GLOB anfang) * (faktor - 1);
      pee = pee->next;
    }
    while (pee != NULL)
    {
      pee->time += delta;
      pee = pee->next;
    }
  }
  else /* stauch */
  {
    /* Differenz f\"ur alle Events hinter GLOB ende */
    delta = (GLOB ende - GLOB anfang) / faktor - (GLOB ende - GLOB anfang);

    /* Takte generieren */
    if (dup_takt(GLOB ende) == NULL)
      return;
    tae = dup_takt(GLOB anfang);
    if (tae == NULL)
      return;
    /* Takte anpassen */
    while (tae != NULL && tae->time < GLOB ende)
    {
      tae->time = GLOB anfang + (tae->time - GLOB anfang) / faktor;
      tae->aufloesung /= faktor;
      tae = tae->next;
    }
    while (tae != NULL)
    {
      tae->time += delta;
      tae = tae->next;
    }

    /* Noten anpassen */
    while (noe != NULL && noe->time < GLOB ende)
    {
      noe->time = GLOB anfang + (noe->time - GLOB anfang) / faktor;
      noe->dauer /= faktor;
      if (noe->dauer == 0)
        noe->dauer = 1;
      noe = noe->next;
    }
    while (noe != NULL)
    {
      noe->time += delta;
      noe = noe->next;
    }

    /* Tempo anpassen */
    while (tie != NULL && tie->time < GLOB ende)
    {
      tie->time = GLOB anfang + (tie->time - GLOB anfang) / faktor;
      tie->tempo /= faktor;
      if (tie->tempo < 32)
        tie->tempo = 32;
      tie_pos = tie->next;
      if (tie->prev != NULL && tie->prev->time == tie->time)
      {
        /* Zwei Tempopunkte am selben Ort, neuen l\"oschen */
        /* Hat garantiert einen prev */
        tie->prev->next = tie->next;
        if (tie->next != NULL)
          tie->next->prev = tie->prev;
        free(tie);
      }
      tie = tie_pos;
    }
    while (tie != NULL)
    {
      tie_pos = tie->next;
      if (tie->time < 11360)
        tie->time += delta;
      tie_pos = tie->next;

      /* Der erste Event nach Blockende kann noch mit dem letzten im Block
      ** kollidieren. Am einfachsten geschieht der Test allerdings hier...
      */
      if (tie->prev != NULL && tie->prev->time == tie->time)
      {
        /* Zwei Tempopunkte am selben Ort -> aufraeumen */
        /* Hat garantiert einen prev */
        /* Zuerst versuchen, den Vorgaenger eins zurueckzuschieben */
        if (tie->prev->prev != NULL
         && tie->prev->prev->time != tie->prev->time - 1)
        {
          /* Wir haben noch Platz eins vorher, also zurueckverschieben */
          tie->prev->time--;
        }
        else
        {
          /* Zustand: Events an (evt.)t-1, t, t */
          /* Aufgabe: Vorgaenger (ersten an t) loeschen */
          /* tie zeigt auf zweiten an t */
          if (tie->prev->prev == NULL)
          {
            /* Erstes, gar keinen an t-1 */
            GLOB score.tie_beg = tie->prev;
            free(tie->prev);
            tie->prev = NULL;
          }
          else
          {
            /* Hat einen Vorgaenger: Aushaengen und freigeben */
            tie = tie->prev; /* Einen zurueck */
            tie->prev->next = tie->next;
            tie->next->prev = tie->prev;
            free(tie);
          }
        }
      }
      tie = tie_pos;
    }

    /* Controller anpassen */
    for (i = 0; i < CONTENTRIES; i++)
    {
      coe = GLOB xscore.coe_beg[i];
      while (coe != NULL && coe->time < GLOB anfang)
        coe = coe->next;
      while (coe != NULL && coe->time < GLOB ende)
      {
        coe->time = GLOB anfang + (coe->time - GLOB anfang) / faktor;
        coe = coe->next;
      }
      while (coe != NULL)
      {
        coe->time += delta;
        coe = coe->next;
      }
    }

    /* Subtempo anpassen (delta ist negativ) */
    mt_stauch(GLOB anfang, GLOB ende, faktor, delta);

    /* Performances anpassen */
    while (pee != NULL && pee->time < GLOB ende)
    {
      pee->time = GLOB anfang + (pee->time - GLOB anfang) / faktor;
      pee = pee->next;
    }
    while (pee != NULL)
    {
      pee->time += delta;
      pee = pee->next;
    }
  }

  GLOB ende += delta;
  mt_recalc_all(GLOB anfang, 11360);
  if (time != 0)
  {
    b_update(BTIMESCA, 0);
    b_update(BMETRO, time);
    b_update(BSCORE, time);
    p_update(time);
    b_update(BTIMMAPK, time);
  }
}


void blk_dtmap(Aint time)
{
  blk2_dtmap(time);
  blk2_check();
  t_garcol();
  check_all();
  graf_mouse(ARROW, NULL);
}


void blk_transpo(Aint time)
{
  NOTE_EVENT *pos, *old;
  Aint delta, wert;

  /*
  ** \"Uberhaupt ein Block definiert?
  */
  if (GLOB anfang == 0)
    return;

  /*
  ** Eingabe machen (lassen)
  */
  if (formular(GLOB transpo) != TOK)
    return;
  delta = atoi(PTEXT(GLOB transpo, TWERT));
  if (GLOB transpo[TRINVERS].ob_state & SELECTED)
    delta = -delta;

  graf_mouse(HOURGLASS, NULL);

  /*
  ** Anfang suchen
  */
  pos = GLOB score.noe_beg;
  while (pos != NULL && pos->time < GLOB anfang)
    pos = pos->next;

  /*
  ** Transponieren (letzter u.U. auch, deshalb Test auf pos != NULL)
  */
  while (pos != NULL && pos->time < GLOB ende)
  {
    old = pos;
    pos = pos->next;

    if (GLOB score.enabled[old->sound - 1])
    {
      wert = get_note_wert(old, GLOB grachse);
      wert += delta;
      if (GLOB transpo[TRMAX].ob_state & SELECTED)
      {
        if (wert > 71) wert = 71;
         if (wert < 1)  wert = 1;
        set_note_wert(old, GLOB grachse, wert);
      }
      if (GLOB transpo[TRROT].ob_state & SELECTED)
      {
        if (wert > 71) wert -= 71;
         if (wert < 1)  wert += 71;
        set_note_wert(old, GLOB grachse, wert);
      }
      if (GLOB transpo[TRDEL].ob_state & SELECTED)
      {
        if (wert > 71 || wert < 1)
           del_noe(&GLOB score.noe_beg, old);
         else
          set_note_wert(old, GLOB grachse, wert);
      }
    }
  }

  if (GLOB anfang < time + 568 && GLOB ende > time && time != 0)
  {
    b_update(BSCORE, time);
    p_update(time);
  }
  graf_mouse(ARROW, NULL);
}


void blk_umkehr(Aint time)
{
  NOTE_EVENT *pos;

  /*
  ** \"Uberhaupt ein Block definiert?
  */
  if (GLOB anfang == 0)
    return;

  graf_mouse(HOURGLASS, NULL);
  /*
  ** Anfang suchen
  */
  pos = GLOB score.noe_beg;
  while (pos != NULL && pos->time < GLOB anfang)
    pos = pos->next;

  /*
  ** Umkehr
  */
  while (pos != NULL && pos->time < GLOB ende)
  {
    if (GLOB score.enabled[pos->sound - 1])
      set_note_wert(pos, GLOB grachse,
                    71 + 1 - get_note_wert(pos, GLOB grachse));
    pos = pos->next;
  }

  if (GLOB anfang < time + 568 && GLOB ende > time && time != 0)
  {
    b_update(BSCORE, time);
    p_update(time);
  }
  graf_mouse(ARROW, NULL);
}


void blk_remap(Aint time, Aint a, Aint e, Aint sound)
{
  NOTE_EVENT *pos;
  Aint von, bis, wert;

  /*
  ** \"Uberhaupt ein Block definiert?
  */
  if (a == 0)
    return;

  if (formular(GLOB selectdial) != SOK)
    return;
  von = atoi(PTEXT(GLOB selectdial, SVON));
  bis = atoi(PTEXT(GLOB selectdial, SBIS));

  graf_mouse(HOURGLASS, NULL);
  /*
  ** Anfang suchen
  */
  pos = GLOB score.noe_beg;
  while (pos != NULL && pos->time < a)
    pos = pos->next;

  /*
  ** Ikon \"andern
  */
  while (pos != NULL && pos->time < e)
  {
    if (GLOB score.enabled[pos->sound - 1])
    {
      wert = get_note_wert(pos, GLOB grachse);
      if (wert >= von && wert <= bis)
        pos->sound = sound;
    }
    pos = pos->next;
  }

  /*
  ** Nur neuzeichnen, wenn das neue Ikon disabled ist
  */
  if (a < time + 568 && e > time
      && time != 0 && !GLOB score.enabled[sound - 1])
  {
    b_update(BSCORE, time);
    p_update(time);
  }
  graf_mouse(ARROW, NULL);
}


void blk_delete(Aint time)
{
  NOTE_EVENT *pos, *next;

  /*
  ** \"Uberhaupt ein Block definiert?
  */
  if (GLOB anfang == 0)
    return;

  graf_mouse(HOURGLASS, NULL);

  /*
  ** Anfang suchen
  */
  pos = GLOB score.noe_beg;
  while (pos != NULL && pos->time < GLOB anfang)
    pos = pos->next;

  /*
  ** L\"oschen
  */
  while (pos != NULL && pos->time < GLOB ende)
  {
    next = pos->next;
    if (GLOB score.enabled[pos->sound - 1])
    {
      if (pos->prev != NULL)
        pos->prev->next = next;
      else
        GLOB score.noe_beg = GLOB score.noe_pos = next;
      if (pos->next != NULL)
        pos->next->prev = pos->prev;
      free(pos);
    }
    pos = next;
  }

  mt_recalc_all(GLOB anfang, GLOB ende);
  if (GLOB anfang < time + 568 && GLOB ende > time && time != 0)
  {
    b_update(BTIMESCA, 0);
    b_update(BSCORE, time);
    p_update(time);
  }
  blk2_check();
  graf_mouse(ARROW, NULL);
}


static CONT_EVENT *blk2_krebs_cd(CONT_EVENT *coe, Aint a, Aint e)
{
  CONT_EVENT *coe_beg, *coe_pos, *coe_end, *coe_swap;
  
  /*
  ** Anfang suchen
  */
  coe_beg = coe;
  while (coe_beg->time < GLOB anfang)
    coe_beg = coe_beg->next;

  /*
  ** und austauschen
  */
  coe_pos = coe_beg;
  coe_end = NULL;
  while (coe_pos != NULL && coe_pos->time < GLOB ende)
  {
    /*
    ** Umkehren: Zeit und Pointer tauschen
    ** (-1 f\"ur invertierbare Funktion n\"otig,
    ** da 'ende' nicht im Block drin ist)
    */
    coe_pos->time = (a + e) - coe_pos->time - 1;
    coe_swap = coe_pos->next;
    coe_pos->next = coe_pos->prev;
    coe_pos->prev = coe_swap;

    coe_end = coe_pos;
    coe_pos = coe_pos->prev; /* Der ehemalige 'next'-Pointer... */
  }

  /*
  ** Nun wieder neu einketten
  **
  ** Vorsicht:
  **
  ** - prev und next sind im Moment teilweise falsch herum!
  ** - coe_end zeigt auf den chronologisch ersten,
  **   coe_beg auf den letzten!
  */
  if (coe_end != NULL) /* \"Uberhaupt etwas vorhanden? */
  {
    /*
    ** Zuerst die Pointer der ge\"anderten Teilkette
    */
    coe_swap = coe_beg->next;
    coe_beg->next = coe_end->prev;
    coe_end->prev = coe_swap;

    /*
    ** Und nun die Pointer des Restes
    */
    if (coe_beg->next != NULL)
      coe_beg->next->prev = coe_beg;
    if (coe_end->prev != NULL)
      coe_end->prev->next = coe_end;
    else
      coe = coe_end; /* Anfang mitbetroffen */
  }
  return coe;
}

void blk_krebs(Aint time)
{
  NOTE_EVENT *noe_pos, *noe_next;
  NOTE_EVENT sent0, sent1;
  TIME_EVENT *tie_beg, *tie_end, *tie_pos, *tie_swap;
  REG reg;
  Aint i;

  /*
  ** \"Uberhaupt ein Block definiert?
  */
  if (GLOB anfang == 0)
    return;

  mt_split_at(GLOB anfang);
  mt_split_at(GLOB ende);

  graf_mouse(HOURGLASS, NULL);

  /*
  ** Minikette aus Sentinels initialisieren
  */
  reg.time = 1;
  reg.noe_beg = &sent0;
  reg.noe_pos = &sent0;

  sent0.time = 0;
  sent0.prev = NULL;
  sent0.next = &sent1;

  sent1.time = 11361;
  sent1.prev = &sent0;
  sent1.next = NULL;

  /*
  ** Anfang suchen
  */
  noe_pos = GLOB score.noe_beg;
  while (noe_pos != NULL && noe_pos->time < GLOB anfang)
    noe_pos = noe_pos->next;

  /*
  ** In das Register hin\"uberschieben
  */
  while (noe_pos != NULL && noe_pos->time < GLOB ende)
  {
    noe_next = noe_pos->next;
    if (GLOB score.enabled[noe_pos->sound - 1]
        && noe_pos->time + noe_pos->dauer <= GLOB ende)
        /* <= wegen -1 (siehe unten) */
    {
      /*
      ** Aush\"angen
      **/
      if (noe_pos->prev != NULL)
        noe_pos->prev->next = noe_next;
      else
        GLOB score.noe_beg = GLOB score.noe_pos = noe_next;
      if (noe_pos->next != NULL)
        noe_pos->next->prev = noe_pos->prev;

      /*
      ** Zeit \"andern (-1 ist hier nicht n\"otig, da schon eine Dauer
      ** von mindestens einer Einheit einbezogen ist)
      */
      noe_pos->time = (GLOB anfang + GLOB ende)
                      - (noe_pos->time + noe_pos->dauer);

      /*
      ** Nach vorne wandern und Einf\"ugeposition suchen
      */
      while (reg.noe_pos->time > noe_pos->time)
        reg.noe_pos = reg.noe_pos->prev;

      /*
      ** Nach hinten wandern und Einf\"ugeposition suchen
      */
      while (reg.noe_pos->next->time < noe_pos->time)
        reg.noe_pos = reg.noe_pos->next;

      /*
      ** Einh\"angen (richtig sortiert)
      */
      noe_pos->prev = reg.noe_pos;
      noe_pos->next = reg.noe_pos->next;
      reg.noe_pos->next->prev = noe_pos;
      reg.noe_pos->next = noe_pos;
    }
    noe_pos = noe_next;
  }

  /*
  ** Sentinels entfernen
  */
  /*
  ** Ersten ausketten
  */
  reg.noe_beg = reg.noe_pos = reg.noe_beg->next;
  reg.noe_beg->prev = NULL;

  /*
  ** Letzten suchen
  */
  while (reg.noe_pos->next != NULL)
    reg.noe_pos = reg.noe_pos->next;

  /*
  ** Einziger? Dann nichts machen (kein echter Event)
  */
  if (reg.noe_pos->prev != NULL)
  {
    reg.noe_pos->prev->next = NULL;
    merge_score(&reg);
  }

  /* Controllerdaten spiegeln */
  for (i = 0; i < CONTENTRIES; i++)
  {
    if (GLOB xscore.coe_beg[i] != 0)
      GLOB xscore.coe_beg[i] = blk2_krebs_cd(GLOB xscore.coe_beg[i],
		                             GLOB anfang, GLOB ende);
  }

  /*
  ** Nun zum Tempo:
  **
  ** zuerst St\"utzpunkte setzen
  */
  if (GLOB anfang != 1)
    t_insert(GLOB anfang - 1, 2);
  if (GLOB ende < 11360)
    t_insert(GLOB ende - 1, 2);

  /*
  ** Anfang suchen
  */
  tie_beg = GLOB score.tie_beg;
  while (tie_beg->time < GLOB anfang)
    tie_beg = tie_beg->next;

  /*
  ** und austauschen
  */
  tie_pos = tie_beg;
  tie_end = NULL;
  while (tie_pos != NULL && tie_pos->time < GLOB ende)
  {
    /*
    ** Umkehren: Zeit und Pointer tauschen
    ** (-1 f\"ur invertierbare Funktion n\"otig,
    ** da 'ende' nicht im Block drin ist)
    */
    tie_pos->time = (GLOB anfang + GLOB ende) - tie_pos->time - 1;
    tie_swap = tie_pos->next;
    tie_pos->next = tie_pos->prev;
    tie_pos->prev = tie_swap;

    tie_end = tie_pos;
    tie_pos = tie_pos->prev; /* Der ehemalige 'next'-Pointer... */
  }

  /*
  ** Nun wieder neu einketten
  **
  ** Vorsicht:
  **
  ** - prev und next sind im Moment teilweise falsch herum!
  ** - tie_end zeigt auf den chronologisch ersten,
  **   tie_beg auf den letzten!
  */
  if (tie_end != NULL) /* \"Uberhaupt etwas vorhanden? */
  {
    /*
    ** Zuerst die Pointer der ge\"anderten Teilkette
    */
    tie_swap = tie_beg->next;
    tie_beg->next = tie_end->prev;
    tie_end->prev = tie_swap;

    /*
    ** Und nun die Pointer des Restes
    */
    if (tie_beg->next != NULL)
      tie_beg->next->prev = tie_beg;
    if (tie_end->prev != NULL)
      tie_end->prev->next = tie_end;
    else
      GLOB score.tie_beg = tie_end; /* Anfang mitbetroffen */
  }

  mt_recalc_all(GLOB anfang, GLOB ende);
  if (GLOB anfang < time + 568 && GLOB ende > time && time != 0)
  {
    b_update(BTIMESCA, 0);
    b_update(BSCORE, time);
    p_update(time);
    b_update(BTIMMAPK, time);
  }

  blk2_check();
  graf_mouse(ARROW, NULL);
}


static Aint blk2_move(void *head, size_t time, size_t prev, size_t next,
                     Aint a, Aint e, Aint instime)
{
  void *pos, *where, *start, *end;
  Aint diff, size;

  pos = PTR(head, next);
  size = e - a;

  /*
  ** Einf\"ugepunkt vorher oder nachher?
  */
  if (instime < a)
  {
    diff = instime - a;
    where = head;
    while (pos != NULL && INT(pos, time) < instime)
    {
      where = pos;
      pos = PTR(pos, next);
    }
    start = where;
    while (pos != NULL && INT(pos, time) < a)
    {
      INT(pos, time) += size;
      start = pos;
      pos = PTR(pos, next);
    }
  }
  else
  {
    diff = instime - e;
    start = head;
    while (pos != NULL && INT(pos, time) < a)
    {
      start = pos;
      pos = PTR(pos, next);
    }
  }

  /*
  ** Blockbegrenzungen merken und Zeiten im Block korrigieren
  */
  end = start;
  while (pos != NULL && INT(pos, time) < e)
  {
    INT(pos, time) += diff;
    end = pos;
    pos = PTR(pos, next);
  }

  /*
  ** Zeiten umrechnen, falls Einf\"ugepunkt hinter Blockende
  */
  if (instime >= e)
  {
    where = end;
    while (pos != NULL && INT(pos, time) < instime)
    {
      INT(pos, time) -= size;
      where = pos;
      pos = PTR(pos, next);
    }
  }

  /*
  ** Neu verketten (nur n\"otig falls beide Bereiche Events beinhalten)
  */
  if (start != end && start != where && where != end)
  {
    pos = PTR(start, next); /* Wird ja ge\"andert */
    /* Start */
    if (PTR(start, next) != NULL) /* D\"urfte nie NULL sein */
      PTR(PTR(start, next), prev) = where;
    PTR(start, next) = PTR(end, next);

    /* Ende */
    if (PTR(end, next) != NULL)
      PTR(PTR(end, next), prev) = start;
    PTR(end, next) = PTR(where, next);

    /* Einf\"ugeposition */
    if (PTR(where, next) != NULL)
      PTR(PTR(where, next), prev) = end;
    PTR(where, next) = pos; /* altes start->next */
  }
  return diff;
}



void blk_move(Aint time, Aint where)
{
  NOTE_EVENT noe_head;
  TIME_EVENT tie_head;
  CONT_EVENT coe_head;
  TAKT_EVENT tae_head;
  PERF_EVENT pee_head;
  Aint diff, i;

  if (GLOB anfang == 0)
    return;

  mt_split_at(GLOB anfang);
  mt_split_at(GLOB ende);

  if (where >= GLOB anfang && where <= GLOB ende)
  {
#ifdef GERMAN
    form_alert(1, "[1][|Ein Block kann nicht in|sich selbst verschoben|werden!][Abbruch]");
#else
    form_alert(1, "[1][|A block cannot be |moved into itself!][Cancel]");
#endif
    return;
  }

  graf_mouse(HOURGLASS, NULL);

  /*
  ** St\"utzpunkte setzen (falls n\"otig)
  */
  if (GLOB anfang != 1)
    t_insert(GLOB anfang - 1, 2);
  if (GLOB ende < 11360)
    t_insert(GLOB ende - 1, 2);
  if (where > 1 && where < 11360)
    t_insert(where - 1, 2);

  /*
  ** Noten verschieben
  */
  if (GLOB score.noe_beg != NULL)
  {
    noe_head.time = 0;
    noe_head.prev = NULL;
    noe_head.next = GLOB score.noe_beg;
    blk2_move(&noe_head, offsetof(NOTE_EVENT, time),
         offsetof(NOTE_EVENT, prev), offsetof(NOTE_EVENT, next),
         GLOB anfang, GLOB ende, where);
    GLOB score.noe_beg = GLOB score.noe_pos = noe_head.next;
  }

  /*
  ** Controller verschieben
  */
  for (i = 0; i < CONTENTRIES; i++)
  {
    if (GLOB xscore.coe_beg[i] != NULL)
    {
      coe_head.time = 0;
      coe_head.prev = NULL;
      coe_head.next = GLOB xscore.coe_beg[i];
      blk2_move(&coe_head, offsetof(CONT_EVENT, time),
           offsetof(CONT_EVENT, prev), offsetof(CONT_EVENT, next),
           GLOB anfang, GLOB ende, where);
      GLOB xscore.coe_beg[i] = coe_head.next;
    }
  }

  /*
  ** Tempo verschieben
  */
  if (GLOB score.tie_beg != NULL)
  {
    tie_head.time = 0;
    tie_head.prev = NULL;
    tie_head.next = GLOB score.tie_beg;
    blk2_move(&tie_head, offsetof(TIME_EVENT, time),
         offsetof(TIME_EVENT, prev), offsetof(TIME_EVENT, next),
         GLOB anfang, GLOB ende, where);
    GLOB score.tie_beg = GLOB score.tie_pos = tie_head.next;
  }

  /*
  ** Takt verschieben (ersten belassen)
  */
  if (GLOB score.tae_beg != NULL)
  {
    tae_head.time = 0;
    tae_head.prev = NULL;
    tae_head.next = GLOB score.tae_beg;
    blk2_move(&tae_head, offsetof(TAKT_EVENT, time),
         offsetof(TAKT_EVENT, prev), offsetof(TAKT_EVENT, next),
         GLOB anfang == 1 ? 2 : GLOB anfang, GLOB ende, where == 1 ? 2 : where);
    GLOB score.tae_beg = GLOB score.tae_pos = tae_head.next;
  }

  /*
  ** Performances verschieben (ersten belassen)
  */
  if (GLOB score.pee_beg != NULL)
  {
    pee_head.time = 0;
    pee_head.prev = NULL;
    pee_head.next = GLOB score.pee_beg;
    blk2_move(&pee_head, offsetof(PERF_EVENT, time),
         offsetof(PERF_EVENT, prev), offsetof(PERF_EVENT, next),
         GLOB anfang == 1 ? 2 : GLOB anfang, GLOB ende, where == 1 ? 2 : where);
    GLOB score.pee_beg = GLOB score.pee_pos = pee_head.next;
  }

  /*
  ** Subtempos verschieben
  */
  mt_move(GLOB anfang, GLOB ende, where);

  /*
  ** Blockmarken verschieben
  */
  if (where < GLOB anfang)
    diff = where - GLOB anfang;
  else
    diff = where - GLOB ende;
  GLOB anfang += diff;
  GLOB ende   += diff;

  t_garcol();
  mt_recalc_all(1, 11360);
  if (time != 0)
  {
    b_update(BTIMESCA, 0);
    b_update(BMETRO, time);
    b_update(BSCORE, time);
    p_update(time);
    b_update(BTIMMAPK, time);
  }
  blk2_check();
  graf_mouse(ARROW, NULL);
}


static void *blk2_copy(void *head, size_t time, size_t prev, size_t next, size_t size,
                       Aint a, Aint e, Aint instime, Aint (*enabled)(void *))
{
  void *pos, *ins, *lnk, *new, *pre;
  Aint lasttime = 0;
#ifndef NDEBUG
  Aint ok = TRUE;
#endif

  /*
  ** Events genau vor/nach Einf\"ugepunkt suchen
  */
  lnk = head;
  ins = NULL;
  while (lnk != NULL && INT(lnk, time) < instime)
  {
    ins = lnk;
    lnk = PTR(lnk, next);
  }

  /*
  ** Anfang suchen
  */
  pos = head;
  pre = NULL;
  while (pos != NULL && INT(pos, time) < a)
  {
    if (PTR(pos, prev) != pre)
    {
#ifndef NDEBUG
      printf("nachher error 1 (time = %d); ", INT(pos, time));
      ok = FALSE;
#endif
    }
    if (INT(pos, time) < lasttime)
    {
#ifndef NDEBUG
      printf("not increasing 1 (time = %d); ", INT(pos, time));
      ok = FALSE;
#endif
    }
    pre = pos;
    lasttime = INT(pos, time);
    pos = PTR(pos, next);
  }

  /*
  ** Einf\"ugen
  */
  while (pos != NULL && INT(pos, time) < e)
  {
    if ((*enabled)(pos))
    {
      new = malloc(size);
      if (new == NULL)
      {
        nomem();
#ifndef NDEBUG
        ok = FALSE;
#endif
        break; /* Aus der Schlaufe heraus, damit neu verkettet wird */
      }
      memcpy(new, pos, size); /* Event kopieren */
      INT(new, time) += instime - a; /* Zeit anpassen */
      if (ins != NULL) /* Verketten */
        PTR(ins, next) = new;
      else
        head = new;
      PTR(new, prev) = ins;

      ins = new;
    }

    if (PTR(pos, prev) != pre)
    {
#ifndef NDEBUG
      printf("nachher error 2 (time = %d); ", INT(pos, time));
      ok = FALSE;
#endif
    }
    if (INT(pos, time) < lasttime)
    {
#ifndef NDEBUG
      printf("not increasing 2 (time = %d); ", INT(pos, time));
      ok = FALSE;
#endif
    }
    pre = pos;
    lasttime = INT(pos, time);

    pos = PTR(pos, next);
  }

  /*
  ** Zusammenh\"angen
  */
  if (lnk != NULL)
    PTR(lnk, prev) = ins;
  if (ins != NULL)
    PTR(ins, next) = lnk;
  else
    head = lnk;

  /*
  ** Zeiten anpassen
  */
  while (lnk != NULL)
  {
    INT(lnk, time) += e - a;
    lnk = PTR(lnk, next);
  }

  while (pos != NULL)
  {
    if (PTR(pos, prev) != pre)
    {
#ifndef NDEBUG
      printf("nachher error 3 (time = %d); ", INT(pos, time));
      ok = FALSE;
#endif
    }
    if (INT(pos, time) < lasttime)
    {
#ifndef NDEBUG
      printf("not increasing 3 (time = %d, lasttime = %d); ", INT(pos, time), lasttime);
      ok = FALSE;
#endif
    }
    pre = pos;
    lasttime = INT(pos, time);
    pos = PTR(pos, next);
  }

#ifndef NDEBUG
  if (!ok)
  {
    printf(" **EOF**\007");
  }
#endif
  return head;
}


static Aint blk2_true()
{
  return TRUE;
}

static Aint blk2_enabled(noe_pos)
NOTE_EVENT *noe_pos;
{
  return GLOB score.enabled[noe_pos->sound - 1];
}


Aint blk_copy(Aint time, Aint where)
{
  NOTE_EVENT *noe_pos;
  TIME_EVENT *tie_pos, *tie_pre;
  TAKT_EVENT *tae_pos, *tae_pre;
  PERF_EVENT *pee_pos, *pee_pre;
  Aint last, i;

  /* WARNING! Big WUERG ahead! */
  /* Copying a 1 wide block to pos 1 bombs, so we just ignore it */
  if (where == 1 && GLOB ende - GLOB anfang == 1)
    return 0;

  if (GLOB anfang == 0)
    return 0;

  mt_split_at(GLOB anfang);
  mt_split_at(GLOB ende);

  if (where >= GLOB anfang && where < GLOB ende)
  {
#ifdef GERMAN
    form_alert(1, "[1][|Ein Block kann nicht in|sich selbst kopiert|werden!][Abbruch]");
#else
    form_alert(1, "[1][|A block cannot be |copied into itself!][Cancel]");
#endif
    return 0;
  }

  /*
  ** Letzte Note suchen
  */
  noe_pos = GLOB score.noe_beg;
  last = 0;
  while (noe_pos != NULL)
  {
    last = noe_pos->time;
    noe_pos = noe_pos->next;
  }

  /*
  ** Gen\"ugend Platz zum Einf\"ugen?
  */
  if (last + GLOB ende - GLOB anfang > 11360 || where + GLOB ende - GLOB anfang > 11360)
  {
#ifdef GERMAN
    form_alert(1, "[1][Kopieren nicht m\224glich,|da Noten verloren|gehen w\201rden!][Abbruch]");
#else
    form_alert(1, "[1][|Notes would be moved |beyond the end of the |global score!][Cancel]");
#endif
    return 0;
  }

  graf_mouse(HOURGLASS, NULL);

  /*
  ** St\"utzpunkte setzen
  */
  if (anfang != 1)
    t_insert(GLOB anfang - 1, 2);
  if (GLOB ende < 11360)
    t_insert(GLOB ende - 1, 2);
  if (where > 1 && where < 11360)
    t_insert(where - 1, 2);
  /* Neuer letzter Punkt des Tempos generieren */
  t_insert(11360 + GLOB anfang - GLOB ende, 1);

  /*
  ** Noten kopieren
  */
  if (GLOB score.noe_beg != NULL)
  {
    GLOB score.noe_beg = GLOB score.noe_pos =
      blk2_copy(GLOB score.noe_beg, offsetof(NOTE_EVENT, time),
        offsetof(NOTE_EVENT, prev), offsetof(NOTE_EVENT, next),
        sizeof(NOTE_EVENT), GLOB anfang, GLOB ende, where, blk2_enabled);
  }

  /*
  ** Controllerdaten kopieren 
  */
  for (i = 0; i < CONTENTRIES; i++)
  {
    if (GLOB xscore.coe_beg[i] != NULL)
    {
      GLOB xscore.coe_beg[i] =
        blk2_copy(GLOB xscore.coe_beg[i], offsetof(CONT_EVENT, time),
          offsetof(CONT_EVENT, prev), offsetof(CONT_EVENT, next),
          sizeof(CONT_EVENT), GLOB anfang, GLOB ende, where, blk2_enabled);
    }
  }

  /*
  ** Tempo kopieren und \"uberfl\"ussiges l\"oschen
  */
  if (GLOB score.tie_beg != NULL)
  {
    tie_pos = GLOB score.tie_beg = GLOB score.tie_pos =
      blk2_copy(GLOB score.tie_beg, offsetof(TIME_EVENT, time),
         offsetof(TIME_EVENT, prev), offsetof(TIME_EVENT, next),
         sizeof(TIME_EVENT), GLOB anfang, GLOB ende, where, blk2_true);

    while (tie_pos != NULL && tie_pos->time < 11360)
      tie_pos = tie_pos->next;
    if (tie_pos != NULL)
    {
      tie_pre = tie_pos; /* Speichern */
      tie_pos = tie_pos->next; /* erst _NACH_ 11360 l\"oschen */
      tie_pre->next = NULL; /* Ende markieren */
      while (tie_pos != NULL)
      {
        tie_pre = tie_pos;
        tie_pos = tie_pos->next;
        free(tie_pre);
      }
    }
  }

  /*
  ** Subtempo hinter Blockende nach weiter hinten *VERSCHIEBEN* und
  ** ueberfluessiges loeschen
  */
  mt_remove(11360 - (GLOB ende - GLOB anfang), 11360);
  mt_move(where, GLOB 11360 - (GLOB ende - GLOB anfang), 11360);

  /*
  ** Takt kopieren (ersten belassen)
  */
  if (GLOB score.tae_beg != NULL)
  {
    if (where == 1)
    {
      if (GLOB anfang + 1 < GLOB ende)
        tae_pos = blk2_copy(GLOB score.tae_beg, offsetof(TAKT_EVENT, time),
             offsetof(TAKT_EVENT, prev), offsetof(TAKT_EVENT, next),
             sizeof(TAKT_EVENT), GLOB anfang + 1, GLOB ende, where + 1, blk2_true);
    }
    else
      tae_pos = blk2_copy(GLOB score.tae_beg, offsetof(TAKT_EVENT, time),
           offsetof(TAKT_EVENT, prev), offsetof(TAKT_EVENT, next),
           sizeof(TAKT_EVENT), GLOB anfang, GLOB ende, where, blk2_true);
    GLOB score.tae_beg = GLOB score.tae_pos = tae_pos;

    while (tae_pos != NULL && tae_pos->time < 11360)
      tae_pos = tae_pos->next;
    if (tae_pos != NULL)
    {
      tae_pre = tae_pos; /* Speichern */
      tae_pos = tae_pos->next; /* erst _NACH_ 11360 l\"oschen */
      tae_pre->next = NULL; /* Ende markieren */
      while (tae_pos != NULL)
      {
        tae_pre = tae_pos;
        tae_pos = tae_pos->next;
        free(tae_pre);
      }
    }
  }

  /*
  ** Performances kopieren (erste belassen)
  */
  if (GLOB score.pee_beg != NULL)
  {
    if (where == 1)
    {
      if (GLOB anfang + 1 < GLOB ende)
        pee_pos = blk2_copy(GLOB score.pee_beg, offsetof(PERF_EVENT, time),
             offsetof(PERF_EVENT, prev), offsetof(PERF_EVENT, next),
             sizeof(PERF_EVENT), GLOB anfang + 1, GLOB ende, where + 1, blk2_true);
    }
    else
      pee_pos = blk2_copy(GLOB score.pee_beg, offsetof(PERF_EVENT, time),
           offsetof(PERF_EVENT, prev), offsetof(PERF_EVENT, next),
           sizeof(PERF_EVENT), GLOB anfang, GLOB ende, where, blk2_true);
    GLOB score.pee_beg = GLOB score.pee_pos = pee_pos;

    while (pee_pos != NULL && pee_pos->time < 11360)
      pee_pos = pee_pos->next;
    if (pee_pos != NULL)
    {
      pee_pre = pee_pos; /* Speichern */
      pee_pos = pee_pos->next; /* erst _NACH_ 11360 l\"oschen */
      pee_pre->next = NULL; /* Ende markieren */
      while (pee_pos != NULL)
      {
        pee_pre = pee_pos;
        pee_pos = pee_pos->next;
        free(pee_pre);
      }
    }
  }

  /*
  ** Aufr\"aumen und darstellen
  */
  GLOB ende += where - GLOB anfang;
  GLOB anfang = where;
  t_garcol();
  mt_recalc_all(1, 11360);

  if (time != 0)
  {
    b_update(BTIMESCA, 0);
    b_update(BMETRO, time);
    b_update(BSCORE, time);
    p_update(time);
    b_update(BTIMMAPK, time);
  }
  blk2_check();
  check_all();
  graf_mouse(ARROW, NULL);
  return 1;
}


void blk_merge(Aint time, Aint where)
{
  REG reg;
  NOTE_EVENT *noe_pos, *noe_new;

  if (GLOB anfang == 0)
    return;
  if (where >= GLOB anfang && where < GLOB ende)
  {
#ifdef GERMAN
    form_alert(1, "[1][|Ein Block kann nicht mit|sich selbst vereinigt|werden!][Abbruch]");
#else
    form_alert(1, "[1][|A block may not be |united with itself!][Cancel]");
#endif
    return;
  }

  reg.time = 1;
  reg.noe_beg = reg.noe_pos = NULL;

  noe_pos = GLOB score.noe_beg;
  while (noe_pos != NULL && noe_pos->time < GLOB anfang)
    noe_pos = noe_pos->next;
  while (noe_pos != NULL && noe_pos->time < GLOB ende)
  {
    if (GLOB score.enabled[noe_pos->sound - 1])
    {
      noe_new = (NOTE_EVENT *)malloc(sizeof(NOTE_EVENT));
      if (noe_new == NULL)
      {
        nomem();
        break;
      }
      *noe_new = *noe_pos; /* Note kopieren */
      noe_new->time += where - GLOB anfang; /* Zeit anpassen */
      noe_new->prev = reg.noe_pos; /* und einh\"angen */
      noe_new->next = NULL;
      if (reg.noe_beg == NULL)
        reg.noe_beg = noe_new;
      else
        reg.noe_pos->next = noe_new;
      reg.noe_pos = noe_new;
    }
    noe_pos = noe_pos->next;
  }
  merge_score(&reg);

  if (time != 0)
  {
    b_update(BTIMESCA, 0);
    b_update(BSCORE, time);
    p_update(time);
  }
  blk2_check();
}


void blk_ptdel(Aint a, Aint e)
{
  PERF_EVENT *pee_pos, *pee_pre, *pee_next;
  TAKT_EVENT *tae_pos, *tae_pre, *tae_next;

  /*
  ** Ersten Event nicht l\"oschen!
  */
  if (a == 1)
    a = 2;

  /*
  ** Performances l\"oschen
  */
  pee_pos = GLOB score.pee_beg;
  while (pee_pos != NULL && pee_pos->time < a)
    pee_pos = pee_pos->next;

  if (pee_pos != NULL)
  {
    pee_pre = pee_pos->prev;
    while (pee_pos != NULL && pee_pos->time < e)
    {
      pee_next = pee_pos->next;
      free(pee_pos);
      pee_pos = pee_next;
    }

    /*
    ** Wieder zusammenh\"angen
    */
    if (pee_pre != NULL)
      pee_pre->next = pee_pos;
    else
      GLOB score.pee_beg = GLOB score.pee_pos = pee_pos;
    if (pee_pos != NULL)
      pee_pos->prev = pee_pre;

    /*
    ** Alle nachfolgenden zeitlich korrigieren
    */
    while (pee_pos != NULL)
    {
      pee_pos->time -= (GLOB ende - GLOB anfang);
      pee_pos = pee_pos->next;
    }
  }

  /*
  ** Takte l\"oschen
  */
  tae_pos = GLOB score.tae_beg;
  while (tae_pos != NULL && tae_pos->time < a)
    tae_pos = tae_pos->next;

  if (tae_pos != NULL)
  {
  tae_pre = tae_pos->prev;
    while (tae_pos != NULL && tae_pos->time < e)
    {
      tae_next = tae_pos->next;
      free(tae_pos);
      tae_pos = tae_next;
    }

    /*
    ** Wieder zusammenh\"angen
    */
    if (tae_pre != NULL)
      tae_pre->next = tae_pos;
    else
      GLOB score.tae_beg = GLOB score.tae_pos = tae_pos;
    if (tae_pos != NULL)
      tae_pos->prev = tae_pre;

    /*
    ** Alle nachfolgenden zeitlich korrigieren
    */
    while (tae_pos != NULL)
    {
      tae_pos->time -= (GLOB ende - GLOB anfang);
      tae_pos = tae_pos->next;
    }
  }
  blk2_check();
}


