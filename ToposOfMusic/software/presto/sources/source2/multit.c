/*
 * Routinen fuer mehrere simultane Tempokurven
 *
 * (c) 1993 Marcel Waldvogel
 */

#include "system.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <tos.h>
#include <aes.h>
#include <vdi.h>

#include "presto.h"
#include "musik.h"
#include "mdz71.h"
#include "global.h"
#include "proto.h"
#include "menukeys.h"

#undef MEMLEAK /* These MEMLEAK comments are no longer correct */

/* Konstanten */
#define	NO_TIME		0L		/* sollte als Zeit nie vorkommen,
				    	 * und wenn auch, wird einfach
				    	 * zuviel gerechnet */
#define MT_MAX_DEPTH	16		/* # ineinander verschachtelter Kurven */
#define ITERATIONS	20		/* mt_bend_tempo() */
#define COARSE_ITERATIONS 10		/* Wieviele davon "grob" */
#define	RANDOMSTEL	7		/* Jedes wievielte Mal in etwa */
#define MAX_VIS_CURVES	36		/* Anzahl sichtbarer Kurven in HIERAR */

/* Fehlermeldungen */
#define NO_BLOCK	1
#define TOO_SMALL	2
#define ANFANG_ENDE	3
#define HAS_CHILDREN	4
#define NO_ICON		5
/* Anzahl Fehlermeldungen (=letzte+1) */
#define MT_ERRCOUNT	6

static char *mt_errs[] = {
#ifdef GERMAN
  NULL,
  "[1][|Kein Block!][Abbruch]",
  "[1][|Block zu klein!][Abbruch]",
  "[1][|Blockanfang und -ende |eines Ikons sind nicht |in derselben Tempokurve!][Abbruch]",
  "[1][|Ein Ikon wechselt die |Tempokurve im Block!][Abbruch]",
  "[1][|Kein Ikon selektiert!][Abbruch]",
#else
  NULL,
  "[1][|No block!][Cancel]",
  "[1][|Block too small!][Cancel]",
  "[1][|An icon is in different |tempo curves at block |start and end!][Cancel]",
  "[1][|An icon is changing the |tempo curve inside the block!][Cancel]",
  "[1][|No icon selected!][Cancel]",
#endif
};


static SUBT_EVENT *mt_get_st(Aint time, Aint icon)
{
  /* Looks for the curve which is significant for this icon at that time */
  SUBT_EVENT *st = GLOB xscore.sub_beg, *found = NULL;
  
  while (st != NULL)
  {
    if (st->from <= time && time < st->to && st->chan[icon] != 0)
    {
      found = st;
      st = st->children;
    }
    else
      st = st->next;
  }
  return found;
}

#if 0 /* Schrott */
static void mt_unchain_unused(SUBT_EVENT *st, bool first)
{
  SUBT_EVENT *ch, *ch_pre;
  TIME_EVENT *tie, *tie_pre;

  /* Remove unused children */
  ch_pre = NULL;
  ch = st->children;
  while (ch != NULL)
  {
    if (ch->from < st->from || ch->to > st->to)
    {
      /* It is not used here...; remove from chain */
      if (ch_pre != NULL)
        ch_pre->next = ch->next;
      else
        st->children = ch->next;
    }
    else
      ch = ch->next;
  }

  /* Remove unused time_events */
  tie_pre = NULL;
  tie = st->tie_beg;
  while (tie != NULL)
  {
    if (tie->time <= st->from || tie->time >= st->to)
    {
      /* Remove from chain */
    }
    else
      tie = tie->next;
  }
}
#endif /* Schrott */

static void mt_add_tie(SUBT_EVENT *st, TIME_EVENT *tie, TIME_EVENT **tie_head)
{
  if (*tie_head != NULL)
    (*tie_head)->next = tie;
  else
    st->tie_beg = tie;
  tie->prev = *tie_head;
  tie->next = NULL;
  *tie_head = tie;
}

static int mt_count(SUBT_EVENT *st)
{
  int i = 0;
  
  while (st != NULL)
  {
    i++;
    st = st->next;
  }
  return i;
}

static void mt_show_count(SUBT_EVENT *st)
{
  mt_count(st);
}

static void mt_add_ch(SUBT_EVENT *st, SUBT_EVENT *ch, SUBT_EVENT **ch_head)
{
  if (*ch_head != NULL)
    (*ch_head)->next = ch;
  else
    st->children = ch;
  ch->next = NULL;
  ch->parent = st;
  *ch_head = ch;
}

static void mt_free_st_all(SUBT_EVENT *st)
{
  TIME_EVENT *tie, *tie_pre;
  SUBT_EVENT *st_pre;

  while (st != NULL)
  {
    /* Zuerst die (Frauen und?) Kinder! */
    if (st->children != NULL)
    {
      mt_free_st_all(st->children);
      st->children = NULL;
    }
    /* Die Zeit */
    tie = st->tie_beg;
    while (tie != NULL)
    {
      tie_pre = tie;
      tie = tie->next;
      tie_pre->next = tie_pre->prev = NULL;
      free(tie_pre);
      tie_pre = NULL;
    }
    st->tie_beg = NULL;
    /* und zuletzt die Selbstzerstoerung */
    st_pre = st;
#ifndef MEMLEAK
    /* THIS IS A MEMORY LEAK! BUT OTHERWISE, BOMBS WILL RESULT... */
    free(st_pre);
#endif
    st_pre = NULL;
    st = st->next;
  }
}

static void mt_free_st(SUBT_EVENT *st)
{
  if (st != NULL)
  {
    st->next = NULL;
    mt_free_st_all(st);
  }
}

#ifndef JUNIOR
static SUBT_EVENT *mt_split_at_st(SUBT_EVENT *st, Aint time)
{
  SUBT_EVENT *st_ret, *st2, *st_pre;
  SUBT_EVENT *ch, *ch_pre, *ch_head, *ch_head2;
  TIME_EVENT *tie, *tie_pre, *tie_head, *tie_head2;

  st_pre = NULL;
  st_ret = st;
  while (st != NULL)
  {
    if (st->from < time && st->to > time)
    {
      if (st->children != NULL)
        st->children = mt_split_at_st(st->children, time);
      st2 = malloc(sizeof(SUBT_EVENT));
      if (st2 != NULL)
      {
        *st2 = *st;
        st->to = st2->from = time;
        st->ttempo = st2->ftempo = mt_get_tempo(st->parent, time);

        /* Splitte Tempokurven und Kinder zwische den beiden SUBTEMPOs */
        /* Zuerst die Tempokurve */
        tie = st->tie_beg;
        st->tie_beg = st2->tie_beg = tie_head = tie_head2 = NULL;
        while (tie != NULL)
        {
          tie_pre = tie;
          tie = tie->next;
          /* Wohin? */
          if (tie_pre->time < time)
            mt_add_tie(st, tie_pre, &tie_head);
          else if (tie_pre->time > time)
            mt_add_tie(st2, tie_pre, &tie_head2);
          else /* Exakt auf der Grenze */
          {
            free(tie_pre);
            tie_pre = NULL;
          }
        }

        /* Dann die Kinder */
        ch = st->children;
        st->children = st2->children = ch_head = ch_head2 = NULL;
        while (ch != NULL)
        {
          ch_pre = ch;
          ch = ch->next;
          /* Wohin? */
          if (ch_pre->from < time)
            mt_add_ch(st, ch_pre, &ch_head);
          else
            mt_add_ch(st2, ch_pre, &ch_head2);
        }
        /* Verketten */
        st->next = st2;

#if 0 /* Nicht jetzt! */
        /* Bloecke kleiner als vier werden geloescht */
        if (st->from + 3 > st->to)
        {
          /* Aushaengen und freigeben */
          if (st_ret != st) /* Erster in der Kette? */
            st_pre->next = st->next;
          else
            st_ret = st->next;
          mt_free_st(st);
          /* Eindeutiger Vorgaenger fuer st2 schaffen */
          st = st_pre;
        }
        if (st2->from + 3 > st2->to)
        {
          /* st ist hier immer der Vorgaenger */
          if (st_ret != st2)
            st->next = st2->next;
          else
            st_ret = st2->next;
          mt_free_st(st);
          /* Eindeutiger Vorgaenger schaffen */
          st2 = st;
        }
#endif
        /* Zum naechsten */
        if (st2 == NULL) /* Head */
          st2 = st_ret;
        if (st2 != NULL) /* Liste nicht leer */
        {
          st_pre = st2;
          st = st_pre->next;
        }
        else
          st_pre = st = NULL; /* Ende, nichts mehr zu tun */
      }
      else
      {
        nomem(); /* I can't do anything here, just warn the user... ARRGH! */
        return st_ret;
      }
    }
    else
    {
      st_pre = st;
      st = st_pre->next;
    }
  }
  return st_ret;
}
#endif /*JUNIOR*/

void mt_split_at(Aint time)
{
#ifndef JUNIOR
  if (GLOB xscore.sub_beg != NULL)
  {
    GLOB xscore.sub_beg = mt_split_at_st(GLOB xscore.sub_beg, time);
    mt_remove(0,0);
    mt_recalc_all(1, 11360);
  }
  mt_check_st(GLOB xscore.sub_beg, NULL, 1, 11360);
#endif /*JUNIOR*/
}

static bool mt_has_children(SUBT_EVENT *st, Aint from, Aint to, Aint icon)
{
  SUBT_EVENT *trav;
  
  if (st == NULL)
    trav = GLOB xscore.sub_beg;
  else
    trav = st->children;
  while (trav != NULL)
  {
    if (((trav->from >= from && from > trav->to)
         || (trav->to > to && to >= trav->to))
        && trav->chan[icon])
      return TRUE;
    trav = trav->next;
  }
  return FALSE;
}


static Aint mt_why_no_split(SUBT_EVENT *st[16], Aint a, Aint e)
{
  int i;
  bool some = FALSE;

  for (i = 0; i < 16; i++)
    st[i] = NULL;

  if (a == 0)
    return NO_BLOCK;	/* No block  */
  if (ende - a < 4)
    return TOO_SMALL;	/* Not large enough to allow mods */
  if (GLOB xscore.sub_beg == NULL)
    return 0;		/* Nothing yet */
  
  for (i = 0; i < 16; i++)
  {
    if (GLOB score.enabled[i])
    {
      some = TRUE;
      st[i] = mt_get_st(a, i);
      if (st[i] != NULL && st[i]->to < e || mt_get_st(e - 1, i) != st[i])
        return ANFANG_ENDE;
      if (mt_has_children(st[i], a, e, i))
        return HAS_CHILDREN;
    }
  }
  if (!some)
    return NO_ICON;
  return 0;
}

static bool mt_find(const SUBT_EVENT *st, const SUBT_EVENT *active)
{
  while (st != NULL)
  {
    if (st == active)
      return TRUE;
    if (st->children != NULL && mt_find(st->children, active))
      return TRUE;
    st = st->next;
  }
  return FALSE;
}

void mt_check_active(void)
{
  /* xscore.sub_pos can't be followed back, since it may have been freed */
  if (GLOB xscore.sub_pos != NULL)
  {
    if (GLOB xscore.sub_beg == NULL || !mt_find(GLOB xscore.sub_beg, GLOB xscore.sub_pos))
      GLOB xscore.sub_pos = NULL;
  }
}

void mt_show_active(Aint time)
{
  mt_check_active();
  /* Suche Tempokurve, die mindestens teilweise sichtbar ist */
  while (GLOB xscore.sub_pos != NULL && 
         !(GLOB xscore.sub_pos->to > time && GLOB xscore.sub_pos->from < time + 568))
    GLOB xscore.sub_pos = GLOB xscore.sub_pos->parent;
}

Aint mt_may_move(SUBT_EVENT *st, Aint time)
{
  bool retval;
  
  if (st == NULL)
  {
    /* Global tempo */
    if (time == 1 || time == 11360)
      return MT_VERTICAL;
    st = GLOB xscore.sub_beg;
  }
  else
  {
    /* Is it an anchor point? Is it a slave of its parent */
    if (time == st->from || time == st->to)
      return MT_NONE;
    st = st->children;
  }
  while (st != NULL)
  {
    if (time == st->from || time == st->to)
      return MT_VERTICAL;
    if (st->children)
    {
      /* st will look at the children itself */
      retval = mt_may_move(st, time);
      if (retval != MT_ALL)
        return retval;
    }
    st = st->next;
  }
  /* No restriction found */
  return MT_ALL;
}

/* The mt_may_*() are used for enabling/disabling the menu entry */
bool mt_may_split(Aint a, Aint e)
{
  SUBT_EVENT *st[16];
  
  if (mt_why_no_split(st, a, e) == 0)
    return TRUE;
  else
    return FALSE;
}

bool mt_may_join(void)
{
  return FALSE;
}

Aint mt_depth(SUBT_EVENT *st)
{
  Aint depth = 0;
  
  while (st != NULL)
  {
    depth++;
    st = st->parent;
  }
  return depth;
}

Aint mt_get_tempo(SUBT_EVENT *st, Aint time)
{
  TIME_EVENT *tie;
  Aint a, fa, b, fb;
  
  /* Main curve */
  if (st == NULL)
    return get_tempo(time);
  /* Not in this curve; handle gracefully */
  if (time < st->from || st->to <= time)
    return mt_get_tempo(st->parent, time);
  tie = st->tie_beg;
  check(tie == NULL, "(mt_get_tempo) st(%ld)->tie_beg == NULL", st);

  /* First? */
  if (tie->time > time)
  {
    a	= st->from;
    fa	= st->ftempo;
    b	= tie->time;
    fb	= tie->tempo;
  }
  else
  {
    /* Find it */
    while (tie->next != NULL && tie->next->time <= time)
      tie = tie->next;

    a	= tie->time;
    fa	= tie->tempo;
    /* Last? */
    if (tie->next != NULL)
    {
      b	= tie->next->time;
      fb= tie->next->tempo;
    }
    else
    {
      b	= st->to;
      fb= st->ttempo;
    }
  }
  
  if (a == time)
    return fa;
  else
  {
    if (fa < fb)
      return fa + umuldiv(fb - fa, time - a, b - a);
    else if (fa > fb)
      return fa - umuldiv(fa - fb, time - a, b - a);
    else /* fa == fb */
      return fa;
  }
}


static Aint mt_insert(SUBT_EVENT *st, Aint time)
{
  TIME_EVENT *tie_pos, *tie_neu, *tie_pre;

  /*
  ** test parameter
  */
  check(time < 1 || time > 11360, "(mt_insert) time falsch %u", time);
  if (st == NULL)
    return t_insert(time, 1);

  /* Keiner Einzufuegen, falls dort am Anfang/Ende der Unterkurve */
  if (time == st->from || time == st->to)
    return 0;

  tie_pos = st->tie_beg;
  tie_pre = NULL;
  while (tie_pos != NULL && tie_pos->time < time)
  {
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
        tie_neu->tempo = mt_get_tempo(st /*->parent*/, time);
        tie_neu->realt = NO_TIME;
        /*
        ** Und nun verketten
        */
        tie_neu->prev  = tie_pos->prev;
        tie_neu->next  = tie_pos;
        if (tie_pos->prev == NULL)
          st->tie_beg = tie_neu;
        else
          tie_pos->prev->next = tie_neu;
        tie_pos->prev  = tie_neu;
      }
    }
    else
      return 0; /* Keiner eingefuegt */
  }
  else /* of if (tie_pos != NULL) */
  {
    /* Am Schluss anhaengen (evt. auch einziger!) */
    if ((tie_neu = malloc(sizeof(TIME_EVENT))) == NULL)
    {
      nomem();
      return 0;
    }
    else
    {
      tie_neu->time  = time;
      tie_neu->tempo = mt_get_tempo(st->parent, time);
      tie_neu->realt = NO_TIME;
      /*
      ** Und nun verketten
      */
      tie_neu->prev  = tie_pre;
      tie_neu->next  = NULL;
      if (tie_pre == NULL)
        st->tie_beg = tie_neu;
      else
        tie_pre->next = tie_neu;
    }
  }
  return 1;
}

void mt_2points(SUBT_EVENT *st)
{
  /* Testen, dass mindestens zwei Stuetzpunkte vorhanden sind */
  /* Ansonsten kann die Zeit nicht angepasst werden */
  if (st->tie_beg == NULL || st->tie_beg->next == NULL)
  {
    mt_insert(st, st->from + 1);
    mt_insert(st, st->to - 1);
  }
#ifndef NDEBUG
  mt_check_st(GLOB xscore.sub_beg, NULL, 1, 11360);
#endif
}


void mt_split(void)
{
#ifndef JUNIOR
  Aint step, a, e;
  Aint reason;
  TAKT_EVENT *tae;
  SUBT_EVENT *st[16];
  bool ok = TRUE;
  
  /* Teste, ob der ganze aufs Mal gesplittet werden koennte.
  ** Es gibt Faelle, wo man einzeln splitten koennte, aber nicht
  ** als Gesamtheit, die sind jedoch rar und werden in der
  ** Praxis kaum auftreten. Dann sollte man den Block einfach
  ** manuell ein bisschen mehr aufteilen.
  */
  reason = mt_why_no_split(st, GLOB anfang, GLOB ende);
  if (reason != 0 && reason != ANFANG_ENDE)
  {
    form_alert(1, mt_errs[reason]);
    return;
  }

  /* Der nachfolgende Test wird eigentlich schon in mt_why_no_split() gemacht */
  if (GLOB anfang != 0)
  {
    if (formular(GLOB multit) == MTSOK)
    {
      a = GLOB anfang;
      tae = get_takt(a);
      
      /* Bestimme Schrittweite */
      /* Defaut: nicht aufteilen */
      step = GLOB ende - GLOB anfang;
      if (GLOB multit[MTSTAKT].ob_state & SELECTED)
        step = tae->aufloesung * tae->zaehler;
      if (GLOB multit[MTSMETR].ob_state & SELECTED)
        step = tae->aufloesung;
      
      /* Geht es auf? */
      if (step == 0)
      {
        form_alert(1, "[1][|No metrum defined, |so step size would be 0! ][ Cancel ]");
        return;
      }
      if ((GLOB ende - GLOB anfang) % step != 0)
        if (form_alert(1, "[1][|Block size is not a multiple |of the step size. The last part |will be smaller.][Continue|Cancel]")
            == 2)
          return;
          
      while (a < GLOB ende && ok)
      {
        e = a + step;
        if (e > GLOB ende)
          e = GLOB ende;
        if (!mt_do_split(a, e, PTEXT(GLOB multit, MTSNAME)))
          ok = FALSE;
        a = e;
      }
    }
  }
  
  /* Sollte eigentlich nicht noetig sein...
  ** Hier wird nur die Wirkung behoben, die Ursache ist noch da...
  ** (Ab der zweiten Stufe erscheinen ungueltige Werte)
  */
  mt_recalc_all(1, 11360);

  mt_check_st(GLOB xscore.sub_beg, NULL, 1, 11360);
#endif
}

#ifndef JUNIOR
bool mt_do_split(Aint a, Aint e, char *name)
{
  SUBT_EVENT *st[16], *newst, *parent;
  Aint reason, i, j;
  bool multi, full, candidate;
  TIME_EVENT *tie_from, *tie_to, *newtie;
  
  reason = mt_why_no_split(st, a, e);
  if (reason != 0)
  {
    form_alert(1, mt_errs[reason]);
    return FALSE;
  }
  for (i = 0; i < 16; i++)
    if (mt_depth(st[i]) >= MT_MAX_DEPTH)
    {
#ifdef GERMAN
      form_alert(1, "[1][|Verschachtelung zu tief!][Abbruch]");
#else
      form_alert(1, "[1][|Hierarchy too deep!][Abbruch]");
#endif
      return FALSE;
    }

  /* Are they in multiple parent sts? */
  multi = full = FALSE;
  for (i = 0; i < 16; i++)
  {
    if (GLOB score.enabled[i])
    {
      /* Does it use all of the parent's icons? */
      if (st[i] != NULL)
      {
        candidate = TRUE;
        for (j = 0; j < 16; j++)
          if (!(GLOB score.enabled[j]) && st[i]->chan[j])
            candidate = FALSE; /* We have one remaining */
        full |= candidate;
      }
      /* Does it use the same icons as its parent? */
      for (j = i + 1; j < 16; j++)
        if (GLOB score.enabled[j] && st[i] != st[j])
          multi = TRUE;
    }
  }
  
  if (multi)
  {
    if (form_alert(1,
#ifdef GERMAN
		"[1][|Es muss in mehrere Gruppen |aufgeteilt werden. |Wollen Sie das? ][OK|Abbruch]"
#else
		"[1][|Multiple splits have to |take place. |Is this what you want? ][OK|Cancel]"
#endif
		) != 1)
      return FALSE;
  }
  if (full)
  {
    if (form_alert(1,
#ifdef GERMAN
		"[1][|Es werden alle Ikonen aus der |bestehenden in die neue |Tempokurve \201bernommen][OK|Abbruch]"
#else
		"[1][|All icons will move to the |new curve. |Is this what you want? ][OK|Cancel]"
#endif
		) != 1)
      return FALSE;
  }

  /* Do it! */
  for (i = 0; i < 16; i++)
  {
    if (GLOB score.enabled[i] && st[i] != (SUBT_EVENT *)-1)
    {
      parent = st[i];
      newst = malloc(sizeof(SUBT_EVENT));
      if (newst == NULL)
      {
        nomem();
        return FALSE;
      }
      newst->from = a;
      newst->to   = e;
      /* Set anchors in parent */
      mt_insert(parent, newst->from);
      mt_insert(parent, newst->to);
      for (j = 0; j < 16; j++)
      {
        if (parent == st[j] && GLOB score.enabled[j])	/* Selbe Gruppe */
        {
          newst->chan[j] = TRUE;
          st[j] = (SUBT_EVENT *)-1; /* Schon bearbeitet */
        }
        else
          newst->chan[j] = FALSE;
      }
      /* Initialisieren */
      strncpy(newst->name, name, sizeof(newst->name));
      newst->ftempo = mt_get_tempo(parent, a);
      newst->ttempo = mt_get_tempo(parent, e);
      newst->realt  = NO_TIME;
      newst->tie_beg= NULL;
      newst->parent = parent;
      newst->children=NULL;
      newst->next   = NULL;
      newst->sti_anz= newst->cld_anz = 0; /* Eigentlich unnoetig */
      /* Tempokurve uebernehmen, Stuetzpunkte an anfang und ende nicht */
      tie_to = NULL;
      if (parent != NULL)
        tie_from = parent->tie_beg;
      else
        tie_from = GLOB score.tie_beg;
      while (tie_from != NULL && tie_from->time <= a)
        tie_from = tie_from->next;
      while (tie_from != NULL && tie_from->time < e)
      {
        newtie = malloc(sizeof(TIME_EVENT));
        if (newtie == NULL)
        {
          /* POSSIBLE MEMORY LEAK! */
          nomem();
          return FALSE;
        }
        *newtie = *tie_from;
        newtie->prev = tie_to;
        newtie->next = NULL;
        if (tie_to == NULL)
          /* First insertion */
          newst->tie_beg = newtie;
        else
          tie_to->next = newtie;
        tie_to = newtie;
        tie_from = tie_from->next;
      }
      mt_2points(newst);
      /* Einhaengen und zur aktuellen Kurve machen */
      GLOB xscore.sub_pos = newst;
      if (parent == NULL)
      {
        newst->next = GLOB xscore.sub_beg;
        GLOB xscore.sub_beg = newst;
      }
      else
      {
        newst->next = parent->children;
        parent->children = newst;
      }
    } /* if (GLOB score.enabled[i] */
  } /* for (i) */
  mt_check_st(GLOB xscore.sub_beg, NULL, 1, 11360);
  return TRUE;
}
#endif

void mt_join(Aint time)
{
#ifndef JUNIOR
  SUBT_EVENT *st[16], *prev;
  Aint i, j, fill;
  bool children = FALSE;
  
  fill = 0;
  for (i = 0; i < 16; i++)
  {
    if (GLOB score.enabled[i])
    {
      st[fill] = mt_get_st(time, i);
      if (st[fill] != NULL)
      {
        if (st[fill]->children != NULL)
          children = TRUE;
        for (j = 0; j <= fill; j++)
          if (st[j] == st[fill])
            break;
        /* We have found a new, unique one */
        if (j == fill)
          fill++;
      }
    }
  }
  if (fill == 0)
  {
#ifdef GERMAN
    form_alert(1, "[1][|Keine abgespaltete Tempokurve |an dieser Stelle! ][Abbruch]");
#else
    form_alert(1, "[1][|No split tempo at this moment! ][Cancel]");
#endif
    return;
  }
  if (fill > 1 || children)
  {
    /* Sie koennten Kinder voneinander sein, was weitere Tests noetig
     * machen wuerde
     */
#ifdef GERMAN
    form_alert(1, "[1][|Mehrere Tempokurven wrden gel”scht! ][Abbruch]");
#else
    form_alert(1, "[1][|Multiple tempos would be deleted! ][Cancel]");
#endif
    return;
  }
  if (st[0]->parent != NULL)
    prev = st[0]->parent->children;
  else
    prev = GLOB xscore.sub_beg;
  if (prev != st[0])
  {
    /* Not first in queue */
    while (prev->next != st[0])
      prev = prev->next;
    prev->next = st[0]->next;
    mt_free_st(st[0]);
  }
  else
  {
    /* Mine is first in queue */
    if (st[0]->parent != NULL)
      st[0]->parent->children = st[0]->next;
    else
      GLOB xscore.sub_beg = st[0]->next;
    mt_free_st(st[0]);
  }
  mt_check_active();
  mt_check_st(GLOB xscore.sub_beg, NULL, 1, 11360);
#endif /*JUNIOR*/
}


static void mt_remove_tie(SUBT_EVENT *st)
{
  TIME_EVENT *tie, *tie_pre;
  
  tie = st->tie_beg;
  while (tie != NULL)
  {
    tie_pre = tie;
    tie = tie->next;
    tie_pre->next = tie_pre->prev = NULL;
    free(tie_pre);
  }
}

static SUBT_EVENT *mt_remove_st(SUBT_EVENT *st, Aint a, Aint e)
{
  SUBT_EVENT *st_pre, *st_ret, *st_old;
  
  st_pre = NULL;
  st_ret = st;
  while (st != NULL)
  {
  mt_show_count(GLOB xscore.sub_beg);  
    if (st->from < e && a < st->to || st->from + 4 > st->to || st->to > 11360)
    {
      /* Dieser ist mindestens teilweise drin, also loeschen */
      /* Oder dann ist er zu klein */
      /* Oder dann reicht er ueber das Ende hinaus */
      if (st->children != NULL)
        mt_remove_st(st->children, 1, 11360); /* Zuerst alle Kinder */
      /* Den Rueckgabewert von mt_remove_st brauchen wir nicht,
      ** da der Vater demnaechst auch abtritt
      */
      mt_remove_tie(st);
      st_old = st;
      /* Aushaengen */
      if (st_pre != NULL)
      {
        st_pre->next = st->next;
        st_pre = st;
      }
      else
      {
        /* Erster, also Head nachfuehren und pre auf NULL lassen */
        st_ret = st->next;
      }
      st = st->next;
#ifndef MEMLEAK
    /* THIS IS A MEMORY LEAK! BUT OTHERWISE, BOMBS WILL RESULT... */
    free(st_old);
#endif
      st_old = NULL;
    }
    else
    {
      st_pre = st;
      st = st->next;
    }
  }
  return st_ret;
}

void mt_remove(Aint a, Aint e)
{
  if (GLOB xscore.sub_beg != NULL)
    GLOB xscore.sub_beg = mt_remove_st(GLOB xscore.sub_beg, a, e);
  mt_check_st(GLOB xscore.sub_beg, NULL, 1, 11360);
}


static void mt_move_st_fwd(SUBT_EVENT *st, Aint a, Aint e, Aint time)
{
  TIME_EVENT *tie;

  if (a >= e || e >= time)
  {
    form_alert(1, "[1][|You really cannot move |that way! ][Cancel]");
    return;
  }
  
  while (st != NULL)
  {
    /* Die im "Block" nach hinten (hoehere Zeiten) schieben */
    if (st->from >= a && st->to <= e)
    {
      st->from += time - e;
      st->to += time - e;
      tie = st->tie_beg;
      while (tie != NULL)
      {
        tie->time += time - e;
        tie = tie->next;
      }
      if (st->children != NULL)
        mt_move_st_fwd(st->children, a, e, time);
    }
    else
    {
      /* Die ausserhalb nach vorne (niedrigere Zeiten) schieben */
      if (st->from >= e && st->to <= time)
      {
        st->from += a - e;
        st->to += a - e;
        tie = st->tie_beg;
        while (tie != NULL)
        {
          tie->time += a - e;
          tie = tie->next;
        }
        if (st->children != NULL)
          mt_move_st_fwd(st->children, a, e, time);
      }
    }
    st = st->next;
  }
}


void mt_move(Aint a, Aint e, Aint time)
{
#ifndef JUNIOR
  if (GLOB xscore.sub_beg != NULL)
  {
    if (time > e)
    {
      mt_split_at(a);
      mt_split_at(e);
      mt_split_at(time);
      mt_move_st_fwd(GLOB xscore.sub_beg, a, e, time);
      mt_recalc_all(1, 11360);
    }
    else
      if (time < a)
      {
        mt_split_at(a);
        mt_split_at(e);
        mt_split_at(time);
        mt_move_st_fwd(GLOB xscore.sub_beg, time, a, e);
        mt_recalc_all(1, 11360);
      }
      else
        form_alert(1, "[1][|You cannot move that way! ][Cancel]");
  }
  mt_check_st(GLOB xscore.sub_beg, NULL, 1, 11360);
#endif /*JUNIOR*/
}


#ifndef JUNIOR
static void mt_dehn_st(SUBT_EVENT *st, Aint a, Aint e, Aint faktor, Aint delta)
{
  TIME_EVENT *tie;

  while (st != NULL)
  {
    if (st->to > a)
    {
      if (st->from < e)
      {
        /* Drinnen */
        st->from += (st->from - a) * (faktor - 1);
        st->to   += (st->to   - a) * (faktor - 1);
        st->ftempo *= faktor;
        if (st->ftempo > 4260)
          st->ftempo = 4260;
        st->ttempo *= faktor;
        if (st->ttempo > 4260)
          st->ttempo = 4260;

        /* Tempo anpassen */
        tie = st->tie_beg;
        while (tie != NULL)
        {
          tie->time  += (tie->time - a) * (faktor - 1);
          tie->tempo *= faktor;
          if (tie->tempo > 4260)
            tie->tempo = 4260;
          tie = tie->next;
        }
      }
      else /* Dahinter */
      {
        st->from += delta;
        st->to   += delta;
        
        /* Tempo anpassen */
        tie = st->tie_beg;
        while (tie != NULL)
        {
          tie->time += delta;
          tie = tie->next;
        }
      }
      /* Alle Unterkurven anpassen */
      if (st->children != NULL)
        mt_dehn_st(st->children, a, e, faktor, delta);
    }
    st = st->next;
  }
}
#endif /*JUNIOR*/


void mt_dehn(Aint a, Aint e, Aint faktor, Aint delta)
{
#ifndef JUNIOR
  mt_dehn_st(GLOB xscore.sub_beg, a, e, faktor, delta);
  mt_check_st(GLOB xscore.sub_beg, NULL, 1, 11360);
#endif /*JUNIOR*/
}

#ifndef JUNIOR
static void mt_stauch_st(SUBT_EVENT *st, Aint a, Aint e, Aint faktor, Aint delta)
{
  TIME_EVENT *tie, *tie_pos;
  
  while (st != NULL)
  {
    if (st->to > a)
    {
      if (st->from < e)
      {
        /* Drinnen */
        st->from =  a + (st->from - a) / faktor;
        st->to   =  a + (st->to   - a) / faktor;
        /* Zu kleine belassen, sie werden in einem separaten Durchgang entfernt */
        st->ftempo /= faktor;
        if (st->ftempo < 32)
          st->ftempo = 32;
        st->ttempo /= faktor;
        if (st->ttempo < 32)
          st->ttempo = 32;

        tie = st->tie_beg;  
        /* Tempo anpassen */
        while (tie != NULL)
        {
          tie->time = a + (tie->time - a) / faktor;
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
      }
      else /* Dahinter */
      {
        st->from += delta;
        st->to   += delta;
        
        /* Tempo anpassen */
        tie = st->tie_beg;
        while (tie != NULL)
        {
          tie->time += delta;
          tie = tie->next;
        }
      }
      /* Alle Unterkurven anpassen */
      if (st->children != NULL)
        mt_stauch_st(st->children, a, e, faktor, delta);
    }
    st = st->next;
  }
}
#endif /*JUNIOR*/

void mt_stauch(Aint a, Aint e, Aint faktor, Aint delta)
{
#ifndef JUNIOR
  mt_stauch_st(GLOB xscore.sub_beg, a, e, faktor, delta);
  /* Loesche nichts, ausser den zu kleinen, die oben entstanden sein koennen */
  mt_remove(0,0);
  mt_check_st(GLOB xscore.sub_beg, NULL, 1, 11360);
#endif /*JUNIOR*/
}

void mt_clear_subtmap(SUBT_EVENT *st)
{
  TIME_EVENT *tie;
  /* Scanne alle Eintraege ab und loesche den realt der Elemente in
   * der Queue (next) wie auch derjenigen im Baum (children) und
   * der eigentlichen Zeiten.
   */
  while (st != NULL)
  {
    st->realt = NO_TIME;

    tie = st->tie_beg;
    while (tie != NULL)
    {
      tie->realt = NO_TIME;
      tie = tie->next;
    }

    if (st->children != NULL)
      mt_clear_subtmap(st->children);
    st = st->next;
  }
}

long mt_get_time_st(SUBT_EVENT *st, Aint time)
{
  TIME_EVENT *tie;
  unsigned long oldrealt;
  unsigned Aint oldtime, oldtempo;
  double a, b, c, fa, fb, fc, dist;
  
  /* Plain ol' function */
  if (st == NULL)
    return stom_time(time, TRUE);
  
  /* realt zuerst berechnen, wird u.U. zu aufwendig berechnet,
   * wenn die Kurve mehrstufig ist und nicht alle am selben Ort beginnen.
   * Aber es macht zumindest, was man will! */
  if (st->realt == NO_TIME)
    st->realt = mt_get_time_st(st->parent, st->from);

  /* Wir haben, was wir wollen. Die <= und >= sind Vorsichtsmassnahmen */
  if (time <= st->from)
    return st->realt;
  if (time >= st->to)
    return mt_get_time_st(st->parent, time);

  /* Liste durchscannen und noetigenfalls realt setzen */
  oldrealt = st->realt;
  oldtime  = st->from;
  oldtempo = st->ftempo;
  tie = st->tie_beg;
  check(tie == NULL, "(mt_get_time_st) st(%ld)->tie_beg == NULL", st);
  
  while (tie != NULL && tie->time < time)
  {
    if (tie->realt == NO_TIME)
    {
      a    = (double)oldtime;
      b    = (double)tie->time;
      fa   = (double)oldtempo;
      fb   = (double)tie->tempo;

      dist = (fa != fb) ? (b - a) * log(fb / fa) / (fb - fa) :
                          (b - a)                /     fa    ;
      /*
      ** "dist" gibt jetzt die reale Dauer eines Score-Zeit-Intervalls
      ** in Minuten an. --> Umrechnung in timer-Intervalle.
      ** 60 * 200 = 12000
      */
      dist *= 12000.0;

      tie->realt = oldrealt + (unsigned long) (dist + 0.5);
    }
    /* Zum naechsten */
    oldrealt = tie->realt;
    oldtime  = tie->time;
    oldtempo = tie->tempo;
    tie      = tie->next;
  }
  
  /* So, jetzt zur Berechnung des gefragten Wertes */
  a    = (double)oldtime;
  fa   = (double)oldtempo;

  if (tie != NULL)
  {
    c  = (double)tie->time;
    fc = (double)tie->tempo;
  }
  else
  {
    c  = (double)st->to;
    fc = (double)st->ttempo;
  }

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

  return oldrealt + (unsigned long)(dist + 0.5);
}

long mt_get_time_icon(Aint icon, Aint time)
{
  return mt_get_time_st(mt_get_st(time, icon), time);
}

static double mt_deltat(double a, double b, double fa, double fb)
{
  double dist;
  
  dist = (fa != fb) ? (b - a) * log(fb / fa) / (fb - fa) :
                      (b - a)                /     fa    ;
  /*
  ** "dist" gibt jetzt die reale Dauer eines Score-Zeit-Intervalls
  ** in Minuten an. --> Umrechnung in timer-Intervalle.
  ** 60 * 200 = 12000
  */
  dist *= GLOB scale;
  return dist;
}


#ifndef JUNIOR
static Aint mt_b_update(Aint bild, Aint time, SUBT_EVENT *st,
                        SUBT_EVENT *valid[2])
{
  Aint i, oldx, oldy, x, y;
  bool draw;
  TIME_EVENT *tie;
  
  while (st != NULL)
  {
    draw = FALSE;
    /* What to hide */
    if (GLOB xscore.contstate.minor == 0
     || st == valid[0] || st == valid[1])
    {
      for (i = 0; i < 16; i++)
        if (GLOB score.enabled[i] && st->chan[i])
        {
          draw = TRUE;
          break;
        }
    }

    if (st->to >= time && time + 568 > st->from)
    {
      if (draw)
      {
        /* Besonders hervorheben? (benutzt so moeglichst wenige VDI-Aufrufe) */
        if (st == GLOB xscore.sub_pos)
          vsl_type(GLOB vdi_hand, SOLID);
      
        /*
        ** Zeichnen
        */
        /* Ersten Punkt bestimmen */
        tie = st->tie_beg;
        if (st->from >= time)
        {
          oldx = st->from - time + 1;
          oldy = lin2log(bild, (double)st->ftempo);
        }
        else
        {
          while (tie != NULL && tie->time < time)
            tie = tie->next;
          oldx = 0;
          oldy = lin2log(bild, (double)mt_get_tempo(st, time - 1));
        }
      
        /* Linien weiterfuehren */
        while (tie != NULL && tie->time < time + 568)
        {
          x = tie->time - time + 1;
          y = lin2log(bild, (double)tie->tempo);
          b_line(bild, oldx, oldy, x, y);
          oldx = x;
          oldy = y;
          tie = tie->next;
        }
      
        /* Linie abschliessen */
        if (tie == NULL || st->to >= time + 568)
        {
          /* Letztes Segment */
          if (st->to >= time + 568)
          {
            x = 569;
            y = lin2log(bild, (double)mt_get_tempo(st, time + 567 > 11360 ? 11360 : time + 567));
          }
          else
          {
            x = st->to - time + 1;
            y = lin2log(bild, (double)st->ttempo);
            /* Schlusspixel zeichnen */
            b_line(bild, x, y, x, y);
          }
        }
        else
        {
          /* Wuerde noch weitergehen */
          x = 569;
          y = lin2log(bild, (double)mt_get_tempo(st, time + 567 > 11360 ? 11360 : time + 567));
        }
        /* Letzte Verbindungslinie zeichnen */
        b_line(bild, oldx, oldy, x, y);

        /* War dieser hervorzuheben? Wieder zurueck! */
        if (st == GLOB xscore.sub_pos)
          vsl_type(GLOB vdi_hand, USERLINE);
      } /* if (draw) */

      /* Noch Kinderkurven zeichnen? */
      if (st->children)
        mt_b_update(bild, time, st->children, valid);
    }
    st = st->next;
  }
  return 0;
}
#endif /*JUNIOR*/

Aint mt_update(Aint bild, Aint time)
{
#ifndef JUNIOR
  Aint retval;
  SUBT_EVENT *valid[2];
  
  /* Welche Kurven sind sichtbar */
  valid[0] = GLOB xscore.sub_pos;
  switch (GLOB xscore.contstate.minor)
  {
  case 1:	if (valid[0] != NULL)	/* Active and parent */
  		  valid[1] = valid[0]->parent;
  		break;
  case 2:	valid[1] = NULL;	/* Active and master */
  		break;
  case 3:	valid[1] = valid[0];	/* Active only */
  		break;
  }

  vsl_type(GLOB vdi_hand, USERLINE);
  retval = mt_b_update(bild, time, xscore.sub_beg, valid);
  vsl_type(GLOB vdi_hand, SOLID);
  return retval;
#else
  return 0;
#endif /*JUNIOR*/
}

unsigned long mt_stom_time(unsigned Aint time, bool timemap, Aint icon)
{
  if (timemap && icon != -1)
    return mt_get_time_icon(icon, time);
  else
    return stom_time(time, timemap);
}

#ifndef JUNIOR
static Aint mt_bend_tempo(SUBT_EVENT *st, unsigned long deltat, double faktor)
{
  long left, middle, right, sum;
  double tempo;
  Aint i, j, exact;
  Aint random=0;	/* Einfachster "Zufalls"zahlenalgorithmus */
  bool anschlag;
  TIME_EVENT *ltie, *rtie, *tie;

#ifdef DEBUG
  printf("\033H");
#endif

#if 0 /* Funktioniert nicht und ist eigentlich auch nutzlos... */
  /* Grober Test, ob das ueberhaupt moeglich waere */
  check0(umuldiv(st->to - st->from, 12000, 32) >= deltat,
        "(mt_bend_tempo) can't go slower than 32 bpm");
  check0(umuldiv(st->to - st->from, 12000, 4096) <= deltat,
        "(mt_bend_tempo) can't go faster than 4096 bpm");
#endif
  
  /* Assure that there are at least 2 TIME_EVENTS */
  mt_2points(st);

  i = 0;
  exact = -1;
  for (j = 0; j < 3 && exact != i; j++)
  {
  exact = -1;

  if (j == 2)
  {
    /* An den Enden Stuetzpunkte einfuegen */
    mt_insert(st, st->from + 1);
    mt_insert(st, st->to - 1);
  }
  if (j == 1)
  {
    /* Bei jeweils einem Drittel Stuetzpunkte einfuegen */
    mt_insert(st, (st->from * 2 + st->to) / 3);
    mt_insert(st, (st->from + 2 * st->to) / 3);
  }
  for (i = 0; i < ITERATIONS && exact != i; i++)
  {
    check(faktor <= 0.0, "(mt_bend_tempo) faktor bad: %lg", faktor);

    /* Korrigieren */
    tie = st->tie_beg;
    anschlag = FALSE;
    while (tie != NULL)
    {
      if (i >= COARSE_ITERATIONS)
      {
        tempo = (double)tie->tempo;
        random++;
        if (random == RANDOMSTEL)
        {
          random = 0;
          if (faktor > 1.0)
            tempo++;
          else if (faktor < 1.0)
            tempo--;
        }
      }
      else
        tempo = (double)tie->tempo * faktor;
      /* Mit double testen, falls Aint-Werteberich verlassen wurde... */
      if (tempo > 4096.0)
      {
        tempo = 4096.0;
        anschlag = TRUE;
      }
      else if (tempo < 32.0)
      {
        tempo = 32.0;
        anschlag = TRUE;
      }

      tie->tempo = (Aint)(tempo + 0.5);

      /* Dirty muss immer gesetzt werden, da die vorherigen ihr tempo „ndern */
      tie->realt = NO_TIME;
      tie = tie->next;
    }
    ltie = st->tie_beg;
    left = (long)(mt_deltat(st->from, ltie->time, st->ftempo, ltie->tempo) + 0.5);
  
    middle = 0.0;
    rtie = ltie;
    while (rtie->next != NULL)
    {
      middle += (long)(mt_deltat(rtie->time, rtie->next->time, 
				 rtie->tempo, rtie->next->tempo) + 0.5);
      rtie = rtie->next;
    }
  
    right = (long)(mt_deltat(rtie->time, st->to, rtie->tempo, st->ttempo) + 0.5);

    sum = left + middle + right;
#ifdef DEBUG
    printf("st=%8p, faktor=%8lg, soll=%4ld, ist=%4ld \n",
           st, faktor, deltat, sum);
#endif
    faktor = (double)sum / (double)deltat;
    if (anschlag)
    {
      /* Ein bisschen verstaerken, um wieder alle ins Spiel zurueckzuholen */
      if (faktor > 1.0)
        faktor *= 1.1;
      else if (faktor < 1.0)
        faktor /= 1.1;

      /* verschiebe die aeussersten Stuetzpunkte weiter nach aussen */
      if (ltie->time > st->from + 1)
      {
        if (mt_may_move(st, ltie->time) == MT_ALL)
          /* Bei /2 bleibt er sicher noch >= 1, wenn er vorher > 1 war */
          ltie->time = st->from + (ltie->time - st->from) / 2;
        else
          mt_insert(st, st->from + (ltie->time - st->from) / 2);
      }
      if (rtie->time < st->to - 1)
      {
        if (mt_may_move(st, rtie->time) == MT_ALL)
          /* Bei /2 bleibt er sicher noch >= 1, wenn er vorher > 1 war */
          rtie->time = st->to - (st->to - rtie->time) / 2;
        else
          mt_insert(st, st->to - (st->to - rtie->time) / 2);
      }
    }
    if (sum + 4 > deltat && sum - 4 < deltat && exact < i)
      exact = i + 1;
    random = (random + i) % RANDOMSTEL;
  }
  }
  check0(exact != i, "(mt_bend_time) not exact");
  return 0;
}
#endif /*JUNIOR*/

Aint mt_recalc(SUBT_EVENT *st, Aint from, Aint to)
{
#ifndef JUNIOR
  double faktor;
  Aint newttempo, newftempo;

  while (st != NULL)
  {
    if (from <= st->to && st->from <= to)
    {
      /* Fix this one */
      /* First, start with the tempo information in the header */
      newftempo = mt_get_tempo(st->parent, st->from);
      newttempo = mt_get_tempo(st->parent, st->to);
      faktor    = ((double)newftempo/(double)st->ftempo
                   + (double)newttempo/(double)st->ttempo) / 2.0;
      st->ftempo = newftempo;
      st->ttempo = newttempo;
      mt_bend_tempo(st, mt_get_time_st(st->parent, st->to)
                      - mt_get_time_st(st->parent, st->from), faktor);
    }
    /* Fix its children (diese sind immer echte Teilmengen und
     * muessen auf der ganzen Laenge angepasst werden) 
     */
    if (st->children != NULL)
      mt_recalc(st->children, st->from, st->to);

    st = st->next;
  }
#endif /*JUNIOR*/
  return 0;
}

void mt_recalc_all(Aint a, Aint e)
{
  recalc_timemap(TRUE);
  if (GLOB xscore.sub_beg != NULL)
    mt_recalc(GLOB xscore.sub_beg, a, e);
  mt_check_active();
}


static bool mt_range(Aint value, Aint min, Aint max)
{
  return value <= max && value >= min;
}

static bool mt_find_glob_curve(unsigned Aint xmin, unsigned Aint xmax,
			       unsigned Aint ymin, unsigned Aint ymax,
			       TWOPOINTS *env)
{
  bool retval = FALSE;
#ifndef JUNIOR
  TIME_EVENT *tie;

  if (GLOB xscore.contstate.minor == 3 && GLOB xscore.sub_pos != NULL
   || GLOB xscore.contstate.minor == 1
      && GLOB xscore.sub_pos != NULL && GLOB xscore.sub_pos->parent != NULL)
    return FALSE;

  tie = GLOB score.tie_beg;
  while (tie != NULL)
  {
    if (mt_range(tie->time, xmin, xmax) && mt_range(lin3log(tie->tempo), ymin, ymax))
    {
      retval = TRUE;
      GLOB xscore.sub_pos = NULL;
      if (tie->prev != NULL)
      {
        env->x1 = tie->prev->time;
        env->y1 = lin3log(tie->prev->tempo);
      }
      else
      {
        env->x1 = 0;
        env->y1 = lin3log(mt_get_tempo(NULL, 1));
      }
      if (tie->next != NULL)
      {
        env->x2 = tie->next->time;
        env->y2 = lin3log(tie->next->tempo);
      }
      else
      {
        env->x2 = 11360;
        env->y2 = lin3log(mt_get_tempo(NULL, 11360));
      }
    }
    tie = tie->next;
  }
#endif /*JUNIOR*/
  return retval;
}

static bool mt_has_curve(unsigned Aint xmin, unsigned Aint xmax,
			 unsigned Aint ymin, unsigned Aint ymax,
			 TWOPOINTS *env, SUBT_EVENT *st, SUBT_EVENT *valid[2])
{
  bool retval = FALSE;
  bool visible;
  Aint i;
  TIME_EVENT *tie;
  
  while (st != NULL && retval == FALSE)
  {
    visible = FALSE;
    /* What to hide */
    if (GLOB xscore.contstate.minor == 0
     || st == valid[0] || st == valid[1])
    {
      for (i = 0; i < 16; i++)
        if (GLOB score.enabled[i] && st->chan[i])
        {
          visible = TRUE;
          break;
        }
    }
    if (visible && st->from <= xmax && xmin <= st->to)
    {
      if (mt_range(st->to, xmin, xmax) && mt_range(lin3log(st->ttempo), ymin, ymax)
       || mt_range(st->from, xmin, xmax) && mt_range(lin3log(st->ftempo), ymin, ymax))
      {
        retval = TRUE;
        GLOB xscore.sub_pos = st;
        if (mt_range(st->to, xmin, xmax) && mt_range(lin3log(st->ttempo), ymin, ymax))
        {
          env->x1 = env->x2 = st->to;
          env->y1 = env->y2 = lin3log(st->ttempo);
        }
        else
        {
          env->x1 = env->x2 = st->from;
          env->y1 = env->y2 = lin3log(st->ftempo);
        }
      }
      else
      {
        tie = st->tie_beg;
        while (tie != NULL)
        {
          if (mt_range(tie->time, xmin, xmax) && mt_range(lin3log(tie->tempo), ymin, ymax))
          {
            retval = TRUE;
            GLOB xscore.sub_pos = st;
            if (tie->prev != NULL)
            {
              env->x1 = tie->prev->time;
              env->y1 = lin3log(tie->prev->tempo);
            }
            else
            {
              env->x1 = st->from;
              env->y1 = lin3log(st->ftempo);
            }
            if (tie->next != NULL)
            {
              env->x2 = tie->next->time;
              env->y2 = lin3log(tie->next->tempo);
            }
            else
            {
              env->x2 = st->to;
              env->y2 = lin3log(st->ttempo);
            }
          }
          tie = tie->next;
        }
      }
      if (st->children != NULL)
        retval = mt_has_curve(xmin, xmax, ymin, ymax, env,
                 st->children, valid);
    }
    st = st->next;
  }
  return retval;
}

bool mt_find_curve(unsigned Aint t0, unsigned Aint x, unsigned Aint y,
		   TWOPOINTS *env)
{
  bool retval = FALSE;
#ifndef JUNIOR
  SUBT_EVENT *valid[2];
  
  /* Welche Kurven sind sichtbar */
  valid[0] = GLOB xscore.sub_pos;
  switch (GLOB xscore.contstate.minor)
  {
  case 1:	if (valid[0] != NULL)	/* Active and parent */
  		  valid[1] = valid[0]->parent;
  		break;
  case 2:	valid[1] = NULL;	/* Active and master */
  		break;
  case 3:	valid[1] = valid[0];	/* Active only */
  		break;
  }

  t0--; /* Eigentlich sollte es so gehen... Tja... */
  if (GLOB xscore.sub_beg == NULL)
  {
    if (mt_find_glob_curve(t0 + x, t0 + x, y, y, env)
     || mt_find_glob_curve(t0 + x - 1, t0 + x + 1, y - 1, y + 1, env))
      retval = TRUE;
  }
  else
  {
    /* Suche nach Punkten mit folgender Prioritaet:
     * 1. exaktes Subtempo
     * 2. exaktes Globales Tempo
     * 3. grobes  Subtempo
     * 4. grobes  Globales Tempo
     */
    if (mt_has_curve(t0 + x, t0 + x, y, y, env, GLOB xscore.sub_beg, valid)
     || mt_find_glob_curve(t0 + x, t0 + x, y, y, env)
     || mt_has_curve(t0 + x - 1, t0 + x + 1, y - 1, y + 1, env, GLOB xscore.sub_beg, valid)
     || mt_find_glob_curve(t0 + x - 1, t0 + x + 1, y - 1, y + 1, env))
      retval = TRUE;
  }
  t0++;
  if (retval == TRUE)
  {
    env->x1 -= t0;
    env->x2 -= t0;
  }
#endif /*JUNIOR*/
  return retval;
}

unsigned Aint mt_test(SUBT_EVENT *st, unsigned Aint t_window,
		      unsigned Aint t_offset, TWOPOINTS *env)
{
  unsigned Aint time, prevtime, nexttime;
  /* Must be signed because we do some signed arithmetic on it */
  Aint prevtempo, nexttempo;
  double val;
  TIME_EVENT *tie_pos;

  if (st == NULL)
    return t_test(t_window, t_offset, env);
  
  graf_mouse(HOURGLASS, NULL);

  /*
   ** Test Parameter t_window
   */
  check(t_window < 1 || t_window > 11360 - 568 + 1,
	"(mt_test) wrong parameter t_window %u", t_window);

  /*
   ** Test Parameter t_offset
   */
  check(t_offset < 1 || t_offset > 568,
	"(mt_test) wrong parameter t_offset %u", t_offset);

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
  tie_pos	= st->tie_beg;
  while (tie_pos != NULL && tie_pos->time != time)
    tie_pos = tie_pos->next;

  if (tie_pos == NULL || tie_pos->time != time)
  {
    /*
     ** Das gesuchte Ereignis existiert nicht.
     */
    graf_mouse(ARROW, NULL);
    return 0;
  }

  /*
   ** Das gesuchte Ereignis existiert.
   ** Jetzt werden die Werte der Nachbarn bestimmt und wie in "b_update"
   ** in Bild-Koordinaten umgerechnet und in "env" zurueckgegeben.
   */

  /*
   ** Zuerst der Vorgaenger
   */
  if (tie_pos->prev == NULL)
  {
    /*
     ** Vorgaenger existiert nicht.
     */
    prevtime = st->from;
    prevtempo= st->ftempo;
  }
  else
  {
    prevtime = tie_pos->prev->time;
    prevtempo= tie_pos->prev->tempo;
  }
  if (prevtime < t_window)
  {
    /*
    ** Interpoliere Werte zur Offset-Zeit 0.
    ** (tempo muss signed berechnet werden!)
    */
    val = (double)(t_window - 1   - prevtime )
        / (double)(tie_pos->time  - prevtime )
        * (double)(tie_pos->tempo - prevtempo);

    env->x1  = 0;
    env->y1 = lin3log((double)prevtempo + val + 0.5);
  }
  else
  {
    /*
    ** Gebe Werte des Vorgaengers zurueck.
    */
    env->x1  = prevtime - t_window + 1;
    env->y1 = lin3log((double)prevtempo);
  }

  /*
   ** Jetzt der Nachfolger
   */
  if (tie_pos->next == NULL)
  {
    /*
     ** Nachfolger existiert nicht.
     */
    nexttime = st->to;
    nexttempo= st->ttempo;
  }
  else
  {
    nexttime = tie_pos->next->time;
    nexttempo= tie_pos->next->tempo;
  }
  if (nexttime > t_window + 567)
  {
    /*
     ** Interpoliere Werte zur Offset-Zeit 569.
     ** (tempo muss signed berechnet werden!)
     */
    val = (double)(t_window + 568 - tie_pos->time )
        / (double)(nexttime       - tie_pos->time )
        * (double)(nexttempo      - tie_pos->tempo);
    env->x2  = 569;
    env->y2 = lin3log((double)tie_pos->tempo + val + 0.5);
  }
  else
  {
    /*
     ** Gebe Werte des Nachfolgers zurueck.
     */
    env->x2  = nexttime - t_window + 1;
    env->y2 = lin3log((double)nexttempo);
  }

  graf_mouse(ARROW, NULL);

  return lin3log((double)tie_pos->tempo);
}

Aint mt_edit(SUBT_EVENT *st, unsigned Aint t_alt, unsigned Aint t_neu, unsigned Aint tempo)
{
#ifndef JUNIOR
   TIME_EVENT  *tie_pos;

   Aint        real_tempo;
   Aint        gefunden, move;
   Aint moving;

   if (st == NULL)
   {
     /* Neuerstellung ueberall erlaubt */
     if (t_alt != 0)
     {
       moving = mt_may_move(NULL, t_alt);
       if (t_neu == 0 && (moving & MT_ALL) != MT_ALL)
       {
#ifdef GERMAN
         form_alert(1, "[1][|Dieses Ereignis darf nicht |gel”scht werden! ][Abbruch]");
#else
         form_alert(1, "[1][|This event must not |be removed! ][Cancel]");
#endif
         return FALSE;
       }
       if (t_neu != t_alt && !(moving & MT_HORIZONTAL))
       {
#if BE_HARSH_TO_THE_USER
#ifdef GERMAN
         form_alert(1, "[1][|Dieses Ereignis darf nur |vertikal verschoben werden! ][Abbruch]");
#else
         form_alert(1, "[1][|This event must not |be moved horizontally! ][Cancel]");
#endif
         return FALSE;
#else
         t_neu = t_alt;
#endif
       }
     }
     return t_edit(t_alt, t_neu, tempo);
   }

   /*
   ** Ist t_alt = 0, so wird ein neues Tempowechsel-Ereignis (t_neu,tempo)
   ** erzeugt, ist t_neu = 0, so wird das Ereignis zum Zeitpunkt t_alt
   ** geloescht. Wenn t_alt und t_neu im Bereich [1..11360] sind, wird das
   ** Ereignis zum Zeitpunkt t_alt ersetzt durch ein Ereignis (t_neu,tempo).
   ** Die Ereignisse zum Zeitpunkt 1 und 11360 koennen zeitlich nicht
   ** verschoben werden.
   */

   graf_mouse(HOURGLASS, NULL);

   /*
   ** Test parameters t_alt und t_neu
   */

   check2(t_alt > 11360 || t_neu > 11360,
     "(mt_edit) invalid parameters t_alt %u, t_neu %u", t_alt, t_neu);

   /*
   ** Test und Konvertierung des Parameters tempo
   */
   check(t_neu != 0 && (tempo < 1 || tempo > 142),
      "(mt_edit) invalid parameter tempo %u", tempo);

   real_tempo = (Aint)(exp (((double)(tempo + 99) / 20.0) * M_LN2) + 0.5);

   /*
   ** Test, ob neuen event erzeugen, oder alten aendern:
   */
   if (t_alt == 0)
   {
      /*
      ** Teste, ob der neue Event im gueltigen Bereich ist.
      ** Wenn nein, hat der Benutzer einfach ausserhalb geklickt,
      ** und das wird ignoriert
      */
      if( t_neu <= st->from || t_neu >= st->to)
      {
        graf_mouse(ARROW, NULL);
        return 0;
   }

      mt_insert(st, t_neu);

      /*
      ** Suche Zeitpunkt t_neu in der Kette
      */
      tie_pos       = st->tie_beg;
      while (tie_pos != NULL && tie_pos->time != t_neu)
        tie_pos = tie_pos->next;

      check0(tie_pos == NULL,
        "(mt_edit) error 9 in time event queue");

      tie_pos->tempo = real_tempo;
      tie_pos->realt = 0;
   }
   else /*  t_alt != 0 */
   {
      if (t_neu == 0)
      {
         /*
         ** event zum Zeitpunkt t_alt loeschen
         */

	 /* At least two points */
	 mt_2points(st);
         if (mt_may_move(st, t_alt) != MT_ALL || 
             st->tie_beg->next->next == NULL)
         {
            /* Either it is immobile or we would not have at least 2 points */
            graf_mouse(ARROW, NULL);
            form_alert(1,
#ifdef GERMAN
        "[1][Dieses Tempowechsel-Ereignis|darf nicht gel”scht werden][ OK ]");
#else
        "[1][|This tempo change may not |be deleted!][    OK    ]");
#endif
            return 0;
         }

         /*
         ** jetzt ist t_alt in [2..11359]
         */
         tie_pos = st->tie_beg;
         while (tie_pos != NULL && tie_pos->time != t_alt)
           tie_pos = tie_pos->next;

         check(tie_pos == NULL,
           "(mt_edit) nothing to delete at time %u", t_alt);

	 /* Aushaengen und freigeben */         
         if (tie_pos->prev == NULL)
         {
           /* Dann ist tie_pos->next sicher != NULL */
           st->tie_beg = tie_pos->next;
           tie_pos->next->prev = NULL;
         }
         else
         {
           if (tie_pos->next == NULL)
           {
             /* Dann ist tie_pos->prev sicher != NULL */
             tie_pos->prev->next = NULL;
           }
           else
           {
             /* Der vorherige und der naechste sind != NULL */
             tie_pos->prev->next = tie_pos->next;
             tie_pos->next->prev = tie_pos->prev;
           }
         }
         free(tie_pos);
         tie_pos = NULL;
      }
      else
      {
         /*
         ** event zum Zeitpunkt t_alt in (t_neu,tempo) aendern
         */

         tie_pos       = st->tie_beg;
         gefunden      = 0;

         while ((!gefunden) && (tie_pos != NULL))
            if ((gefunden = (tie_pos->time >= t_alt)) == 0)
               tie_pos = tie_pos->next;

         check0(!gefunden,
           "(mt_edit) error 5 in time event queue");

         check(tie_pos->time != t_alt,
           "(mt_edit) es gibt kein event zur Zeit %u",t_alt);

         /*
         ** jetzt ist tie_pos->time == t_alt in [1..11360]
         */
	 move = mt_may_move(st, t_alt);
	 if (move == MT_NONE)
	 {
	   graf_mouse(ARROW, NULL);
           form_alert(1,
#ifdef GERMAN
     "[1][Dieser Tempowechsel darf nicht |verschoben werden! ][ OK ]");
#else
     "[1][|This tempo change must not |be moved!][    OK    ]");
#endif
            return 0;
	 }
         if (t_alt != t_neu && (move & MT_HORIZONTAL) == 0)
         {
            graf_mouse (0,NULL);
            form_alert(1,
#ifdef GERMAN
     "[1][Dieser Tempowechsel darf nur in|der H”he verschoben werden][ OK ]");
#else
     "[1][|This tempo change may be |moved vertically only!][    OK    ]");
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
            if ((tie_pos->prev != NULL && tie_pos->prev->time >= t_neu) ||
                (tie_pos->next != NULL && tie_pos->next->time <= t_neu) ||
                st->from >= t_neu || t_neu >= st->to)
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

         tie_pos->time  = t_neu;
         tie_pos->realt = 0;
         tie_pos->tempo = real_tempo;
      }
   }

   mt_recalc_all(1, 11360);
   graf_mouse(ARROW, NULL);
   return 1;
#else
  return t_edit(t_alt, t_neu, tempo);
#endif /*JUNIOR*/
}


bool mt_switch_map(Aint key)
{
#ifndef JUNIOR
  SUBT_EVENT *oldactive = GLOB xscore.sub_pos;
  SUBT_EVENT *st;
  
  switch (key)
  {
  case KEY_SCAN | AUF:
    if (GLOB xscore.sub_pos != NULL)
      GLOB xscore.sub_pos = GLOB xscore.sub_pos->parent;
    break;
  case KEY_SCAN | AB:
    if (GLOB xscore.sub_pos == NULL)
      GLOB xscore.sub_pos = GLOB xscore.sub_beg;
    else
    {
      if (GLOB xscore.sub_pos->children != NULL)
        GLOB xscore.sub_pos = GLOB xscore.sub_pos->children;
     }
    break;
  case KEY_SCAN | LINKS:
    if (GLOB xscore.sub_pos != NULL)
    {
      if (GLOB xscore.sub_pos->next != NULL)
        GLOB xscore.sub_pos = GLOB xscore.sub_pos->next;
      else
      {
        /* Zum ersten in dieser Reihe */
        if (GLOB xscore.sub_pos->parent == NULL)
          GLOB xscore.sub_pos = GLOB xscore.sub_beg;
        else
          GLOB xscore.sub_pos = GLOB xscore.sub_pos->parent->children;
      }
    }
    break;
  case KEY_SCAN | RECHTS:
    if (GLOB xscore.sub_pos != NULL)
    {
      /* Zum ersten in dieser Reihe */
      if (GLOB xscore.sub_pos->parent == NULL)
        st = GLOB xscore.sub_beg;
      else
        st = GLOB xscore.sub_pos->parent->children;
      /* Suche Vorgaenger */
      while (st != NULL && st->next != NULL && st->next != GLOB xscore.sub_pos)
        st = st->next;
      if (st != NULL)
        GLOB xscore.sub_pos = st;
    }
    break;
  }
  mt_show_name();
  return GLOB xscore.sub_pos != oldactive;
#else
  return FALSE;
#endif /*JUNIOR*/
}

void mt_init(SUBT_EVENT *st)
{
  SUBT_EVENT *next;
  
  while (st != NULL)
  {
    next = st->next;
    mt_free_st(st);
    st = next;
  }
}

#ifndef JUNIOR
#ifndef DEMO
static long mt_traverse_mark(SUBT_EVENT *st, Aint a, Aint e, long *ta, long *sa)
{
  TIME_EVENT *tie;
  long count = 0;

  while (st != NULL)
  {
    /* Fully inside? */
    if (st->from >= a && st->to <= e)
    {
      /* Count this */
      (*sa)++;
      count++;

      /* Count TIME_EVENTs */
      tie = st->tie_beg;
      st->sti_anz = 0;
      while (tie != NULL)
      {
        /* Count this */
        (*ta)++;
        st->sti_anz++;
        tie = tie->next;
      }

      /* Count children */
      if (st->children != NULL)
        st->cld_anz = mt_traverse_mark(st->children, a, e, ta, sa);
      else
        st->cld_anz = 0;
    }
    st = st->next;
  }
  return count;
}

static bool mt_traverse_store(SUBT_EVENT *st, FILE *fp, Aint a, Aint e)
{
  TIME_EVENT ttmp, *tie;
  SUBT_EVENT   stmp;
  
  while (st != NULL)
  {
    /* Fully inside? */
    if (st->from >= a && st->to <= e)
    {
      /* write this */
      stmp = *st;
      stmp.from -= (a - 1);
      stmp.to   -= (a - 1);
      if (fwrite(&stmp, SUB_SIZE, 1, fp) != 1)
        return FALSE;

      /* write TIME_EVENTs */
      tie = st->tie_beg;
      while (tie != NULL)
      {
        ttmp = *tie;
        ttmp.time -= (a - 1);
        if (fwrite(&ttmp, TIE_SIZE, 1, fp) != 1)
          return FALSE;
        tie = tie->next;
      }
      
      /* Write children */
      if (st->children != NULL)
        if (!mt_traverse_store(st->children, fp, a, e))
          return FALSE;
    }
    st = st->next;
  }
  return TRUE;
}
#endif /*DEMO*/

static bool mt_traverse_load(SUBT_EVENT **st_parent, SUBT_EVENT *parent,
                             FILE *fp, long count, Aint offset, Aint endtime)
{
  SUBT_EVENT *st_pre = NULL, *st;
  TIME_EVENT *tie_pre, *tie;
  
  while (count--)
  {
    /* Diesen allozieren, verketten und einlesen */
    st = malloc(sizeof(SUBT_EVENT));
    if (st == NULL)
    {
      nomem();
      return FALSE;
    }
    st->next = st->children = NULL;
    st->tie_beg = NULL;
    st->parent = parent;
    if (fread(st, SUB_SIZE, 1, fp) != 1)
      return FALSE;
    st->from += offset;
    st->to += offset;
    /* Will we forget it afterwards? (Out of "zuladen" range?) */
    if (st->to < endtime)
    {
      if (st_pre != NULL)
      {
        st->next = st_pre->next;
        st_pre->next = st;
      }
      else
      {
        st->next = *st_parent;
        *st_parent = st;
      }
    }
    /* It may not be freed yet */
      
    /* Dessen Tempokurve allozieren, verketten und einlesen */
    tie_pre = NULL;
    while (st->sti_anz--)
    {
      tie = malloc(sizeof(TIME_EVENT));
      if (tie == NULL)
      {
        nomem();
        return FALSE;
      }
      tie->prev = tie->next = NULL;
      if (fread(tie, TIE_SIZE, 1, fp) != 1)
        return FALSE;
      if (st->to < endtime)
      {
        tie->time += offset;
        if (tie_pre != NULL)
          tie_pre->next = tie;
        else
          st->tie_beg = tie;
        tie->prev = tie_pre;
      
        tie_pre = tie;
      }
      else
      {
        free(tie);
        tie = NULL;
      }
    }

    if (st->to < endtime)
    {
      /* Kinder einlesen */
      if (st->cld_anz != 0)
        if (!mt_traverse_load(&st->children, st, fp, st->cld_anz, offset, endtime))
          return FALSE;

      st_pre = st;
    }
    else
    {
      /* Read them and forget them (i.e. skip), therefore endtime = 0 */
      if (st->cld_anz != 0)
        if (!mt_traverse_load(&st->children, st, fp, st->cld_anz, offset, 0))
        {
#ifndef MEMLEAK
          /* THIS IS A MEMORY LEAK! BUT OTHERWISE, BOMBS WILL RESULT... */
          free(st);
#endif
          return FALSE;
        }
      
#ifndef MEMLEAK
    /* THIS IS A MEMORY LEAK! BUT OTHERWISE, BOMBS WILL RESULT... */
    free(st);
#endif
      st = NULL;
    }
  }
  return TRUE;
}
#endif /*JUNIOR*/

#ifndef DEMO
bool mt_store(FILE *fp_out, Aint a, Aint e)
{
#ifndef JUNIOR
  long tie_anz = 0, st_anz = 0;
  CHUNK_HEADER chunk;
  long topcount;
  
  if (GLOB xscore.sub_beg == NULL)
    return TRUE; /* Nichts zu tun, deshalb alles ok */
  topcount = mt_traverse_mark(GLOB xscore.sub_beg, a, e, &tie_anz, &st_anz);
  strncpy(chunk.type, M_SUBTEMPO, sizeof(chunk.type));
  chunk.refnum = topcount;
  chunk.size = tie_anz * TIE_SIZE + st_anz * SUB_SIZE;
  if (chunk.size == 0)
    return TRUE; /* Nichts zu tun, deshalb alles ok */
  if (fwrite(&chunk, sizeof(chunk), 1, fp_out) != 1)
    return FALSE;
  return mt_traverse_store(GLOB xscore.sub_beg, fp_out, a, e);
#else
  return TRUE;
#endif /*JUNIOR*/
}
#endif /*DEMO*/

bool mt_load(FILE *fp_in, long length, long topcount, Aint offset, Aint endtime)
{
#ifndef JUNIOR
  bool retval;

  length = length; /* Just to make the compiler happy */
    
  mt_remove(offset, endtime);
  retval = mt_traverse_load(&GLOB xscore.sub_beg, NULL, fp_in, topcount, offset, endtime);
  mt_check_st(GLOB xscore.sub_beg, NULL, 1, 11360);
  return retval;
#else
  return TRUE;
#endif /*JUNIOR*/
}

#define NSYMS 7
#define MAXHNAME HNAME7

static SUBT_EVENT *mt_hlist[MAX_VIS_CURVES];
static Aint mt_hcount;
static Aint mt_ncount;
static char mt_sym_list[NSYMS];	/* Fuer die NSYMS Texte im Dialog */
static SUBT_EVENT *mt_st_list[NSYMS];

static char mt_symbol(SUBT_EVENT *st)
{
  Aint i, found = -1;

  if (st == (void *)-1)
    return ' ';

  /* Die aktive Tempokurve hervorheben */
  if (st == GLOB xscore.sub_pos)
    return '*';
  
  for (i = 0; found < 0 &&i < mt_hcount; i++)
    if (mt_hlist[i] == st)
      found = i;
  
  if (found < 0 && mt_hcount < MAX_VIS_CURVES)
  {
    /* Not found, add a new entry */
    found = mt_hcount;
    mt_hlist[found] = st;
    mt_hcount++;
  }
  
  /* Return the appropriate char */
  if (found >= 0 && found <= 9)
    return (char)found + '0';
  else if (found >= 10 && found <= 10+26)
    return (char)(found-10) + 'A';
  else
    return '?';
}

static char mt_symbol_index(SUBT_EVENT *st, Aint *index)
{
  char sym;

  sym = mt_symbol(st);
  if (sym == ' ')
  {
    *index = -1;
    return sym;	/* Keine Kurve */
  }
  
  for (*index = 0; *index < mt_ncount; (*index)++)
  {
    if (mt_sym_list[*index] == sym)
      return sym;
  }
  if (*index >= NSYMS)
  {
    *index = -1;
    return sym;	/* Nichts zu tun */
  }
  else
  {
    /* Einfuegen */
    mt_sym_list[*index] = sym;
    mt_st_list[*index] = st;
    mt_ncount++;
    return sym;
  }
}

void mt_hierarchy(Aint time)
{
#ifndef JUNIOR
  Aint icon, depth, index, i;
  SUBT_EVENT *st;
  char sym;
  
  /* Initialisiere die Variablen */
  mt_hlist[0] = NULL;	/* Symbol '0' immer fuer Master reservieren, */
  mt_hcount = 1;	/* auch wenn er aktiv ist */
  mt_ncount = 0;
  /* Reserviere das erste Symbol/den ersten Text fuer den Master */
  mt_symbol_index(NULL, &index);	/* '*' oder '0' */

  for (i = HNAME1; i <= MAXHNAME; i += HNAME2 - HNAME1)
  {
    GLOB hierarchy[i].ob_flags |= HIDETREE;
    GLOB hierarchy[i].ob_flags &= ~EDITABLE;
    GLOB hierarchy[i].ob_state |= DISABLED;
  }

  for (icon = 0; icon < 16; icon++)
  {
    st = mt_get_st(time, icon);
    for (depth = HS1; depth <= HS7; depth++)
    {
      sym = mt_symbol_index(st, &index);
      GLOB hierarchy[depth].ob_spec.free_string[2 * icon] = sym;
      if (index >= 0)
      {
        /* Namen und Symbole in den Dialog kopieren */
        if (st == NULL)
        {
          strcpy(PTEXT(GLOB hierarchy, HNAME1 + index * (HNAME2-HNAME1)),
                 "Master         ");
        }
        else
        {
          strcpy(PTEXT(GLOB hierarchy, HNAME1 + index * (HNAME2-HNAME1)), 
                 st->name);
          GLOB hierarchy[HNAME1 + index * (HNAME2-HNAME1)].ob_flags |= EDITABLE;
        }
        GLOB hierarchy[HNAME1 + index * (HNAME2-HNAME1)].ob_spec.tedinfo->
               te_ptmplt[0] = sym;
        GLOB hierarchy[HNAME1 + index * (HNAME2-HNAME1)].ob_flags &= ~HIDETREE;
        GLOB hierarchy[HNAME1 + index * (HNAME2-HNAME1)].ob_state &= ~DISABLED;
      }
      if (st != NULL)
      {
        if (st != (void *)-1)
          st = st->parent;
      }
      else
        st = (void *)-1;
    }
  }
  formular(GLOB hierarchy);
  /* Zurueckkopieren */
  for (index = HNAME1, i = 0; i < mt_ncount; index += HNAME2 - HNAME1, i++)
  {
    if (mt_st_list[i] != NULL)
      strcpy(mt_st_list[i]->name, PTEXT(GLOB hierarchy, index));
  }
  mt_check_st(GLOB xscore.sub_beg, NULL, 1, 11360);
#endif /*JUNIOR*/
}

void mt_rsc_init(void)
{
  GLOB btimmapg[BNAME].ob_flags |= HIDETREE;
}


void mt_set_name(void)
{
  if (GLOB xscore.sub_pos == NULL)
    strcpy(PTEXT(GLOB btimmapg, BNAME), "Master         ");
  else
  {
    strcpy(PTEXT(GLOB btimmapg, BNAME), "               ");
    strncpy(PTEXT(GLOB btimmapg, BNAME), GLOB xscore.sub_pos->name,
            strlen(GLOB xscore.sub_pos->name));
  }
}


void mt_reenable_nodraw(void)
{
  if (GLOB xscore.contstate.major == 0)
    GLOB btimmapg[BNAME].ob_flags &= ~HIDETREE;
  else
    GLOB btimmapg[BNAME].ob_flags |= HIDETREE;
  mt_check_active();
  mt_set_name();
}

void mt_reenable(void)
{
  GRECT g;

  mt_reenable_nodraw();
  objc_xywh(GLOB btimmapg, BNAME, &g);
  objc_draw(GLOB btimmapg, ROOT, MAX_DEPTH, GRECT(g));
}

void mt_show_name(void)
{
  mt_set_name();
  objc_draw(GLOB btimmapg, BNAME, MAX_DEPTH, GRECT(GLOB desk));
}

bool mt_check_st(SUBT_EVENT *st, SUBT_EVENT *parent, Aint a, Aint e)
{
  TIME_EVENT *tie, *tie_pre;
  Aint last;
  
  my_malloced(st);
  while (st != NULL)
  {
    my_malloced(st->parent);
    check(st->parent != parent, "(mt_check_st) wrong parent (%d)", st->from);
    check3(st->from < a, "(mt_check_st) from out of range (%d not in %d, %d)", st->from, a, e);
    check3(st->to > e, "(mt_check_st) to out of range (%d not in %d, %d)", st->from, a, e);

    last = a;
    tie = st->tie_beg;
    tie_pre = NULL;
    while (tie != NULL)
    {
      my_malloced(tie);
      check3(tie->time <= st->from || tie->time >= st->to,
             "(mt_check_st) tie out of range (%d not in %d, %d)", tie->time, st->from, st->to);
      check3(tie->time <= last, "(mt_check_st) %d <= %d at %d", tie->time, last, st->from);
      check2(tie->prev != tie_pre, "(mt_check_st) prev bad at %d at %d", tie->time, st->from);
      tie->prev = tie_pre;	/* Sicherheitshalber setzen... */
      last = tie->time;
      tie_pre = tie;
      tie = tie->next;
    }
    my_malloced(st->children);
    if (st->children != NULL)
      mt_check_st(st->children, st, st->from, st->to);
    st = st->next;
  }
  return TRUE;
}

