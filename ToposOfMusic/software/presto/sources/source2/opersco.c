/*
 * opersco.c: Die lokale Score
 *
 * $Log: opersco.c,v $
 * Revision 14.11  92/06/09  03:22:29  marcel
 * First revision with RCS IDs
 *
 */

#ifndef  NORCSID
static char rcsid[] = "$Header: /home/marcel/Atari/Presto/RCS/opersco.c,v 14.11 92/06/09 03:22:29 marcel Exp $";
#endif

#include "system.h"

#include "musik.h"

#include "portab.h"
#include <tos.h>
#include <aes.h>
#include <vdi.h>
#include <linea.h>
#include <stdlib.h>
#include "ftools.h"
#include <string.h>
#include <math.h>
#include "global.h"
#include "proto.h"

#include "presto.h"
#include "update.h"
#include "timemap.h"
#include "mdz71.h"


const static MFDB scrnform = {NULL};
static MFDB pixform = {NULL /* will change! */,
                       16, 16, 1, 1, 1, 0, 0, 0};

const char o_snd2inst[] =
  {0, OINS1, OINS2, OINS3, OINS4, OINS5, OINS6, OINS7, OINS8,
   OINS9, OINS10, OINS11, OINS12, OINS13, OINS14, OINS15, OINS16};
const char k_snd2inst[] =
  {0, KSTR1, KSTR2, KSTR3, KSTR4, KSTR5, KSTR6, KSTR7, KSTR8,
   KSTR9, KSTR10, KSTR11, KSTR12, KSTR13, KSTR14, KSTR15, KSTR16};


void o_redraw(void)
{
  if (GLOB km_state != 0)
  {
    objc_draw(GLOB notes, NAREA, MAX_DEPTH, GRECT(GLOB desk));
    km_show();
  }
}


Aint o_inst2snd(Aint instrum)
{
  switch(instrum)
  {
  case OINS1:  return 1;
  case OINS2:  return 2;
  case OINS3:  return 3;
  case OINS4:  return 4;
  case OINS5:  return 5;
  case OINS6:  return 6;
  case OINS7:  return 7;
  case OINS8:  return 8;
  case OINS9:  return 9;
  case OINS10: return 10;
  case OINS11: return 11;
  case OINS12: return 12;
  case OINS13: return 13;
  case OINS14: return 14;
  case OINS15: return 15;
  case OINS16: return 16;
  default:     return 0;
  }
}


Aint k_inst2snd(Aint instrum)
{
  switch(instrum)
  {
  case KSTR1:  return 1;
  case KSTR2:  return 2;
  case KSTR3:  return 3;
  case KSTR4:  return 4;
  case KSTR5:  return 5;
  case KSTR6:  return 6;
  case KSTR7:  return 7;
  case KSTR8:  return 8;
  case KSTR9:  return 9;
  case KSTR10: return 10;
  case KSTR11: return 11;
  case KSTR12: return 12;
  case KSTR13: return 13;
  case KSTR14: return 14;
  case KSTR15: return 15;
  case KSTR16: return 16;
  default:     return 0;
  }
}


Aint b_inst2snd(Aint instrum)
{
  switch(instrum)
  {
  case BICN1:  return 1;
  case BICN2:  return 2;
  case BICN3:  return 3;
  case BICN4:  return 4;
  case BICN5:  return 5;
  case BICN6:  return 6;
  case BICN7:  return 7;
  case BICN8:  return 8;
  case BICN9:  return 9;
  case BICN10: return 10;
  case BICN11: return 11;
  case BICN12: return 12;
  case BICN13: return 13;
  case BICN14: return 14;
  case BICN15: return 15;
  case BICN16: return 16;
  default:     check(TRUE, "(b_inst2snd) invalid instrument %d", instrum);
  }
}


Aint o_achse2obj(Aint achse)
{
  switch (achse)
  {
  case EINSATZZEIT: return OIEZ;
  case TONHOEHE:    return OITH;
  case LAUTSTAERKE: return OILS;
  case DAUER:       return OIDA;
  default:      check(TRUE, "(o_achse2obj) achse falsch: %d", achse);
  }
}


void init_pixel()
{
  Aint obj, i;

  i = 0;
  for (obj = OICN1; obj <= OICN8; obj += (OICN2 - OICN1))
    GLOB icon[i++] = GLOB opscore[obj].ob_spec.bitblk->bi_pdata;
  for (obj = OICN9; obj <= OICN16; obj += (OICN10 - OICN9))
    GLOB icon[i++] = GLOB opscore[obj].ob_spec.bitblk->bi_pdata;

  GLOB achsenx = EINSATZZEIT;
  GLOB achseny = TONHOEHE;
  GLOB grachse = TONHOEHE;
  GLOB faerben = FALSE;
  GLOB inverse = 0;
  GLOB reverse = 0;
}


void p_line(Aint x)
{
  vswr_mode(GLOB vdi_hand, MD_XOR);
  pline(FORM_X + x, 399 - SCORE_Y - 71, FORM_X + x, 399 - SCORE_Y - 1);
  vswr_mode(GLOB vdi_hand, MD_REPLACE);
}


void o_xcross(Aint x)
{
  Aint xy[4];

  xy[0] = xy[2] = x;
  xy[1] = O_YMIN + 1;
  xy[3] = O_YMAX - 1;
  v_pline(GLOB vdi_hand, 2, xy);
}


void o_ycross(Aint y)
{
  Aint xy[4];

  xy[1] = xy[3] = y;
  xy[0] = O_XMIN + 1;
  xy[2] = O_XMAX - 1;
  v_pline(GLOB vdi_hand, 2, xy);
}


void o_cross(Aint x, Aint y)
{
  vswr_mode(GLOB vdi_hand, MD_XOR);
  o_xcross(x);
  o_ycross(y);
  vswr_mode(GLOB vdi_hand, MD_REPLACE);
}


void o_move_cross(Aint x, Aint y, Aint *oldx, Aint *oldy)
{
  vswr_mode(GLOB vdi_hand, MD_XOR);
  if (x != *oldx)
  {
    o_xcross(x);
    if (*oldx >= 0) /* Alte Position nur loeschen, wenn dort etwas ist */
      o_xcross(*oldx);
    *oldx = x;
    show_time(OPEX, (x - O_XMIN + 1) / 5);
  }
  if (y != *oldy)
  {
    o_ycross(y);
    if (*oldy >= 0)
      o_ycross(*oldy);
    *oldy = y;
    show_time(OPEH, 72 - (y - O_YMIN + 1) / 5);
  }
  vswr_mode(GLOB vdi_hand, MD_REPLACE);
}


void o_delete()
{
  Aint x, y, w, h;

  x = O_XMIN + 1;
  y = O_YMIN + 1;
  w = O_XMAX - O_XMIN - 1;
  h = O_YMAX - O_YMIN - 1;
  cls(x, y, w, h);
}


void o_pixel(Aint x, Aint y, Aint sound, Aint farbe)
{
  Aint xy[8];

  if (farbe && !GLOB score.enabled[sound - 1])
    return; /* Nur zeichnen, falls vorhanden */
  if (farbe == 3)
  {
    x = 5 * x + O_XMIN - 1;
    y = O_YMAX - 5 * y + 1;
  }
  xy[0] = xy[4] = x - 2;
  xy[1] = xy[5] = y - 2;
  xy[2] = xy[6] = x + 2;
  xy[3] = xy[7] = y + 2; /* w = h = 5 */
  if (farbe == 0)
    vro_cpyfm(GLOB vdi_hand, ALL_WHITE, xy, &scrnform, &scrnform);
  else /* Farbe == 1 oder 3 */
    if (GLOB score.enabled[sound - 1])
    {
      xy[0] = 6;
      xy[1] = 5;
      xy[2] = 10;
      xy[3] = 9;
      pixform.fd_addr = GLOB icon[sound - 1];
      vro_cpyfm(GLOB vdi_hand, S_OR_D, xy, &pixform, &scrnform);
    }
}


void o_search()
{
  Aint i, found;

  if (!GLOB score.enabled[GLOB score.sound - 1])
  {
    found = FALSE;
    for (i = 0; i < 16; i++)
      if (GLOB score.enabled[i])
        found = TRUE;
    if (!found)
    {
      GLOB score.enabled[0] = TRUE;
      GLOB score.sound = 1;
    }
  }
}


Aint o_select(Aint mode)
/* 0: Keyboard input, 1: Operating GLOB score, 2: No screen update */
{
  Aint i, instrum, ins1, found, retval = TRUE;
  OBJECT *tree;

  if (mode)
  {
    tree = GLOB opscore;
    ins1 = OINS1;
    instrum = o_snd2inst[GLOB score.sound];
  }
  else
  {
    tree = GLOB keybinp;
    ins1 = KSTR1;
    instrum = k_snd2inst[GLOB score.sound];
  }
  if (GLOB score.enabled[GLOB score.sound - 1])
  {
    tree[instrum].ob_state = CHECKED;
    objc_draw(tree, instrum, 1, GRECT(GLOB desk));
    objc_change(tree, instrum, 0, GRECT(GLOB desk), CHECKED | SELECTED, 1);
    /* objc_change() allein bringt nicht den gew\"unschten Erfolg */
  }
  else
  {
    found = 0;
    for (i = 1; i <= 16 && !found; i++)
      if (GLOB score.enabled[i - 1])
        found = i;
    if (found == 0)
    {
      tree[ins1].ob_state = CHECKED;
      objc_draw(tree, ins1, 1, GRECT(GLOB desk));
      objc_change(tree, ins1, 0, GRECT(GLOB desk), CHECKED | SELECTED, 1);
      /* objc_change() allein bringt nicht den gew\"unschten Erfolg */
      GLOB score.sound = 1;
      retval = FALSE;
    }
    else
    {
      if (mode)
        instrum = o_snd2inst[found];
      else
        instrum = k_snd2inst[found];
      objc_change(tree, instrum, 0, GRECT(GLOB desk), CHECKED | SELECTED, 1);
      GLOB score.sound = found;
    }
    GLOB score.enabled[GLOB score.sound - 1] = TRUE;
  }
  return retval;
}


void perf_update(Aint mode)
/* mode = 2 heisst Oper.Score, aber nur INSBOX redrawen */
/* mode = 1 heisst Oper.Score */
/* mode = 0 heisst Keyb. Input */
{
  Aint i, index = 0;

  if (mode)
  {
    for (i = OINS1; i <= OINS8; i += (OINS2 - OINS1), index++)
    {
      GLOB opscore[i].ob_state = GLOB score.enabled[index] ? CHECKED : NORMAL;
      PTEXT(GLOB opscore, i) = GLOB e_perform.name[index];
#ifdef JUNIOR
      GLOB opscore[i + ODR1 - OINS1].ob_flags |= HIDETREE;
#else
      if (dm_dm(GLOB e_perform.chan[index], GLOB e_perform.prog[index]))
        GLOB opscore[i + ODR1 - OINS1].ob_spec.obspec = dm_grey;
      else
        GLOB opscore[i + ODR1 - OINS1].ob_spec.obspec = dm_white;
#endif
    }
    for (i = OINS9; i <= OINS16; i += (OINS10 - OINS9), index++)
    {
      GLOB opscore[i].ob_state = GLOB score.enabled[index] ? CHECKED : NORMAL;
      PTEXT(GLOB opscore, i) = GLOB e_perform.name[index];
#ifdef JUNIOR
      GLOB opscore[i + ODR1 - OINS1].ob_flags |= HIDETREE;
#else
      if (dm_dm(GLOB e_perform.chan[index], GLOB e_perform.prog[index]))
        GLOB opscore[i + ODR1 - OINS1].ob_spec.obspec = dm_grey;
      else
        GLOB opscore[i + ODR1 - OINS1].ob_spec.obspec = dm_white;
#endif
    }
  }
  else
  {
    for (i = KSTR1; i <= KSTR8; i += (KSTR2 - KSTR1), index++)
    {
      GLOB keybinp[i].ob_state = GLOB score.enabled[index] ? CHECKED : NORMAL;
      PTEXT(GLOB keybinp, i) = GLOB e_perform.name[index];
#ifdef JUNIOR
      GLOB keybinp[i + KDR1 - KSTR1].ob_flags |= HIDETREE;
#else
      if (dm_dm(GLOB e_perform.chan[index], GLOB e_perform.prog[index]))
        GLOB keybinp[i + KDR1 - KSTR1].ob_spec.obspec = dm_grey;
      else
        GLOB keybinp[i + KDR1 - KSTR1].ob_spec.obspec = dm_white;
#endif
    }
    for (i = KSTR9; i <= KSTR16; i += (KSTR10 - KSTR9), index++)
    {
      GLOB keybinp[i].ob_state = GLOB score.enabled[index] ? CHECKED : NORMAL;
      PTEXT(GLOB keybinp, i) = GLOB e_perform.name[index];
#ifdef JUNIOR
      GLOB keybinp[i + KDR1 - KSTR1].ob_flags |= HIDETREE;
#else
      if (dm_dm(GLOB e_perform.chan[index], GLOB e_perform.prog[index]))
        GLOB keybinp[i + KDR1 - KSTR1].ob_spec.obspec = dm_grey;
      else
        GLOB keybinp[i + KDR1 - KSTR1].ob_spec.obspec = dm_white;
#endif
    }
  }

  switch (mode)
  {
  case 0:
    GLOB keybinp[k_snd2inst[GLOB score.sound]].ob_state = CHECKED;
    objc_draw(GLOB keybinp, ROOT, MAX_DEPTH, GRECT(GLOB desk));
    dyn_numslide();
    objc_draw(GLOB klavier, ROOT, MAX_DEPTH, GRECT(GLOB desk));
    break;
  case 1:
    GLOB faerben = FALSE;
    GLOB opscore[OPOPUP].ob_spec.free_string = o_get6popupstr();
    GLOB opscore[OFAERBEN].ob_state = NORMAL;
    o_chfaerbto(DISABLED);
    if (GLOB klavier[THEKLAV].ob_type == G_IBOX)
      objc_draw(GLOB klavier, ROOT, MAX_DEPTH, GRECT(GLOB desk));
    else
      objc_draw(GLOB klavier, THEKLAV, MAX_DEPTH, GRECT(GLOB desk));
    objc_draw(GLOB opscore, ROOT, MAX_DEPTH, GRECT(GLOB desk));
    set_default();
    break;
  case 2:
    objc_draw(GLOB opscore, OINSBOX, MAX_DEPTH, GRECT(GLOB desk));
    set_default();
    break;
  }
  o_select(mode);
}


Aint o_get_mode(Aint obj)
{
  switch (obj)
  {
  case OIEZ:   return EINSATZZEIT;
  case OITH:   return TONHOEHE;
  case OILS:   return LAUTSTAERKE;
  case OIDA:   return DAUER;
  default:  return 0;
  }
}


Aint get_note_wert(NOTE_EVENT *pos, Aint mode)
{
  switch (mode)
  {
  case EINSATZZEIT:  return pos->time;
  case TONHOEHE:  return pos->hoehe;
  case DAUER:     return pos->dauer;
  case LAUTSTAERKE:  return pos->laut;
  default:     return 0;
  }
}

Aint get_wert(Aint mode)
{
  return get_note_wert(&GLOB ton_default, mode);
}

void set_note_wert(NOTE_EVENT *pos, Aint mode, Aint val)
{
  switch (mode)
  {
  case EINSATZZEIT:  pos->time  = val; break;
  case TONHOEHE:  pos->hoehe = val; break;
  case DAUER:     pos->dauer = val; break;
  case LAUTSTAERKE:  pos->laut  = val; break;
  }
}

void set_wert(Aint mode, Aint val)
{
  set_note_wert(&GLOB ton_default, mode, val);
}

void set_default(void)
{
  Aint achse, obj;
  GRECT draw;

  sprintf(TEDINFO(GLOB opscore, OITH)->te_ptext, "%2d", ton_default.hoehe);
  sprintf(TEDINFO(GLOB opscore, OILS)->te_ptext, "%2d", ton_default.laut);
  sprintf(TEDINFO(GLOB opscore, OIEZ)->te_ptext, "%2u", ton_default.time);
  sprintf(TEDINFO(GLOB opscore, OIDA)->te_ptext, "%2u", ton_default.dauer);

  if (GLOB km_state != 2)
  {
    for (achse = 0; achse < 4; achse++)
    {
      obj = o_achse2obj(achse);
      objc_xywh(GLOB opscore, obj, &draw);
      draw.g_x += draw.g_w - 3 * fontw;
      draw.g_w = 3 * fontw;
      objc_draw(GLOB opscore, obj, 1, GRECT(draw));
    }
  }
}


Aint oper_mouse(Aint *x, Aint *y, Aint *gedrueckt, Aint faerben)
{
  Aint mx, my;
  Aint dum;

  /*
  ** graf_mkstate() ist zu langsam, bis der "gedrueckt"-Status
  ** korrekt zur\"uckgeliefert wird, aber trotzdem...
  */
  graf_mkstate(x, y, gedrueckt, &dum);
  vq_mouse(GLOB vdi_hand, gedrueckt, x, y);
  mx = (*x + 3 - (O_XMIN % 5)) / 5 * 5 + (O_XMIN % 5) - 1;
  my = (*y + 3 - (O_YMIN % 5)) / 5 * 5 + (O_YMIN % 5) - 1;
  if (faerben)
  {
    if (mx >= O_XMAX)
      mx = O_XMAX - 1;
    else
      if (mx <= O_XMIN)
        mx = O_XMIN + 1;
    if (my >= O_YMAX)
      my = O_YMAX - 1;
    else
      if (my <= O_YMIN)
        my = O_YMIN + 1;
  }
  if (mx >= O_XMAX || mx <= O_XMIN || my >= O_YMAX || my <= O_YMIN)
    return 0;
  else
  {
    *x = mx;
    *y = my;
    return 1;
  }
}


Aint o_change(Aint mode, Aint sel_obj, Aint state)
{
  Aint instrum, newsnd;
  OBJECT *tree;

  if (mode)
  {
    instrum = o_snd2inst[GLOB score.sound];
    newsnd  = o_inst2snd(sel_obj);
    tree    = GLOB opscore;
  }
  else
  {
    instrum = k_snd2inst[GLOB score.sound];
    newsnd  = k_inst2snd(sel_obj);
    tree    = GLOB keybinp;
  }

  if (instrum == sel_obj) /* SEL+CHK -> NORM */
  {
    tree[sel_obj].ob_state = NORMAL;
    objc_draw(tree, sel_obj, 1, GRECT(GLOB desk));
    /* objc_change() f\"uhrt nicht zum gew\"unschten Erfolg */
    GLOB score.enabled[newsnd - 1] = FALSE;
    return o_select(mode);
  }
  else
  {
    if (state & CHECKED) /* CHK -> SEL+CHK */
    {
      objc_change(tree, instrum, 0, GRECT(GLOB desk),
                  CHECKED, 1);
      objc_change(tree, sel_obj, 0, GRECT(GLOB desk),
                  CHECKED | SELECTED, 1);
      GLOB score.sound = newsnd;
    }
    else /* NORM -> CHK */
    {
      tree[sel_obj].ob_state = CHECKED;
      objc_draw(tree, sel_obj, 1, GRECT(GLOB desk));
      /* objc_change() f\"uhrt nicht zum gew\"unschten Erfolg */
      GLOB score.enabled[newsnd - 1] = TRUE;
    }
  }
  return TRUE;
}


static bool o_validobj(Aint sel_obj, Aint mode)
{
  if (mode)
    return o_inst2snd(sel_obj) != 0;
  else
    return k_inst2snd(sel_obj) != 0;
}

void o_instdial(Aint mode, Aint sel_obj, Aint state)
{
  OBJECT *tree;
  Aint i, found, box;
  Aint newstate, valid;
  Aint x, y, gedrueckt, dum, key, event, buffer[8];
  GRECT grect;
  char enabled[16];

  if (mode)
  {
    tree = GLOB opscore;
    box  = OINSBOX;
  }
  else
  {
    tree = GLOB keybinp;
    box  = KINSBOX;
  }

  for (i = 0; i <16; i++)
    enabled[i] = GLOB score.enabled[i];
  o_change(mode, sel_obj, state);
  newstate = tree[sel_obj].ob_state;
  valid = TRUE;
  gedrueckt = 0x01;
  objc_xywh(tree, sel_obj, &grect);
  wind_update(BEG_MCTRL);
  do{
    /*
    ** Durchfahren erm\"oglichen
    */
    event = evnt_multi(MU_BUTTON | MU_M1,
               0, 0x1, gedrueckt ^ 0x1,
               1, GRECT(grect),
               0, 0, 0, 0, 0,
               buffer, 0, 0,
               &x, &y, &gedrueckt, &dum, &key, &dum);
    event = hndl_key(event, &key, buffer);
    sel_obj = objc_find(tree, box, 1, x, y);
    /* Auf einen der Drumbuttons geklickt */
    if (sel_obj >= 0 && sel_obj != box)
    {
      if (gedrueckt & 0x01)
      {
        if (!o_validobj(sel_obj, mode))
          break;
        if (valid)
        {
          while ((state = tree[sel_obj].ob_state) != newstate
                 && o_change(mode, sel_obj, state));
        }
        else
        {
          state = tree[sel_obj].ob_state;
          o_change(mode, sel_obj, state);
          newstate = tree[sel_obj].ob_state;
          valid = TRUE;
        }
      }
      objc_xywh(tree, sel_obj, &grect);
    }
    if (gedrueckt == 0x0)
      valid = FALSE;
  }while (sel_obj >= 0 && !(event & MU_MESAG)); /* Warten, bis verlassen */

  wind_update(END_MCTRL);
  found = FALSE;
  for (i = 0; i < 16; i++)
    if (enabled[i] != GLOB score.enabled[i])
      found = TRUE;
  if (found)
    if (mode)
      o_update(GLOB achsenx, GLOB achseny);
    /*
    else
    {
      b_update(BTIMESCA, 0);
      b_update(BSCORE, scale_time());
      p_update(scale_time());
    }
    */
}


void o_chfaerbto(Aint state)
{
  /* GRRRRRRR! Mit den eigenen Buttons funktioniert das irgendwie nicht... */
  /* Original: objc_change(,,,,1); */
  /* Neu: objc_change(,,,0); objc_draw(,,,,); */
  objc_change(GLOB opscore, OTRANS,   0, GRECT(GLOB desk), state, 0);
  objc_change(GLOB opscore, OKOPIERE, 0, GRECT(GLOB desk), state, 0);
  objc_change(GLOB opscore, OBEWEGE,  0, GRECT(GLOB desk), state, 0);
  objc_change(GLOB opscore, OLOESCHE, 0, GRECT(GLOB desk), state, 0);
  objc_change(GLOB opscore, OAKKORD,  0, GRECT(GLOB desk), state, 0);

  objc_draw(GLOB opscore, OTRANS,   0, GRECT(GLOB desk));
  objc_draw(GLOB opscore, OKOPIERE, 0, GRECT(GLOB desk));
  objc_draw(GLOB opscore, OBEWEGE,  0, GRECT(GLOB desk));
  objc_draw(GLOB opscore, OLOESCHE, 0, GRECT(GLOB desk));
  objc_draw(GLOB opscore, OAKKORD,  0, GRECT(GLOB desk));
}


Aint call_ot(Aint mode)
{
  Aint ret;

  v_hide_c(GLOB vdi_hand);
  save_sprite(OPSFORM, GRECT(GLOB desk));
  v_show_c(GLOB vdi_hand, 0);
  if (mode)
    ret = trafomator();
  else
    ret = ornamator();
  if (ret == 10)
  {
    v_hide_c(GLOB vdi_hand);
    show_sprite(OPSFORM, GRECT(GLOB desk));
    objc_draw(GLOB opscore, OINSBOX, MAX_DEPTH, GRECT(GLOB desk));
    o_select(1);
    v_show_c(GLOB vdi_hand, 0);
  }
  return ret;
}


Aint o_menu(Aint obj, Aint retval)
{
  Aint ret;

  switch (obj)
  {
  case ABOUT:    formular(GLOB copyrite);
                 break;
  case DDELETE:  delete();
                 break;
  case DSAVET:   save_trafo();
                 break;
  case DLOADT:   load_trafo();
                 break;
  case DSAVEO:   save_orna();
                 break;
  case DLOADO:   load_orna();
                 break;
  case DQUIT:    ret = frage_reset();
                 if (ret)
                   return ret;
                 break;
  case IORCH:    orchester();
                 if (retval == 10 && GLOB km_state == 0)
                 {
                   perf_update(2);
                   objc_draw(GLOB opscore, OINSBOX, MAX_DEPTH, GRECT(GLOB desk));
                   o_select(1);
                 }
                 break;
  case IPLAY:    GLOB autoplay = !GLOB autoplay;
                 menu_icheck(GLOB menutree, IPLAY, GLOB autoplay);
                 break;
  case ITRKETTE: trafo_dial();
                 break;
  case KSCORE:   return 2;
  case KOPSCORE: GLOB oper_obj = BOPER;
                 return 10;
  case KTRAFO:   return 11;
  case KUNDO:    if (retval == 10)
                 {
                   if (oper_undo())
                   {
                     o_update(GLOB achsenx, GLOB achseny);
                     o_redraw();
                   }
                 }
                 else
                   Bconout(2, 7);
                 break;
  case OORNA:    return 12;
  case OZEIGEN:  GLOB zeigen = !GLOB zeigen;
                 menu_icheck(GLOB menutree, OZEIGEN, GLOB zeigen);
                 break;
  case IMETRO:   GLOB score.metronom = !GLOB score.metronom;
                 metro_menu();
                 if (retval == 10)	/* In lokaler Score */
                   objc_draw(GLOB opscore, OMETRO, MAX_DEPTH, GRECT(GLOB desk));
                 break;
  case IPIANOLA: GLOB pianola = !GLOB pianola;
                 menu_icheck(GLOB menutree, IPIANOLA, GLOB pianola);
                 if (retval == 10)
                 {
                   GLOB opscore[OPIANOLA].ob_state = GLOB pianola;
                   objc_draw(GLOB opscore, OPIANOLA, MAX_DEPTH, GRECT(GLOB desk));
                 }
                 if (retval != 12)
                   o_update(GLOB achsenx, GLOB achseny);
                 else
                   o_update(EINSATZZEIT, GLOB grachse);
                 break;
  }
  return retval;
}

static int shift(Aint kstate)
{
  /* Untere beiden Shifttasten zusammenfuegen */
  kstate = (kstate >> 1) | (kstate & 1);
  /* Nur shift, control und alt tragen dazu bei */
  return (kstate & 7) + 1;
}

Aint oper_sco(Aint obj)
{
  Aint time, sel_obj, pktctr, opx, opy;
  POLYGON polygon[MAX_POLY_PKT];
  Aint i, x, y, ende, inside, clicks, kstate;
  Aint oldx, oldy, gedrueckt, event, dum, buffer[8], ret;
  Aint state, val, key;
  Aint womit = 0, wert = 0; /* Just to make the compiler happy */
  bool obj_found;

#ifdef JUNIOR
  GLOB opscore[OERSTELL].ob_flags |= HIDETREE;
#endif

  GLOB km_state = 0;
  oldx = oldy = -1;
  switch (obj)
  {
  case BSCORE:
    time = score_time();
    b_move(BSCORE, BOPER, IDEN, time);
    p_copy(time);
    break;
  case BREGA:
  case BREGB:
  case BREGC:
  case BREGD:
  case BREGE:
  case BREGF:
    time = reg_time(obj);
    b_move(obj, BOPER, IDEN, time);
    p_copy(time);
    break;
  case BOPER:
    time = reg_time(obj);
    break;
  }
  v_hide_c(GLOB vdi_hand);
  /*
  ** Daf\"ur sorgen, dass kein Men\"u heruntergeklappt ist
  */
  wind_update(BEG_MCTRL);
  work_menu(FALSE);
  perf_update(1);
  GLOB opscore[OPOPUP].ob_spec.free_string = o_get6popupstr();
  show_time(OPEX, 1);
  show_time(OPEH, 1);
  save4undo(BOPER);

  /*
  ********************************************************************
  **
  ** _UNBEDINGT_ BEG_/END_MCTRL verwenden, da das TOS sich sonst beim
  ** Polygonziehen aufh\"angt, wenn man in die Men\"uleiste klickt
  **
  ********************************************************************
  */
  o_update(GLOB achsenx, GLOB achseny);
  do{
    if (!oper_mouse(&x, &y, &gedrueckt, 0))
    {
      if (oldx >= 0)
      {
        o_cross(oldx, oldy);
        oldx = oldy = -1;
      }
      v_show_c(GLOB vdi_hand, 0);
      save_desk();
      wind_update(END_MCTRL);
      do{
        my_wind_reset();
        event = evnt_multi(MU_BUTTON|MU_M1|MU_MESAG|MU_KEYBD, 1, 1, 1,
                0, O_XMIN+1, O_YMIN+1, O_XMAX-O_XMIN+1, O_YMAX-O_YMIN+1,
                0, 0, 0, 0, 0,
                buffer, 0, 0,
                &x, &y, &gedrueckt, &kstate, &key, &dum);
        event = hndl_key(event, &key, buffer);
        if (event & MU_MESAG && buffer[0] == MN_SELECTED)
          menu_tnormal(GLOB menutree, buffer[3], 1);
      }while (wind_topped(event));
      check_all();
      if (event & MU_MESAG)
        if (buffer[0] == MN_SELECTED)
        {
          menu_tnormal(GLOB menutree, buffer[3], 1);
          ret = o_menu(buffer[4], 10);
          if (ret != 10)
          {
            GLOB km_state = 0;
            return ret;
          }
        }

      if (event & MU_BUTTON)
      {
        obj_found = FALSE;
        if (GLOB km_state != 0)
        {
          /* Zuerst schaue im Notendialog nach, falls der da ist */
          sel_obj = objc_find(GLOB notes, ROOT, MAX_DEPTH, x, y);
          if (sel_obj >= 0)
          {
            obj_found = TRUE;
            switch (sel_obj)
            {
            case NPOPUP:
              km_popup(GLOB notes, NPOPUP);
              objc_draw(GLOB notes, NAREA, MAX_DEPTH, GRECT(GLOB desk));
              km_show();
              break;
            default:
              /* Von oben nach unten switchen */
              GLOB km_state = 3 - GLOB km_state;
              GLOB klavier[THEKLAV].ob_type = G_BOX;
              perf_update(1);	/* Hintergrund neu zeichnen */
              GLOB klavier[THEKLAV].ob_type = G_IBOX;
              km_setkoord(GLOB km_state == 1);	/* Noten wieder zeichnen */
              km_show();
              break;
            }
          }
          else
          {
            sel_obj = objc_find(GLOB klavier, ROOT, 1, x, y);
            switch (sel_obj)
            {
            case THEKLAV:
              /* Weg mit den Noten */
              GLOB km_state = 0;
              GLOB klavier[THEKLAV].ob_type = G_BOX;
              perf_update(1);	/* Hintergrund neu zeichnen */
              GLOB klavier[THEKLAV].ob_type = G_IBOX;
              obj_found = TRUE;
              break;
            }
          }
        }
        if (obj_found)
          sel_obj = -1;
        else
          sel_obj = objc_find(GLOB opscore, ROOT, 3, x, y);
        /* Texte in den ACHSEN und Icons nicht finden */
        if (sel_obj >= 0)
        {
          /* Ein Button wurde gedrueckt */
          state = GLOB opscore[sel_obj].ob_state;
          switch (sel_obj)
          {
            case ONOTES:
              if (GLOB km_state != 0)
              {
                /* Noten entfernen */
                GLOB km_state = 0;
                GLOB klavier[THEKLAV].ob_type = G_BOX;
                perf_update(1);	/* Hintergrund neu zeichnen */
                GLOB klavier[THEKLAV].ob_type = G_IBOX;
              }
              else
              {
                /* Noten neu bringen */
                GLOB km_state = 1;
                km_setkoord(TRUE);
                km_show();
              }
              break;
            case O1L:
              o_scroll(-1, -1 * shift(kstate));
              break;
            case O2L:
              o_scroll(-2, -1 * shift(kstate));
              break;
            case O3L:
              o_scroll(71, -1 * shift(kstate));
              break;
            case O1R:
              o_scroll(-1, 1 * shift(kstate));
              break;
            case O2R:
              o_scroll(-2, 1 * shift(kstate));
              break;
            case O3R:
              o_scroll(71, 1 * shift(kstate));
              break;
            case OSCORE:
              GLOB km_state = 0;
              return 2;
            case OORCH:
              orchester();
              perf_update(2);
              objc_draw(GLOB opscore, OINSBOX, MAX_DEPTH, GRECT(GLOB desk));
              o_select(1);
              break;
            case OPIANOLA:
              GLOB pianola = !GLOB pianola;
              menu_icheck(GLOB menutree, IPIANOLA, GLOB pianola);
              GLOB opscore[OPIANOLA].ob_state = GLOB pianola;
              objc_draw(GLOB opscore, OPIANOLA, MAX_DEPTH, GRECT(GLOB desk));
              o_update(GLOB achsenx, GLOB achseny);
              /*
              o_update(EINSATZZEIT, GLOB grachse);
              */ 
              break;
            case OPLAY:
	      objc_change(GLOB opscore, OPLAY, 0, GRECT(GLOB desk), SELECTED, TRUE);
              objc_change(GLOB opscore, OSTOP, 0, GRECT(GLOB desk), NORMAL, TRUE);
              b_play(BOPER, score_time(), 0, 1, 0);
	      objc_change(GLOB opscore, OSTOP, 0, GRECT(GLOB desk), SELECTED, TRUE);
              objc_change(GLOB opscore, OPLAY, 0, GRECT(GLOB desk), NORMAL, TRUE);
              break;
	    case OMETRO:
	      GLOB score.metronom = !GLOB score.metronom;
	      metro_menu();
	      objc_draw(GLOB opscore, OMETRO, MAX_DEPTH, GRECT(GLOB desk));
	      break;
            case OPOPUP:
              o_6popup(GLOB opscore, OPOPUP, GLOB trafo, TRPERSP);
              break;
            case OERSTELL:
              GLOB km_state = 0;
              return 12;
            case OWAEHLE:
              GLOB km_state = 0;
              return 11;
            case OFAERBEN:
              objc_change(GLOB opscore, OFAERBEN, 0, GRECT(GLOB desk), state ^ SELECTED, 1);
              GLOB faerben = !(state & SELECTED);
              o_chfaerbto(DISABLED);
              left_release();
              break;
            case OINVERS:
              GLOB inverse = !(state & SELECTED);
              objc_change(GLOB opscore, OINVERS, 0, GRECT(GLOB desk), state ^ SELECTED, 1);
              left_release();
              break;
            case TOPOPUP:
              ret = update_trafo_popup(GLOB opscore, TOPOPUP, 0, 4, GLOB trafo, TRTPOPUP);
              if (ret >= 0)
                set_trafo(ret - 4);
              break;
            case OIEZ:
            case OITH:
            case OILS:
            case OIDA:
              do{
                val = editone(GLOB opscore, sel_obj);
                if (val < 1 || val > 71)
#ifdef GERMAN
                  form_alert(1, "[3][Werte m\201ssen zwischen|1 und 71 liegen!][OK]");
#else
                  form_alert(1, "[3][|Values have to be |from 1 to 71!][   OK   ]");
#endif
                else
                  break; /* Aus der while-Schlaufe heraus */
              }while (TRUE);
              set_wert(o_get_mode(sel_obj), val);
              break;
            case OINS1:
            case OINS2:
            case OINS3:
            case OINS4:
            case OINS5:
            case OINS6:
            case OINS7:
            case OINS8:
            case OINS9:
            case OINS10:
            case OINS11:
            case OINS12:
            case OINS13:
            case OINS14:
            case OINS15:
            case OINS16:
              o_instdial(1, sel_obj, state);
              break;
#ifndef JUNIOR
	    case ODR9:
	    case ODR10:
	    case ODR11:
	    case ODR12:
	    case ODR13:
	    case ODR14:
	    case ODR15:
	    case ODR16:
	      /* Wandle in "konforme" Nummer fuer naechste Operation */
	      sel_obj = sel_obj - ODR9 + ODR1 + 8 * (ODR2 - ODR1);
	      /* FALL THROUGH */
	    case ODR1:
	    case ODR2:
	    case ODR3:
	    case ODR4:
	    case ODR5:
	    case ODR6:
	    case ODR7:
	    case ODR8:
	      /* ODR1 -> 0, ODR2 -> 1, ..., ODR16 -> 15 */
	      sel_obj = (sel_obj - ODR1) / (ODR2 - ODR1);
	      dm_edit(GLOB e_perform.chan[sel_obj], GLOB e_perform.prog[sel_obj]);
	      perf_update(2);
	      break;
#endif /* JUNIOR */
          }
        }
        left_release();
      }
      /*
      ** Daf\"ur sorgen, dass kein Men\"u heruntergeklappt ist
      */
      wind_update(BEG_MCTRL);
      v_hide_c(GLOB vdi_hand);
    }
    else /* Innerhalb */
    {
      if (GLOB faerben)
      {
        opx = opy = -1;
        pktctr = 0;
        do{
          inside = oper_mouse(&x, &y, &gedrueckt, 0);
          o_move_cross(x, y, &oldx, &oldy);
          evnt_timer(0, 0);
        }while (!(gedrueckt & 0x1) && inside);
        if (gedrueckt & 0x1)
        {
          do{
            if (gedrueckt & 0x01 && pktctr < MAX_POLY_PKT - 2)
            {
              if (x != opx || y != opy)
              {
                if (opx > 0 && opy > 0 && (oldx != x || oldy != y))
                {
                  vswr_mode(GLOB vdi_hand, MD_XOR);
                  pline(opx, opy, oldx, oldy);
                  pline(opx, opy, x, y);
                  vswr_mode(GLOB vdi_hand, MD_REPLACE);
                }
                polygon[pktctr].x = x;
                polygon[pktctr].y = y;
                pktctr++;
                o_move_cross(x, y, &oldx, &oldy);
                opx = oldx;
                opy = oldy;
                left_release();
              }
            } /* if Punkt setzen */
            else
              if (oldx != x || oldy != y)
              {
                vswr_mode(GLOB vdi_hand, MD_XOR);
                pline(opx, opy, oldx, oldy);
                pline(opx, opy, x, y);
                vswr_mode(GLOB vdi_hand, MD_REPLACE);
                o_move_cross(x, y, &oldx, &oldy);
              }
            if (!(gedrueckt & 0x02))
              oper_mouse(&x, &y, &gedrueckt, 1);
          }while (!(gedrueckt & 0x02));
          o_cross(oldx, oldy); /* Hide cross */
          oldx = oldy = -1;
          vswr_mode(GLOB vdi_hand, MD_XOR);
/*        pline(opx, opy, oldx, oldy); */
          pline(opx, opy, x, y);
          vswr_mode(GLOB vdi_hand, MD_REPLACE);
		
          /** Wenn Abbruchpunkt nicht !! gleich Anfangspunkt, 
          	  Abbruchpunkt ins Polygon mitaufnehmen
              MTK 14.6.94
          **/
          if ( x != polygon[ 0 ].x || y != polygon[ 0 ].y )
            {
            polygon[ pktctr ].x = x;
            polygon[ pktctr ].y = y;
            pktctr++;
            }          

          /** Wenn Endpunkt nicht !! gleich Anfangspunkt, 
              Polygon schliežen 
              MTK 14.6.94
          **/
          if ( pktctr < 2 )
            {
            polygon[ pktctr ] = polygon[ 0 ];
            pktctr++;
            }
          else if ( polygon[ pktctr - 1 ].x != polygon[ 0 ].x || 
               		polygon[ pktctr - 1 ].y != polygon[ 0 ].y )
            {
            polygon[ pktctr ] = polygon[ 0 ];
            pktctr++;
            }
            
          vswr_mode(GLOB vdi_hand, MD_XOR);
          vsf_interior(GLOB vdi_hand, 2);
          vsf_style(GLOB vdi_hand, 2);
          vsf_color(GLOB vdi_hand, 1);
          vsf_perimeter(GLOB vdi_hand, 1);
          v_fillarea(GLOB vdi_hand, pktctr, (Aint *)polygon);
          vswr_mode(GLOB vdi_hand, MD_REPLACE);
          vsl_color(GLOB vdi_hand, 1);
          v_pline(GLOB vdi_hand, pktctr, (Aint *)polygon);
          vsf_interior(GLOB vdi_hand, 1);
          for (i = 0; i < pktctr; i++)
          {
            polygon[i].x = (polygon[i].x - O_XMIN + 1) / 5;
            polygon[i].y = (O_YMAX + 1 - polygon[i].y) / 5;
          }
          ende = 0;
          v_show_c(GLOB vdi_hand, 0);
          o_chfaerbto(NORMAL);
          both_release();
          do{
            clicks = evnt_button(2, 0x1, 0x1, &x, &y, &gedrueckt, &dum);
            sel_obj = objc_find(GLOB opscore, ROOT, 3, x, y);
            if (sel_obj >= 0)
              state = GLOB opscore[sel_obj].ob_state;

            save4undo(BOPER);
            switch (sel_obj)
            {
              case OINS1:
              case OINS2:
              case OINS3:
              case OINS4:
              case OINS5:
              case OINS6:
              case OINS7:
              case OINS8:
              case OINS9:
              case OINS10:
              case OINS11:
              case OINS12:
              case OINS13:
              case OINS14:
              case OINS15:
              case OINS16:
                womit = FAERB_SOUND;
                wert = o_inst2snd(sel_obj);
                ende = 1;
                break;
              case OLOESCHE:
                if (clicks == 2)
                {
                  womit = FAERB_LOESCHEN;
                  wert = 0;
                  ende = 1;
                }
                break;
              case OINVERS:
                GLOB inverse = !(state & SELECTED);
                objc_change(GLOB opscore, OINVERS, 0, GRECT(GLOB desk), state ^ SELECTED, 1);
                break;
              case OIEZ:
              case OITH:
              case OILS:
              case OIDA:
                womit = o_get_mode(sel_obj);
                wert = get_wert(womit);
                ende = 1;
                break;
              case OPLAY:
                /*
                ** Nur spielen, aber Block markiert behalten
                */
                o_play(GLOB achsenx, GLOB achseny, pktctr, polygon, GLOB inverse);
                break;
              case OFAERBEN:
                ende = 2;
                break;
              case OKOPIERE:
                ende = 3;
                break;
              case OBEWEGE:
                ende = 4;
                break;
              case OTRANS:
                o_trans(GLOB achsenx, GLOB achseny, pktctr, polygon, GLOB inverse);
                ende = 2;
                break;
              case OAKKORD:
                ende = 5;
                break;
              case OPOPUP:
                ret = trafo_popup(GLOB opscore, OPOPUP, 4, 4);
                if (ret >= 0)
                  set_trafo(ret - 4);
                break;
            }
            both_release();
          }while (!ende);
          if (ende == 1)
            o_faerb(GLOB achsenx, GLOB achseny, pktctr, polygon, GLOB inverse, womit, wert);
          if ((ende == 3) || (ende == 4))
          {
            x = polygon[0].x * 5 + O_XMIN - 1;
            y = O_YMAX - polygon[0].y * 5 + 1;
            v_hide_c(GLOB vdi_hand);
            big_pixel(x, y);
            do{
              inside = oper_mouse(&x, &y, &gedrueckt, 1);
              o_move_cross(x, y, &oldx, &oldy);
            }while (!gedrueckt);
            o_cross(oldx, oldy); /* Verstecken */
            oldx = oldy = -1;
            if (gedrueckt & 0x01 && inside)
            {
              x = (x - O_XMIN + 1) / 5 - polygon[0].x;
              y = (O_YMAX + 1 - y) / 5 - polygon[0].y;
              if (ende == 3)
                o_copy(GLOB achsenx, GLOB achseny, pktctr, polygon, GLOB inverse, x, y);
              else
                o_move(GLOB achsenx, GLOB achseny, pktctr, polygon, GLOB inverse, x, y);
            }
          }
          if (ende == 5)
            ad_show(polygon, pktctr);
          /* "Invers" deselektieren */
          objc_change(GLOB opscore, OINVERS, 0, GRECT(GLOB desk), NORMAL, 1);
          GLOB inverse = FALSE;
          o_chfaerbto(DISABLED);
          o_update(GLOB achsenx, GLOB achseny);
          v_show_c(GLOB vdi_hand, 0);
          left_release();
        }
        v_hide_c(GLOB vdi_hand);
      }
      else /* !GLOB faerben */
      {
        if (gedrueckt)
          o_paint(&x, &y, &gedrueckt, &oldx, &oldy);
        else
          o_move_cross(x, y, &oldx, &oldy);
      }
    }
  }while (1);
}


void o_pianola(Aint x, Aint y, Aint balken, Aint paint)
{
  Aint xy[4], ende, val;
  GRECT g;
  NOTE_EVENT *noe_pos;

  /* Pianolas aufr\"aumen */
  if (GLOB pianola && GLOB achsenx == EINSATZZEIT && GLOB achseny != DAUER)
  {
    if (paint)
    {
      xy[0] = xy[2] = 5 * x + O_XMIN + 1 - 1;
      xy[1] = xy[3] = O_YMAX - 5 * y + 1;
      xy[2] += 5 * balken - 2;
      if (xy[2] > O_XMAX)
        xy[2] = O_XMAX;
      v_pline(GLOB vdi_hand, 2, xy);
    }
    else
    {
      /* Ganze Reihe soweit als noetig neuzeichnen */
      g.g_x = 5 * x + O_XMIN - 2;
      g.g_y = O_YMAX - 5 * y - 1;
      g.g_w = 5 * balken + 5;
      g.g_h = 5;
      if (g.g_x + g.g_w > O_XMAX)
        g.g_w = O_XMAX - g.g_x;
      cls(GRECT(g));

      ende = 0;
      noe_pos = GLOB oper.noe_beg;
      while (noe_pos != NULL && noe_pos->time < x)
      {
        if (noe_pos->time + noe_pos->dauer > ende
         && GLOB score.enabled[noe_pos->sound - 1]
         && get_note_wert(noe_pos, GLOB achseny) == y)
          ende = noe_pos->time + noe_pos->dauer;
        noe_pos = noe_pos->next;
      }
      if (ende >= x)
      {
        xy[0] = 5 * (x - 1) + O_XMIN + 1 - 1;
        xy[2] = 5 * ende + O_XMIN + 1 - 2;
        if (xy[2] > O_XMAX)
          xy[2] = O_XMAX;
        xy[1] = xy[3] = O_YMAX - 5 * y + 1;
        v_pline(GLOB vdi_hand, 2, xy);
      }

      while (noe_pos != NULL && noe_pos->time <= x + balken)
      {
        val = get_note_wert(noe_pos, GLOB achseny);
        if (val == y && GLOB score.enabled[noe_pos->sound - 1])
        {
          o_pixel(5 * noe_pos->time + O_XMIN - 1, O_YMAX - 5 * val + 1, noe_pos->sound, TRUE);
          xy[0] = xy[2] = 5 * noe_pos->time + O_XMIN + 1 - 1;
          xy[1] = xy[3] = O_YMAX - 5 * val + 1;
          xy[2] += 5 * noe_pos->dauer - 2;
          if (xy[2] > O_XMAX)
            xy[2] = O_XMAX;
          v_pline(GLOB vdi_hand, 2, xy);
        }
        noe_pos = noe_pos->next;
      }
    }
  }
}

void o_paint(x, y, gedrueckt, oldx, oldy)
Aint *x, *y, *gedrueckt, *oldx, *oldy;
{
  Aint paint = (*gedrueckt & 0x1); /* Zeichnen oder loeschen? */
  Aint inside, balken, dx, dy;
  POLYGON poly[2];

  o_cross(*oldx, *oldy);
  /* Ist die Tohnoehe nicht via Drum Map disabled? */
#ifndef JUNIOR
  if (GLOB achseny != TONHOEHE
   || (unsigned char)-1 != dm_stom_hoehe(GLOB e_perform.chan[GLOB score.sound - 1],
        GLOB e_perform.prog[GLOB score.sound - 1], (O_YMAX + 1 - *y) / 5))
#endif
  {
    if ((balken = o_edit(GLOB achsenx, GLOB achseny, (*x - O_XMIN + 1)/ 5,
               (O_YMAX + 1 - *y) / 5, GLOB score.sound, paint)) != 0)
    {
      o_pixel(*x, *y, GLOB score.sound, paint);
      o_pianola((*x - O_XMIN + 1)/ 5, (O_YMAX + 1 - *y) / 5, balken, paint);
    }
    else
    {
      if (paint)
      {
        /* Linke Maustaste gedrueckt und dort schon eine Note... */
        /* -> Note(n) verschieben */

        poly[0].x = poly[1].x = (*x - O_XMIN + 1)/ 5;
        poly[0].y = poly[1].y = (O_YMAX + 1 - *y) / 5;
 
        /* Warten, bis Note losgelassen wird */
        o_cross(*oldx, *oldy);
        do{
          o_move_cross(*x, *y, oldx, oldy);
          inside = oper_mouse(x, y, gedrueckt, 0);
        }while (*gedrueckt && inside);

        if (inside)
        {
          o_cross(*oldx, *oldy); /* Verstecken */

          dx = (*x - O_XMIN + 1)/ 5 - poly[0].x;
          dy = (O_YMAX + 1 - *y) / 5 - poly[0].y;
          /* Parameter packing (eigentlich ein Wuerg...) */
          o_move(GLOB achsenx, GLOB achseny, -2, poly, FALSE, dx, dy);
          o_redraw();

          o_cross(*oldx, *oldy); /* Wieder zeigen */
        }
        return;
      }
    }
  }
  
  o_cross(*oldx, *oldy);
  do{
    if (*x != *oldx || *y != *oldy)
    {
      o_cross(*oldx, *oldy); /* Verstecken */
      *oldx = *oldy = -1;
#ifndef JUNIOR
      if (GLOB achseny != TONHOEHE
       || (unsigned char)-1 != dm_stom_hoehe(GLOB e_perform.chan[GLOB score.sound - 1],
            GLOB e_perform.prog[GLOB score.sound - 1], (O_YMAX + 1 - *y) / 5))
#endif
      {
        if ((balken = o_edit(GLOB achsenx, GLOB achseny, (*x - O_XMIN + 1) / 5,
                     (O_YMAX + 1 - *y) / 5, GLOB score.sound, paint)) != 0)
        {
            o_pixel(*x, *y, GLOB score.sound, paint);
            o_pianola((*x - O_XMIN + 1)/ 5, (O_YMAX + 1 - *y) / 5, balken, paint);
        }
      }
      o_move_cross(*x, *y, oldx, oldy);
    }
    inside = oper_mouse(x, y, gedrueckt, 0);
  }while (*gedrueckt && inside);
  o_redraw();
}


