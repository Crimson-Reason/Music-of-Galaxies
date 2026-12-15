/*
 * Routinen zur Bearbeitung von Controllerdaten
 *
 * (c) 1993 Marcel Waldvogel
 */

#include "system.h"

#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <aes.h>
#include <tos.h>	/*##Nur fuer Bconout(2,7) */
#include <vdi.h>

#include "midi.h"
#include "presto.h"
#include "musik.h"
#include "mdz71.h"
#include "update.h"
#include "timemap.h"
#include "global.h"
#include "proto.h"

#define MAXMENU 20	/* Maximale Eintraege im Popup */

/*
  Format:
  Poly Pressure		0xAn	key	velocity
  Controller Change	0xBn	ctrl	value
  Channel Pressure	0xDn	value
  Pitch Bend		0xEn	lsb	msb
*/

#define CD_OPCODE	0x8000	/* Has its own opcode for sending */
#define CD_SINGLEBYTE	0x4000	/* Only valid if CD_OPCODE */
#define CD_REGISTERED	0x4000	/* Is an extended controller # */
/* Controller Numbers */

typedef struct{
  unsigned Aint format;
  Aint index;			/* 0..CONTENTRIES-1 !!! */
  /* const */ char *name;
} CONTNAME;


#ifdef GERMAN
/* const */ CONTNAME cd_centered[] = {
{     1,     1, " Modulation Wheel "},
{0x80e0,   126, " Pitch Bend "},
{0xc0d0,   127, " Aftertouch "},
{     8,     8, " Balance "},
{    10,    10, " Pan "},
{0x4001,   121, " Fine Tuning "},
{0x4002,   122, " Coarse Tuning "},
{     0,     0, NULL}
};

/* const */ CONTNAME cd_absolute[] = {
{     7,     7, " Lautst„rke "},
{     2,     2, " Atemcontroller "},{     4,     4, " Fussontroller "},
{    11,    11, " Expression Controller "},
{0x4000,   120, " Pitch Bend-St„rke "},
{    91,    91, " Effekt-St„rke "},
{    92,    92, " Tremolo-St„rke "},
{    93,    93, " Chorus-St„rke "},
{    94,    94, " Detune-St„rke "},
{    95,    95, " Phaser-St„rke "},
{     5,     5, " Portamento-Zeit "},
{     0,     0, NULL}
};

/* const */ CONTNAME cd_switch[] = {
{    64,    64, " D„mpfen "},
{    65,    65, " Portamento "},
{    66,    66, " Sostenuto "},
{    67,    67, " Weich "},
{    69,    69, " Haltepedal 2 "},
{     0,     0, NULL}
};

/* const */ CONTNAME cd_gp[] = {
{    16,    16, " Frei 1 "},
{    17,    17, " Frei 2 "},
{    18,    18, " Frei 3 "},
{    19,    19, " Frei 4 "},
{    80,    80, " Frei 5 "},
{    81,    81, " Frei 6 "},
{    82,    82, " Frei 7 "},
{    83,    83, " Frei 8 "},
{     0,     0, NULL}
};

/* const */ CONTNAME cd_tempo[] = {
{    -1,    -1, " Alle sichtbaren "},
{    -1,    -1, " Aktive und Vater "},
{    -1,    -1, " Aktive und Master "},
{    -1,    -1, " Nur die aktive "},
{     0,     0, NULL}
};

/* const */ char /* const */ *cd_popup[] = {
  " Tempo ", " Texte ", " Zentriert ", " Absolut ",
  " Schalter ", " Allgemein ", NULL
};

#else /* GERMAN */

/* const */ CONTNAME cd_centered[] = {
{     1,     1, " Modulation Wheel "},
{0x80e0,   126, " Pitch Bend "},
{0xc0d0,   127, " Aftertouch "},
{     8,     8, " Balance "},
{    10,    10, " Pan "},
{0x4001,   121, " Fine Tuning "},
{0x4002,   122, " Coarse Tuning "},
{     0,     0, NULL}
};

/* const */ CONTNAME cd_absolute[] = {
{     7,     7, " Main Volume "},
{     2,     2, " Breath Controller "},{     4,     4, " Foot Controller "},
{    11,    11, " Expression Controller "},
{0x4000,   120, " Pitch Bend Senistivity "},
{    91,    91, " External Effects Depth "},
{    92,    92, " Tremolo Depth "},
{    93,    93, " Chorus Depth "},
{    94,    94, " Detune Depth "},
{    95,    95, " Phaser Depth "},
{     5,     5, " Portamento Time "},
{     0,     0, NULL}
};

/* const */ CONTNAME cd_switch[] = {
{    64,    64, " Damper Pedal "},
{    65,    65, " Portamento "},
{    66,    66, " Sostenuto "},
{    67,    67, " Soft Pedal "},
{    69,    69, " Hold 2 "},
{     0,     0, NULL}
};

/* const */ CONTNAME cd_gp[] = {
{    16,    16, " General Purpose 1 "},
{    17,    17, " General Purpose 2 "},
{    18,    18, " General Purpose 3 "},
{    19,    19, " General Purpose 4 "},
{    80,    80, " General Purpose 5 "},
{    81,    81, " General Purpose 6 "},
{    82,    82, " General Purpose 7 "},
{    83,    83, " General Purpose 8 "},
{     0,     0, NULL}
};

/* const */ CONTNAME cd_tempo[] = {
{    -1,    -1, " All visible "},
{    -1,    -1, " Active and mother "},
{    -1,    -1, " Active and master "},
{    -1,    -1, " Active only "},
{     0,     0, NULL}
};

/* const */ char /* const */ *cd_popup[] = {
  " Tempo ", " Comments ", " Centered ", " Absolute ",
  " Switches ", " General ", NULL
};

#endif /* GERMAN */

/* const */ CONTNAME *cd_menu[] = {
#ifdef JUNIOR
	NULL,
#else
	cd_tempo,
#endif
		NULL, cd_centered, cd_absolute, cd_switch, cd_gp};
/* const */ Aint cd_scale[] = {GLOG, GNONE, GCENT, GABS, GBIN, GABS};


void cd_on(void)
{
  /* Ist der gewaehlte Ton bereits aktiv? */
  if (!GLOB score.enabled[GLOB score.sound - 1])
  {
    /* Nein, suche den ersten aktiven */
    GLOB score.sound = 1;
    while (GLOB score.sound < 17 && GLOB !score.enabled[GLOB score.sound - 1])
      GLOB score.sound++;
    if (GLOB score.sound == 17)
    {
      /* Erstes Icon ist aktiv */
      GLOB score.sound = 1;
      GLOB score.enabled[0] = TRUE;
      objc_change(GLOB graphinp, BICN1, 0, GRECT(GLOB desk), CHECKED, TRUE);
    }
  }
  objc_change(GLOB graphinp, BICN1 + GLOB score.sound - 1, 0, GRECT(GLOB desk),
  	      GLOB graphinp[BICN1 + GLOB score.sound - 1].ob_state | SELECTED, TRUE);
}

void cd_off(void)
{
  objc_change(GLOB graphinp, BICN1 + GLOB score.sound - 1, 0, GRECT(GLOB desk),
  	      GLOB graphinp[BICN1 + GLOB score.sound - 1].ob_state & ~SELECTED, TRUE);
}

void cd_popup_init(void)
{
  GLOB graphinp[GLOG].ob_flags   &=~HIDETREE;
  GLOB graphinp[GABS].ob_flags   |= HIDETREE;
  GLOB graphinp[GBIN].ob_flags   |= HIDETREE;
  GLOB graphinp[GNONE].ob_flags  |= HIDETREE;
  GLOB graphinp[GCENT].ob_flags  |= HIDETREE;
#ifdef JUNIOR
  GLOB graphinp[GMINOR].ob_flags  |= HIDETREE;
#endif
}

bool cd_popup_major(bool draw_scale)
{
  Aint which, scale, i;
  GRECT g;
  
  which = popup(GLOB graphinp, GMAJOR, cd_popup, GLOB xscore.contstate.major);
  if (which >= 0 && which != GLOB xscore.contstate.major)
  {
    GLOB xscore.contstate.minor_arr[GLOB xscore.contstate.major] = GLOB xscore.contstate.minor;
    GLOB xscore.contstate.major = which;
    GLOB xscore.contstate.minor = GLOB xscore.contstate.minor_arr[which];
    
    GLOB graphinp[GMAJOR].ob_spec.free_string = cd_popup[which];
    objc_draw(GLOB graphinp, GMAJOR, MAX_DEPTH, GRECT(GLOB desk));
    /* Draw GMINOR */
    if (cd_menu[which] != NULL)
    {
      GLOB graphinp[GMINOR].ob_flags &= ~HIDETREE;
      GLOB graphinp[GMINOR].ob_spec.free_string =
        GLOB cd_menu[which][GLOB xscore.contstate.minor].name;
      objc_draw(GLOB graphinp, GMINOR, MAX_DEPTH, GRECT(GLOB desk));
    }
    else
    {
      GLOB graphinp[GMINOR].ob_flags |= HIDETREE;
      objc_xywh(GLOB graphinp, GMINOR, &g);
      g.g_x--;
      g.g_y--;
      g.g_w += 4;
      g.g_h += 4;
      objc_draw(GLOB graphinp, ROOT, MAX_DEPTH, GRECT(g));
    }
    scale = GLOB cd_scale[which];
    for (i = 0; i < sizeof(cd_scale) / sizeof(cd_scale[0]); i++)
    {
      if (cd_scale[i] == scale)
        GLOB graphinp[cd_scale[i]].ob_flags &= ~HIDETREE;
      else
        GLOB graphinp[cd_scale[i]].ob_flags |= HIDETREE;
    }
    if (draw_scale)
      objc_draw(GLOB graphinp, scale, MAX_DEPTH, GRECT(GLOB desk));
    return TRUE;
  }
  return FALSE;
}

bool cd_popup_minor(void)
{
  Aint which, i;
  char *str[MAXMENU + 1];
  CONTNAME *cn;

  /* Einfach mal so zur Sicherheit... */
  mt_check_active();
  
  cn = GLOB cd_menu[GLOB xscore.contstate.major];
  
  /* Copy the menu items */
  i = 0;
  while ((str[i] = cn[i].name) != NULL)
    i++;
  
  which = popup(GLOB graphinp, GMINOR, str, GLOB xscore.contstate.minor);
  if (which >= 0 && which != GLOB xscore.contstate.minor)
  {
    GLOB xscore.contstate.minor = which;
    GLOB graphinp[GMINOR].ob_spec.free_string = str[which];
    objc_draw(GLOB graphinp, GMINOR, MAX_DEPTH, GRECT(GLOB desk));
    return TRUE;
  }
  return FALSE;
}

static long cd_count(Aint index)
{
  long count = 0;
  CONT_EVENT *coe;
  
  coe = GLOB xscore.coe_beg[index];
  while (coe != NULL)
  {
    count++;
    coe = coe->next;
  }
  return count;
}

static long cd_count_within(Aint index, Aint a, Aint e)
{
  long count = 0;
  CONT_EVENT *coe;
  
  coe = GLOB xscore.coe_beg[index];
  while (coe != NULL)
  {
    if (a <= coe->time && coe->time < e)
      count++;
    coe = coe->next;
  }
  return count;
}

static unsigned Aint cd_index2format(Aint index)
{
  Aint major;
  CONTNAME *cn;
  
  for (major = 0; major < sizeof(cd_menu)/sizeof(cd_menu[0]); major++)
  {
    cn = cd_menu[major];
    if (cn != NULL)
    {
      while (cn->name != NULL)
      {
        if (cn->index == index)
          return cn->format;
        cn++;
      }
    }
  }
  return -1;
}

static Aint cd_format2index(Aint format)
{
  Aint major;
  CONTNAME *cn;
  
  for (major = 0; major < sizeof(cd_menu)/sizeof(cd_menu[0]); major++)
  {
    cn = cd_menu[major];
    if (cn != NULL)
    {
      while (cn->name != NULL)
      {
        if (cn->format == format)
          return cn->index;
        cn++;
      }
    }
  }
  return -1;
}

void cd_init(void)
{
  Aint i;
  CONT_EVENT *coe, *coe_pre;
  
  for (i = 0; i < CONTENTRIES; i++)
  {
    coe = GLOB xscore.coe_beg[i];
    while (coe != NULL)
    {
      coe_pre = coe;
      coe = coe->next;
      free(coe_pre);
    }
    GLOB xscore.coe_beg[i] = NULL;
  }
}

#ifndef DEMO
bool cd_store(FILE *fp_out, Aint a, Aint e)
{
  Aint i, offset;
  long count;
  CHUNK_HEADER chunk;
  CONT_EVENT *coe, coe_write;
  
  if (a == 0)
  {
    offset = 0;
    e = 11360;
  }
  else
    offset = a - 1;
  for (i = 0; i < CONTENTRIES; i++)
  {
    count = cd_count_within(i, a, e);
    if (count > 0)
    {
      /* Save this one */
      strncpy(chunk.type, M_CONTROLLER, sizeof(chunk.type));
      chunk.refnum = cd_index2format(i);
      chunk.size = count * COE_SIZE;
      if (fwrite(&chunk, sizeof(chunk), 1, fp_out) != 1)
        return FALSE;
      
      coe = GLOB xscore.coe_beg[i];
      while (coe != NULL)
      {
        if (a <= coe->time && coe->time < e)
        {
          coe_write = *coe;
          coe_write.time -= offset;
          if (fwrite(&coe_write, COE_SIZE, 1, fp_out) != 1)
            return FALSE;
        }
        coe = coe->next;
      }
    }
  }
  return TRUE;
}
#endif

void cd_erase(Aint index, Aint a, Aint e)
{
  CONT_EVENT *coa, *coa_pre, *coe /*, *coe_pre */;
  
  coa_pre = NULL;
  coa = GLOB xscore.coe_beg[index];
  /* Suche Anfang */
  while (coa != NULL && coa->time < a)
  {
    coa_pre = coa;
    coa = coa->next;
  }
  /* Gar nichts im gewuenschten Bereich? */
  if (coa == NULL)
    return;
    
  coe = coa;
/*  coe_pre = coa_pre; */
  /* Suche Ende */
  while (coe != NULL && coe->time < e)
  {
/*    coe_pre = coe; */
    coe = coe->next;
  }
  /* Leere Menge dazwischen? */
  if (coa == coe)
    return;
  
  /* Verketten */
  if (coa_pre != NULL)
    coa_pre->next = coe;
  else
    GLOB xscore.coe_beg[index] = coe;
  if (coe != NULL)
    coe->prev = coa_pre;
  
  /* Alle dazwischen loeschen */
  while (coa != coe)
  {
    coa_pre = coa;
    coa = coa->next;
    free(coa_pre);
  }
}

bool cd_load(FILE *fp_in, long count, long refnum, Aint offset, Aint endtime)
{
  CONT_EVENT *coe, *coe_pre, *coe_neu;
  Aint index;

  /* Unknown type? Get index */
  if ((refnum & 0xffff0000L) != 0)
    return FALSE;
  index = cd_format2index((Aint)refnum);
  if (index < 0)
    return FALSE;

  /* Get to # of entries to read */
  count /= COE_SIZE;

  /* Alle unnoetigen Eintraege loeschen */
  cd_erase(index, offset + 1, endtime);

  coe_pre = NULL;
  coe = GLOB xscore.coe_beg[index];
  while (coe != NULL && coe->time <= offset) /* First at offset+1 */
  {
    coe_pre = coe;
    coe = coe->next;
  }

  /* Read events */
  while (count--)
  {
    coe_neu = malloc(sizeof(CONT_EVENT));
    if (coe_neu == NULL)
    {
      nomem();
      return FALSE;
    }
    if (fread(coe_neu, COE_SIZE, 1, fp_in) != 1)
      return FALSE;
    coe_neu->time += offset;
    /* Shall it be inserted? */
    if (coe_neu->time < endtime)
    {
      coe_neu->prev = coe_pre;
      coe_neu->next = coe;
      if (coe_pre != NULL)
        coe_pre->next = coe_neu;
      else
        GLOB xscore.coe_beg[index] = coe_neu;
      if (coe != NULL)
        coe->prev = coe_neu;
      coe_pre = coe_neu;
    }
    else
      free(coe_neu);
  }
  return TRUE;
}

static Aint cd_x(Aint bild, Aint x)
{
  if (bild == BTIMMAPK)
    return x + TIMEMAPK_X;
  else
    return x + T_XMIN;
}

static Aint cd_y(Aint bild, Aint y)
{
  if (bild == BTIMMAPG)
    return T_YMAX - umuldiv(y, T_YMAX - T_YMIN, 16384) - 1;
  else
    return 399 - umuldiv(y, 46, 16384) - TIMEMAPK_Y;
}

Aint cd_uny(Aint y)
{
  /* Umgekehrtes von cd_y, nur mit BTIMMAPG */
  return umuldiv(T_YMAX - y - 1, 16384, T_YMAX - T_YMIN);
}


void cd_update(Aint bild, Aint major, Aint minor, Aint time)
{
  CONT_EVENT *coe, *coepre;
  Aint x, y, oldx, oldy;
  Aint y0;
  
  coepre = NULL;
  coe = GLOB xscore.coe_beg[cd_menu[major][minor].index];
  y0 = cd_y(bild, 0);
  /* Suche ersten vor der ersten Einsatzzeit */
  while (coe != NULL && coe->time < time)
  {
    if (coe->sound == GLOB score.sound)
    {
      coepre = coe;
      /* Versetze dieses an den virtuellen Anfang */
      x = cd_x(bild, 0);
      y = cd_y(bild, coe->value);
    }
    coe = coe->next;
  }
  while (coe != NULL && coe->time < time + 568)
  {
    if (coe->sound == GLOB score.sound)
    {
      oldx = x;
      oldy = y;
      x = cd_x(bild, coe->time - time + 1);
      y = cd_y(bild, coe->value);
      /* Zeichne noch die Linie des letzten */
      if (coepre != NULL)
      {
        /* Senkrechter Strich am Ende */
        if (oldy < y)
          pline(x, oldy, x, y0);
        else
          pline(x, y, x, y0);
        pline(oldx, oldy, x, oldy);
      }
      big_pixel(x, y);
      coepre = coe;
    }
    coe = coe->next;
  }
  if (coepre != NULL)
  {
    /* Noch den letzten Balken zeichnen */
    pline(x, y, cd_x(bild, 568), y);
  }
}


static void cd_free(CONT_EVENT *coe, CONT_EVENT **root)
{
  if (coe->prev == NULL)
    *root = coe->next;
  else
    coe->prev->next = coe->next;
  if (coe->next != NULL)
    coe->next->prev = coe->prev;
  free(coe);
}

bool cd_click(Aint x, Aint y, Aint but)
{
  Aint time, cdy;
  bool changed = FALSE, found = FALSE;
  CONT_EVENT **root, *coe, *coe_pre, *coe_neu;
  
  time = x - T_XMIN - 1 + scale_time();
  root = &(GLOB xscore.coe_beg[cd_menu[
          GLOB xscore.contstate.major][GLOB xscore.contstate.minor].index]);
  coe = *root;

  if (but & 0x02)
  {
    /* Loeschen */
    while (coe != NULL && coe->time < time)
      coe = coe->next;
    while (coe != NULL && coe->time == time)
    {
      if (GLOB score.enabled[GLOB score.sound - 1]
       && cd_y(BTIMMAPG, coe->value) == y)
      {
        /* Aushaengen und zum naechsten weiter */
        coe_pre = coe;
        coe = coe->next;
        cd_free(coe_pre, root);
        changed = TRUE;
      }
      else
        coe = coe->next;
    }
    if (!changed)
    {
      coe = *root;
      /* Einen etwas groesseren Raum abtasten */
      while (coe != NULL && coe->time < time - 1)
        coe = coe->next;
      while (coe != NULL && coe->time <= time + 1)
      {
        cdy = cd_y(BTIMMAPG, coe->value);
        if (GLOB score.enabled[GLOB score.sound - 1] && y - 1 <= cdy && cdy <= y + 1)
        {
          /* Aushaengen und zum naechsten weiter */
          coe_pre = coe;
          coe = coe->next;
          cd_free(coe_pre, root);
          changed = TRUE;
        }
        else
          coe = coe->next;
      }
    }
  }
  else
  {
    /* Einfuegen */
    coe_pre = NULL;
    while (coe != NULL && coe->time < time)
    {
      coe_pre = coe;
      coe = coe->next;
    }
    while (coe != NULL && coe->time == time)
    {
      if (GLOB score.sound == coe->sound)
      {
        found = TRUE;
        break;
      }
      coe = coe->next;
    }
    if (found)
    {
      /* Den bestehenden in der Hoehe aendern */
      if (coe->value != cd_uny(y))
      {
        coe->value = cd_uny(y);
        changed = TRUE;
      }
    }
    else
    {
      coe_neu = malloc(sizeof(CONT_EVENT));
      if (coe_neu == NULL)
      {
        nomem();
        return FALSE;
      }
      /* Initialisieren */
      coe_neu->time  = time;
      coe_neu->sound = GLOB score.sound;
      coe_neu->value = cd_uny(y);
      /* Einhaengen */
      coe_neu->prev  = coe_pre;
      if (coe_pre != NULL)
      {
        coe_neu->next = coe_pre->next;
        coe_pre->next = coe_neu;
      }
      else
      {
        coe_neu->next = *root;
        *root = coe_neu;
      }
      if (coe_neu->next != NULL)
        coe_neu->next->prev = coe_neu;

      changed = TRUE;
    }
  }
  return changed;
}

static bool cd_fill(MC_EVENT *mc, CONT_EVENT *coe, PERF_EVENT *pee,
		    Aint t_offset, unsigned Aint cdesc)
{
  unsigned char *dat = mc->dat;
  Aint chan, sound, value;
  
  /*
  ** Soll die Note \"uberhaupt gespielt werden?
  */
  value = coe->value;
  sound = coe->sound - 1;
  chan = pee->chan[sound];
  if (!GLOB score.enabled[sound] || chan == 0)
    return FALSE;

  chan--;	/* Now it can be ORed */
  mc->time = mt_stom_time(coe->time + t_offset, TRUE, coe->sound - 1);
  if (cdesc & CD_OPCODE)
  {
    /* Own opcode */
    *dat++ = (unsigned char)((cdesc & 0xf0) | chan);
    if (!(cdesc & CD_SINGLEBYTE))
      *dat++ = (unsigned char)(value & 0x7f);	/* LSB */
    *dat++ = (unsigned char)(value >> 7) & 0x7f; /* The '& 0x7f' is unnecessary... */
  }
  else if (cdesc & CD_REGISTERED)
  {
    /* Registered parameter number */
    *dat++ = (unsigned char)(CNTRCHNG | chan);
    *dat++ = REGMSB;
    *dat++ = 0x00;
    /* Running status */
    *dat++ = REGLSB;
    *dat++ = (unsigned char)(cdesc & 0x7f);
    /* Running status */
    *dat++ = DATAENTRY;
    *dat++ = (unsigned char)(value >> 7) & 0x7f; /* The '& 0x7f' is unnecessary... */
    /* Running status */
    *dat++ = DATAENTRY + 32;			/* LSB contr. # */
    *dat++ = (unsigned char)(value & 0x7f);
    /* Ohne Running Status 12 Bytes, jetzt nur 9 Bytes */
  }
  else
  {
    /* "Normal" controller */
    *dat++ = (unsigned char)(CNTRCHNG | chan);
    *dat++ = (unsigned char)(cdesc & 0x7f); /* The '& 0x7f' is unnecessary... */
    *dat++ = (unsigned char)(value >> 7) & 0x7f; /* The '& 0x7f' is unnecessary... */
    if (cdesc < 32)
    {
      /* "Normal" controller with MSB/LSB pair */
      /* Running status */
      *dat++ = (unsigned char)((cdesc & 0x7f) + 32);	/* LSB contr. # */
      *dat++ = (unsigned char)(value & 0x7f);
    }
  }
  
  mc->anz = dat - mc->dat;
  check(mc->anz > sizeof(mc->dat), "(cd_fill) anz too big (%d)", mc->anz);
  return TRUE;
}

bool cd_stom_contdata(Aint a, Aint e, Aint t_offset)
{
  Aint cdesc;
  CONT_EVENT *coe, *coe_pre;
  MC_EVENT mc_stat, *mc_pre, *mc, *mc_neu;
  PERF_EVENT *pee;
  CONTNAME **major, *minor;
  bool queued;

  /* First, clear out all the stuff still in the queue */
  mc = GLOB midi.mc_beg;
  while (mc != NULL)
  {
    mc_pre = mc;
    mc = mc->next;
    free(mc);
  }
  GLOB midi.mc_beg = GLOB midi.mc_pos = NULL;
  
  /* Walk through all menus (major and minor) and collect the nonempty coes */
  for (major = cd_menu; major < &cd_menu[sizeof(cd_menu)/sizeof(cd_menu[0])]; major++)
  {
    for (minor = *major; minor != NULL && minor->name != NULL; minor++)
    {
      if (minor->index >= 0 && GLOB xscore.coe_beg[minor->index] != NULL)
      {
        /* Valid and used entry */
        cdesc = minor->format;
        coe = GLOB xscore.coe_beg[minor->index];

        /* Now, generate the needed code for all of them */
        /* First, skip everything unneeded */
        coe_pre = NULL;
        /* Suche den letzten vor a */
        while (coe != NULL && coe->time < a)
        {
          coe_pre = coe;
          coe = coe->next;
        }
        /* Hat es einen direkt an a? dann nimm diesen */
        if (coe != NULL && coe->time == a)
          coe_pre = coe;
        /* Keinen vor a? nimm ersten */
        if (coe_pre == NULL)
          coe_pre = coe;	/* coe zeigt noch auf ersten */
        coe = coe_pre;

        /* Generate the necessary midi stuff */
        mc_pre = NULL;
        pee = GLOB score.pee_beg;
        while (coe != NULL && coe->time < e)
        {
          /*
          ** Zugehoerige Performance suchen
          */
          while (pee->next != NULL && pee->next->time < (coe->time + t_offset))
            pee = pee->next;

          /* Try to put in the parameters (mc_stat is not dynamic (speed)) */
          if (cd_fill(&mc_stat, coe, pee, t_offset, cdesc))
          {
            /* Ok, allocate it */
            mc_neu = malloc(sizeof(MC_EVENT));
            if (mc_neu == NULL)
            {
              nomem();
              return FALSE;
            }

            /* Copy it */
            *mc_neu = mc_stat;

            /* and enqueue it */
            queued = FALSE;
            if (mc_pre == NULL)
            {
              /* first try for this mc */
              if (GLOB midi.mc_beg == NULL)
              {
                /* first for the queue, that's easy */
                GLOB midi.mc_beg = mc_pre = mc_neu;
                mc_neu->prev = mc_neu->next = NULL;
                queued = TRUE;
              }
              else
              {
                /* add it in first place? */
                mc_pre = GLOB midi.mc_beg;
                if (mc_neu->time <= mc_pre->time)
                {
                  /* *BEFORE* noe_pre! */
                  mc_neu->prev = NULL;
                  mc_neu->next = mc_pre;
                  mc_pre->prev = mc_neu;
                  GLOB midi.mc_beg = mc_neu;
                  queued = TRUE;
                } /* first in queue */
              }
            }
            if (!queued)
            {
              /* mc_pre is now always valid and mc_pre->time <= mc_neu->time */
              mc = mc_pre;	/* For it will not run into NULL */
              /* Let mc_pre point to the last event before the new one */
              while (mc != NULL && mc->time < mc_neu->time)
              {
                mc_pre = mc;
                mc = mc->next;
              }
              /* Insert the new event */
              mc_neu->prev = mc_pre;
              mc_neu->next = mc_pre->next;
              mc_pre->next = mc_neu;
              if (mc_neu->next != NULL)
                mc_neu->next->prev = mc_neu;
            }
          } /* filled */
          coe = coe->next;
        } /* generate */
      } /* valid */
    } /* minor */
  } /* major */

  return TRUE;
}

void cd_delete(Aint a, Aint e, Aint index, bool adjust)
{
  CONT_EVENT *coe_pos, *coe_pre, *coe_next;

  coe_pos = GLOB xscore.coe_beg[index];
  while (coe_pos != NULL && coe_pos->time < a)
    coe_pos = coe_pos->next;

  if (coe_pos != NULL)
  {
    coe_pre = coe_pos->prev;

    /*
    ** L\"oschen (alle Controllerdaten!)
    */
    while (coe_pos != NULL && coe_pos->time < e)
    {
      coe_next = coe_pos->next;
      free(coe_pos);
      coe_pos = coe_next;
    }

    /*
    ** Wieder zusammenh\"angen
    */
    if (coe_pre != NULL)
      coe_pre->next = coe_pos;
    else
      GLOB xscore.coe_beg[index] = coe_pos;
    if (coe_pos != NULL)
      coe_pos->prev = coe_pre;

    if (adjust)
    {
      /*
      ** Zeiten aller nachfolgenden Controllerdaten korrigieren
      */
      while (coe_pos != NULL)
      {
        coe_pos->time -= (e - a);
        coe_pos = coe_pos->next;
      }
    }
  }
}

void cd_delete_mami(Aint a, Aint e, Aint major, Aint minor, bool adjust)
{
  cd_delete(a, e, cd_menu[major][minor].index, adjust);
}

