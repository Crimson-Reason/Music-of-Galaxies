/*
 * graphinp.c: Der Hauptschirm und seine Verwaltung
 *
 * $Log: graphinp.c,v $
 * Revision 14.11  92/06/09  03:21:59  marcel
 * First revision with RCS IDs
 *
 */

#ifndef  NORCSID
static char rcsid[] = "$Header: /home/marcel/Atari/Presto/RCS/graphinp.c,v 14.11 92/06/09 03:21:59 marcel Exp $";
#endif

#include "system.h"

#include "presto.h"
#include "update.h"
#include "musik.h"
#include "mdz71.h"

#include <aes.h>
#include <tos.h>
#include <vdi.h>
#include <string.h>
#include <stdio.h>
#include <stddef.h>

#include "global.h"
#include "proto.h"


/* Nur fuer GRAPHINP.C:blk_menu() */
#ifdef JUNIOR
#define J 1
#else
#define J 0
#endif
#ifdef DEMO
#define D 1
#else
#define D 0
#endif


#ifdef TEMP_AWAY
static const char blockname[2] = " B"; /* Buchstaben f\"ur PLAYBLK */
#endif

Aint score_time(void)
{
  return mouse_time(GLOB sprit2_x);
}

Aint mouse_time(Aint mx)
{
  if (GLOB sprit1_x == XMAX_SL1)
    return 10792 - 37 + mx;
  else
    return 20 * GLOB sprit1_x - 20 * 38 - 37 + mx;
}


Aint scale_time(void)
{
  if (GLOB sprit1_x == XMAX_SL1)
    return 10793;
  else
    return (GLOB sprit1_x - 38) * 20 + 1;
}

Aint set_slider(Aint time)
{
  check(time < 1 || time > 11360, "(set_time) time falsch (%d)", time);
  
  /* Zuerst groben Slider (globale Score) positionieren */
  /* zu weit rechts? */
  while (time < scale_time())
  {
    /* Wir springen in Schritten zu 5*71 */
    /* (muss weniger als eine Scorebreite sein!) */
    GLOB sprit1_x -= 5;
    if (GLOB sprit1_x < 38)
    {
      GLOB sprit1_x = 38;
      Bconout(2, 7);
    }
  }
  
  /* zu weit links? */
  while (time > scale_time() + 568 - 71)
  {
    /* Wir springen in Schritten zu 5*71 */
    /* (muss weniger als eine Scorebreite sein!) */
    GLOB sprit1_x += 5;
    if (GLOB sprit1_x > XMAX_SL1)
    {
      GLOB sprit1_x = XMAX_SL1;
      Bconout(2, 7);
    }
  }
  
  /* Nun noch Scoreslider justieren */
  GLOB sprit2_x += time - score_time();

  /* Maussensitive Bereiche nachfahren */
  GLOB graphinp[BTIMESCA].ob_x = GLOB sprit1_x - PFEIL1_OFFSET;
  GLOB graphinp[BSCORE].ob_x = GLOB graphinp[BOX2].ob_x =
    GLOB sprit2_x - PFEIL2_OFFSET;
  
  return 0;
}

Aint frage_reset(void)
{
#ifdef GERMAN
  if (form_alert(1, "[3][|Programm verlassen?][Ende| Zur\201ck ]") == 1)
#else
  if (form_alert(1, "[3][|Do you really want |to quit?][Quit| Cancel ]") == 1)
#endif
    return 6;
  else
    return 0;
}

void blk_menu(Aint ena)
{
  menu_ienable(GLOB menutree, DSAVEB,   !D && ena);
  menu_ienable(GLOB menutree, DSAVEM,   !D && ena);
  menu_ienable(GLOB menutree, DPRINT,   !D && ena);
  menu_ienable(GLOB menutree, BLOESCHM, ena);
  menu_ienable(GLOB menutree, BVERSCH,  ena);
  menu_ienable(GLOB menutree, BKOPIERE, ena);
  menu_ienable(GLOB menutree, BVEREIN,  ena);
  menu_ienable(GLOB menutree, BENTFERN, ena);
  menu_ienable(GLOB menutree, BLOESCH,  ena);
  menu_ienable(GLOB menutree, BLOESCHT, ena);
  menu_ienable(GLOB menutree, STRANSP,  ena);
  menu_ienable(GLOB menutree, SUMKEHR,  ena);
  menu_ienable(GLOB menutree, SKREBS,   ena);
  menu_ienable(GLOB menutree, STRANSPT, ena);
  menu_ienable(GLOB menutree, SDEHNT,   ena);
  menu_ienable(GLOB menutree, OSCHNITT, !J && ena);
  menu_ienable(GLOB menutree, OVEREIN,  !J && ena);
  menu_ienable(GLOB menutree, OALTER,   !J && ena);
  menu_ienable(GLOB menutree, OBLOCK,   !J && ena);

  menu_ienable(GLOB menutree, BSPLITT,	!J && ena);
/*
  menu_ienable(GLOB menutree, BSPLITT,	ena && mt_may_split());
  menu_ienable(GLOB menutree, BJOINT,	ena && mt_may_join());
*/
#ifdef JUNIOR
  menu_ienable(GLOB menutree, BJOINT,	FALSE);
  menu_ienable(GLOB menutree, DLOADT,	FALSE);
  menu_ienable(GLOB menutree, DLOADO,	FALSE);
  menu_ienable(GLOB menutree, DSAVET,	FALSE);
  menu_ienable(GLOB menutree, DSAVEO,	FALSE);
  menu_ienable(GLOB menutree, OORNA,	FALSE);
  menu_ienable(GLOB menutree, OZEIGEN,	FALSE);
  menu_ienable(GLOB menutree, OLOKAL,	FALSE);
#endif
#ifdef DEMO
  menu_ienable(GLOB menutree, DLOADT,	FALSE);
  menu_ienable(GLOB menutree, DLOADO,	FALSE);
  menu_ienable(GLOB menutree, DSAVE,	FALSE);
  menu_ienable(GLOB menutree, DSAVET,	FALSE);
  menu_ienable(GLOB menutree, DSAVEO,	FALSE);
#endif
}


void work_menu(Aint ena)
{
  blk_menu(ena && GLOB anfang != 0);
  menu_ienable(GLOB menutree, DNEW,     ena);
  menu_ienable(GLOB menutree, DLOAD,    ena);
  menu_ienable(GLOB menutree, D2LOAD,   ena);
  menu_ienable(GLOB menutree, DLOADM,   ena);
  menu_ienable(GLOB menutree, DSAVE,    ena);
  menu_ienable(GLOB menutree, BANFANG,  ena);
  menu_ienable(GLOB menutree, BENDE,    ena);
  menu_ienable(GLOB menutree, IRECORD,  ena);
  menu_ienable(GLOB menutree, ISMPTE,   ena);
  menu_ienable(GLOB menutree, OLOKAL,   ena);
  menu_ienable(GLOB menutree, BHIERAR,  ena);
}


void metro_menu(void)
{
  menu_icheck(GLOB menutree, IMETRO, GLOB score.metronom);
  GLOB graphinp[METRO].ob_state = GLOB score.metronom;
  GLOB opscore[OMETRO].ob_state = GLOB score.metronom;
  GLOB keybinp[KMETRO].ob_state = GLOB score.metronom;
}

#ifdef TEMP_AWAY
void blk_graphinp(Aint ena)
{
  OBSPEC *ob;

  ob = (OBSPEC *)&GLOB graphinp[PLAYBLK].ob_spec;
  if (ob->obspec.character != blockname[ena])
  {
    ob->obspec.character = blockname[ena];
    objc_draw(GLOB graphinp, PLAYBLK, 0, GRECT(GLOB desk));
  }
}
#endif

char *b_def_name(Aint obj)
{
  switch(obj)
  {
  case BSCORE: return "SCORE";
  case BREGA:  return "REGISTER A";
  case BREGB:  return "REGISTER B";
  case BREGC:  return "REGISTER C";
  case BREGD:  return "REGISTER D";
  case BREGE:  return "REGISTER E";
  case BREGF:  return "REGISTER F";
#ifdef GERMAN
  case BOPER:  return "LOKALE SCORE";
#else
  case BOPER:  return "LOCAL SCORE";
#endif
  default:     return "<< ERROR >>";
  }
}


static char *ms_ptr(OBJECT *t, Aint o)
{
  if (t[o].ob_type == G_USERDEF)
    return ((TEDINFO *)t[o].ob_spec.userblk->ub_parm)->te_ptext;
  else
    return PTEXT(t, o);
}


void move_score(Aint von, Aint nach, Aint time)
{
  Aint meng_op;

  strcpy(ms_ptr(GLOB copytree, CVON),  b_def_name(von));
  strcpy(ms_ptr(GLOB copytree, CNACH), b_def_name(nach));
  meng_op = formular(GLOB copytree);
  if (meng_op != ABBRUCH && meng_op > 0)
  {
    save4undo(nach);
    b_move(von, nach, meng_op, time);
    b_update(nach, scale_time());
    if (nach == BSCORE)
      p_update(scale_time());
  }
  check_all();
}

static Aint on2off(Aint obj)
{
  switch (obj)
  {
  case PLAYSC:	return STOPSC;
  case PLAYGL:	return STOPSC;
  case PLAYBL:	return STOPSC;
  case PLAYA:	return STOPA;
  case PLAYB:	return STOPB;
  case PLAYC:	return STOPC;
  case PLAYD:	return STOPD;
  case PLAYE:	return STOPE;
  case PLAYF:	return STOPF;
  case PLAYOP:	return STOPOP;
  default:	return -1;
  }
}

void s_play(Aint obj, Aint offobj)
{
  Aint pl_obj, diff, time;

  diff = 0;
  time = score_time();
  switch(obj)
  {
  case PLAYSC: pl_obj = BSCORE;
               diff = 568 + 37 - GLOB sprit2_x;
               /* Falls Block bis ans Ende geht... */
               if (time + diff > 11359)
                 diff = 11359 - time;
               break;
  case PLAYBL: pl_obj = BSCORE;
               if (GLOB anfang == 0)
                 return;
               else
               {
                 time = GLOB anfang;
                 diff = GLOB ende - GLOB anfang;
               }
               /* Falls Block bis ans Ende geht... */
               if (time + diff > 11359)
                 diff = 11359 - time;
               break;
  case PLAYA:  pl_obj = BREGA;
               break;
  case PLAYB:  pl_obj = BREGB;
               break;
  case PLAYC:  pl_obj = BREGC;
               break;
  case PLAYD:  pl_obj = BREGD;
               break;
  case PLAYE:  pl_obj = BREGE;
               break;
  case PLAYF:  pl_obj = BREGF;
               break;
  case PLAYOP: pl_obj = BOPER;
               break;
  case PLAYGL: pl_obj = BTIMESCA;
               time = scale_time();
               break;
  default:     check_(1,"s_play: invalid obj %d", obj);
#pragma warn -rch
               /* when compiling with debugging enabled, this break
                * is really unreachable
                */
               break;
#pragma warn .rch
  }
  /* Buttons wechseln */
  objc_change(GLOB graphinp, obj, 0, GRECT(GLOB desk), SELECTED, TRUE);
  if (offobj > 0 && !(GLOB graphinp[offobj].ob_flags & HIDETREE))
    objc_change(GLOB graphinp, offobj, 0, GRECT(GLOB desk), NORMAL, TRUE);
  b_play(pl_obj, time, diff, 1, 0);
  if (offobj > 0 && !(GLOB graphinp[offobj].ob_flags & HIDETREE))
    objc_change(GLOB graphinp, offobj, 0, GRECT(GLOB desk), SELECTED, TRUE);
  objc_change(GLOB graphinp, obj, 0, GRECT(GLOB desk), NORMAL, TRUE);
  show_time(PFEIL2, score_time());
}


Aint b_check(Aint obj, Aint shift)
{
  char enabled[16];
  bool newena = FALSE; /* to make the compiler happy */
  bool valid = FALSE, specfunc = FALSE;
  Aint  i, sound, x, y, gedrueckt, dum;
  GRECT grect;

  for (i = 0; i < 16; i++)
    enabled[i] = GLOB score.enabled[i];
  
  wind_update(BEG_UPDATE);
  gedrueckt = 0x1;
  do{
    objc_xywh(GLOB graphinp, obj, &grect);
    if (gedrueckt & 0x01 && obj > 0 && obj != BICNBOX)
    {
      /* Zuerst die Funktionen der Modifierkeys beachten */
      if (shift & (K_LSHIFT | K_RSHIFT | K_CTRL))
      {
        for (i = 0; i < 16; i++)
        {
          GLOB score.enabled[i] = TRUE;
          objc_change(GLOB graphinp, BICN1 + i, 0, GRECT(GLOB desk), CHECKED, 1);
        }
        if (shift & K_CTRL)
          break; /* Mission beendet */
        specfunc = TRUE;
      }
      else if (shift & K_ALT)
      {
        for (i = 0; i < 16; i++)
        {
          GLOB score.enabled[i] = FALSE;
          /* objc_change geht nicht, also setzen und nachher neuzeichnen */
          GLOB graphinp[BICN1 + i].ob_state = NORMAL;
        }
        objc_draw(GLOB graphinp, BICNBOX, 1, GRECT(GLOB desk));
        specfunc = TRUE;
      }

      sound = b_inst2snd(obj);
      if (!valid)
      {
        newena = !GLOB score.enabled[sound - 1];
        valid  = TRUE;
      }
      if (GLOB score.enabled[sound - 1] != newena)
      {
        GLOB score.enabled[sound - 1] = newena;
        if (!newena)
        {
          /*
          ** objc_change() geht nicht
          */
          GLOB graphinp[obj].ob_state = NORMAL;
          objc_draw(GLOB graphinp, BICNBOX, 1, GRECT(grect));
        }
        else
          objc_change(GLOB graphinp, obj, 0, GRECT(GLOB desk), CHECKED, 1);
      }
    }
    if (gedrueckt == 0)
      valid = FALSE;
    
    evnt_multi(MU_BUTTON|MU_M1,
               1, 0x1, gedrueckt ^ 0x1,
               1, GRECT(grect), 0, 0, 0, 0, 0,
               NULL, 0, 0,
               &x, &y, &gedrueckt, &shift, &dum, &dum);
    obj = objc_find(GLOB graphinp, BICNBOX, 1, x, y);
  }while (obj >= 0 && !(!gedrueckt && specfunc));
  /* Warten, bis verlassen oder Spezialfunktion ausgeloest und losgelassen */

  wind_update(END_UPDATE);
  /*
  ** Wurde irgendwas ver\"andert?
  */
  for (i = 0; i < 16; i++)
    if (enabled[i] != GLOB score.enabled[i])
      return 1;
  return 0;
}


void set_score_name(const char *name)
{
  char *s;

  s = GLOB graphinp[GNAME].ob_spec.free_string;
  while (*name != '\0' && *name != '.')
    *s++ = *name++;
  *s = '\0';
}


static void reset_realt(void)
{
  if (GLOB anfang != 0)
  {
    t_garcol();
    set_timemap(TRUE, GLOB anfang);
  }
  else
    recalc_timemap(TRUE);
  show_realt(score_time(), TRUE);
}

static void mouse_block(Aint a, Aint e, Aint which)
{
  Aint time = scale_time();
  Aint mx, dum, event;

  v_hide_c(GLOB vdi_hand);
  blk2_draw(time, a, e);
  wind_update(BEG_MCTRL);
  if (which == 1)
    mx = a - time + FORM_X;
  else
    mx = e - time + FORM_X;
  do{
    /* Warten auf loslassen und auf Verlassen des Rechtecks */
    event  = evnt_multi(MU_BUTTON | MU_M1, 1, 0x01, 0x00,
         1, mx, 0, 1, GLOB desk.g_y + GLOB desk.g_h - 1,
         0, 0,0,0,0,
         NULL,
         0, 0,
         &mx, &dum, &dum, &dum, &dum, &dum);
    if (event & MU_M1)
    {
      if (mx < FORM_X)
        mx = FORM_X;
      if (mx > FORM_X + 568)
        mx = FORM_X + 568;

      if (which == 1)
        a = mx - FORM_X + time;
      else
        e = mx - FORM_X + time;
      if (a < e)
        blk2_draw(time, a, e);
      else
        blk2_draw(time, e, a);
    }
  } while (!(event & MU_BUTTON));
  wind_update(END_MCTRL);
  v_show_c(GLOB vdi_hand, 1);
}

static Aint but2reg(Aint obj)
{
  switch (obj)
  {
  case BREGBUTA: return BREGA;
  case BREGBUTB: return BREGB;
  case BREGBUTC: return BREGC;
  case BREGBUTD: return BREGD;
  case BREGBUTE: return BREGE;
  case BREGBUTF: return BREGF;
  default:	 check(TRUE, "(but2reg) Bad obj %d", obj);
  }
}

Aint graphik_input(void)
{
  Aint ret, event, mx, my, buffer[8], button, shift;
  Aint clicks, obj, obj_dann, i, key;
  Aint schiene = ASBEL; /* default, auch damit die Variable fuer Schnitt/Vereinigung initialisiert ist */

  GLOB redraw_graphinp = FALSE;
  v_hide_c(GLOB vdi_hand);
  /*
  ** H\"akchen setzen
  */
  for (i = 0; i < 16; i++)
    if (GLOB score.enabled[i])
      GLOB graphinp[BICN1 + i].ob_state |= CHECKED;
    else
      GLOB graphinp[BICN1 + i].ob_state &= ~CHECKED;

  /*
  ** Daf\"ur sorgen, dass kein Men\"u heruntergeklappt ist
  */
  wind_update(BEG_UPDATE);
  wind_update(BEG_MCTRL);
  wind_update(END_UPDATE);
  work_menu(TRUE);
  blk_menu(GLOB anfang != 0);
  metro_menu();
  reset_realt();
  GLOB graphinp[GVIEW].ob_spec.free_string = o_get3popupstr();
  set_note_popup(GLOB graphinp, NOTE);
  set_tonart_popup(GLOB graphinp, TONART);
  set_prozent_edit(GLOB graphinp, QUANT2);
  set_takt_edit(GLOB graphinp, QUANT3);
  objc_draw(GLOB graphinp, ROOT, MAX_DEPTH, GRECT(GLOB desk));
  show_time(PFEIL1, scale_time());
  show_time(PFEIL2, score_time());
  show_time(TAKT, score_time());
  show_sprite(PFEIL1, GLOB sprit1_x-6, SLIDER1_Y+SLIDER1_H, PFEIL1_W, PFEIL1_H);
  show_sprite(PFEIL2, GLOB sprit2_x-6, SLIDER2_Y+SLIDER2_H, PFEIL2_W, PFEIL2_H);
  b_update(BTIMESCA, 0);
  b_update(BMETRO, scale_time());
  b_update(BSCORE, scale_time());
  p_update(scale_time());
  b_update(BTIMMAPK, scale_time());
  b_update(BREGA, 0);
  b_update(BREGB, 0);
  b_update(BREGC, 0);
  b_update(BREGD, 0);
  b_update(BREGE, 0);
  b_update(BREGF, 0);
  b_update(BOPER, 0);
  wind_update(END_MCTRL);
  graf_mouse(ARROW, NULL);
  v_show_c(GLOB vdi_hand, 1);
  do{
    left_release();
    save_desk();
    do{
      my_wind_reset();
      event = evnt_multi(MU_KEYBD|MU_BUTTON|MU_MESAG, 2, 1, 1, 0,0,0,0,0,0,0,0,0,0,
                         buffer, 0, 0, &mx, &my, &button, &shift, &key, &clicks);
      event = hndl_key(event, &key, buffer);
      if (event & MU_MESAG && buffer[0] == MN_SELECTED)
        menu_tnormal(GLOB menutree, buffer[3], 1);
    }while (wind_topped(event));
    check_all();
    if (event & MU_BUTTON)
    {
      obj = objc_find(GLOB graphinp, ROOT, MAX_DEPTH, mx, my);
      if (clicks == 1)
      {
        switch (obj)
        {
        case BICN1:
        case BICN2:
        case BICN3:
        case BICN4:
        case BICN5:
        case BICN6:
        case BICN7:
        case BICN8:
        case BICN9:
        case BICN10:
        case BICN11:
        case BICN12:
        case BICN13:
        case BICN14:
        case BICN15:
        case BICN16:
          if (b_check(obj, shift))
          {
            v_hide_c(GLOB vdi_hand);
            b_update(BTIMESCA, 0);
            b_update(BSCORE, scale_time());
            b_update(BTIMMAPK, scale_time());
            p_update(scale_time());
            b_update(BREGA, 0);
            b_update(BREGB, 0);
            b_update(BREGC, 0);
            b_update(BREGD, 0);
            b_update(BREGE, 0);
            b_update(BREGF, 0);
            b_update(BOPER, 0);
            v_show_c(GLOB vdi_hand, 1);
          }
          break;
	case METRO:
	  GLOB score.metronom = !GLOB score.metronom;
	  metro_menu();
	  objc_draw(GLOB graphinp, METRO, MAX_DEPTH, GRECT(GLOB desk));
	  break;
	case MSET:
	  set_metronom(score_time());
	  show_time(TAKT, score_time());
          b_update(BMETRO, scale_time());
	  break;
	case MCLEAR:
	  clear_metronom(get_takt(score_time()));
	  show_time(TAKT, score_time());
          b_update(BMETRO, scale_time());
	  break;
        case BTIMESCA: /* Time - scale oben, linke Maustaste noch gedr\"uckt */
          slidebox(PFEIL1, &GLOB sprit1_x);
          GLOB graphinp[BTIMESCA].ob_x = GLOB sprit1_x - PFEIL1_OFFSET;
          v_hide_c(GLOB vdi_hand);
          show_time(PFEIL2, score_time());
          show_time(TAKT, score_time());
          b_update(BMETRO, scale_time());
          b_update(BSCORE, scale_time());
          b_update(BTIMMAPK, scale_time());
          p_update(scale_time());
          v_show_c(GLOB vdi_hand, 0);
          break;
        case BMYSCORE:
          if (shift & (K_LSHIFT | K_RSHIFT) && GLOB anfang != 0)
          {
            /* Bestehenden Block anpassen */
            if (mx - FORM_X + scale_time() < (GLOB anfang + GLOB ende) / 2)
              mouse_block(mx - FORM_X + scale_time(), GLOB ende, 1);
            else
              mouse_block(GLOB anfang, mx - FORM_X + scale_time(), 2);
          }
          else
          {
            /* Neuen Block aufziehen */
            mouse_block(mx - FORM_X + scale_time(), mx - FORM_X + scale_time(), 1);
          }
          reset_realt();
          break;
        case BOX2:     /* Score unten, linke Maustaste noch gedr\"uckt */
          slidebox(PFEIL2, &GLOB sprit2_x);
          GLOB graphinp[BSCORE].ob_x = GLOB graphinp[BOX2].ob_x = GLOB sprit2_x - PFEIL2_OFFSET;
          break;
        case BSCORE:
          if (shift & (K_LSHIFT | K_RSHIFT | K_ALT | K_CTRL))
          {
            if (GLOB anfang != 0 && shift & (K_LSHIFT | K_RSHIFT))
            {
              /* Bestehenden Block anpassen */
              if (mx - FORM_X + scale_time() < (GLOB anfang + GLOB ende) / 2)
                mouse_block(mx - FORM_X + scale_time(), GLOB ende, 1);
              else
                mouse_block(GLOB anfang, mx - FORM_X + scale_time(), 2);
            }
            else
            {
              /* Neuen Block aufziehen */
              mouse_block(mx - FORM_X + scale_time(), mx - FORM_X + scale_time(), 1);
            }
            reset_realt();
            break;
          }
          /* F\"allt genau dann durch, falls shift nicht gedr\"uckt ist */
        case BREGA:
        case BREGB:
        case BREGC:
        case BREGD:
        case BREGE:
        case BREGF:
        case BOPER:    /* Score oder eines der Register, linke Maustaste noch gedr\"uckt */
          obj_dann = drag(GLOB graphinp, obj);
          if ((obj_dann == BREGA || obj_dann == BREGB
            || obj_dann == BREGC || obj_dann == BREGD
            || obj_dann == BREGE || obj_dann == BREGF
            || obj_dann == BOPER || obj_dann == BSCORE)
            && obj_dann != obj)
          {
            /* ein Objekt wurde in ein anderes gezogen */
            move_score(obj, obj_dann, score_time());
            if (obj_dann == BSCORE)
              b_update(BTIMESCA, 0);
          }
          break;
	case BREGBUTA:
	case BREGBUTB:
	case BREGBUTC:
	case BREGBUTD:
	case BREGBUTE:
	case BREGBUTF:
	  if (reg_time(but2reg(obj)) != 0)
	  {
	    move_score(but2reg(obj), BSCORE, reg_time(but2reg(obj)));
	    b_update(BTIMESCA, 0);
	  }
	  break;
        case GORNA:
          load_motiv(score_time(), 0, 0);
          break;
        case PERFORM:
          /* Zuerst alle Perfs l\"oschen, dann wieder zeichnen */
          p_update(scale_time());
          p_insert(score_time());
          p_update(scale_time());
          break;
        case NOTE:
          get_note_popup(GLOB graphinp, obj, 3);
          break;
        case TONART:
          get_tonart_popup(GLOB graphinp, obj, 8);
          break;
        case QUANT2:
          get_prozent_edit(GLOB graphinp, obj);
          break;
        case QUANT3:
          get_takt_edit(GLOB graphinp, obj);
          break;
        case EZTONART:
          set_scale(FALSE);
          b_update(BOPER, 0);
          break;
        case QUANTL:
        case QUANTR:
        case QUANTU:
        case QUANTD:
        case LOOP:
          if (easy_ornament(obj))
          {
	    b_update(BTIMESCA, 0);
	    b_update(BSCORE, scale_time());
	    p_update(scale_time());
          }
          break;
#ifndef JUNIOR
        case PBM1:
          if (anfang != 0)
            put_motiv_popup(GLOB graphinp, obj, 7, GLOB anfang, GLOB ende);
          else
            form_alert(1, "[1][|No block defined! ][Cancel]");
          break;
        case PBM2:
          if (get_netz_popup(GLOB graphinp, obj, 7) && GLOB zeigen)
          {
            b_update(BSCORE, scale_time());
            p_update(scale_time());
          }
          break;
        case PBM3:
          get_motiv_popup(GLOB graphinp, obj, 7);
          break;
#endif /*JUNIOR*/
        case PLAYGL:
        case PLAYBL:
        case PLAYSC:
        case PLAYA:
        case PLAYB:
        case PLAYC:
        case PLAYD:
        case PLAYE:
        case PLAYF:
        case PLAYOP:   /* Eines der Play - button wurde gedr\"uckt */
          s_play(obj, on2off(obj));
          reset_realt();
          break;
#ifdef TEMP_AWAY
        case PLAYBLK:  /* Das B, welches den aktiven Block repr\"asentiert */
          blk_hide(scale_time());
          reset_realt();
          break;
#endif
        case GVIEW:
          if (o_3popup(GLOB graphinp, GVIEW, GLOB orna, ORPERSP))
          {
            b_update(BSCORE, scale_time());
            p_update(scale_time());
            b_update(BTIMMAPK, scale_time());
            b_update(BREGA, 0);
            b_update(BREGB, 0);
            b_update(BREGC, 0);
            b_update(BREGD, 0);
            b_update(BREGE, 0);
            b_update(BREGF, 0);
            b_update(BOPER, 0);
          }
          break;
        case GMAJOR:
          if (cd_popup_major(TRUE))
            b_update(BTIMMAPK, scale_time());
          break;
        case GMINOR:
          if (cd_popup_minor())
            b_update(BTIMMAPK, scale_time());
          break;
        }
      }
      if (clicks == 2)
      {
        switch (obj)
        {
        case BICN1:
        case BICN2:
        case BICN3:
        case BICN4:
        case BICN5:
        case BICN6:
        case BICN7:
        case BICN8:
        case BICN9:
        case BICN10:
        case BICN11:
        case BICN12:
        case BICN13:
        case BICN14:
        case BICN15:
        case BICN16:
          if (GLOB anfang) /* aktiven Blockinhalt mit neuem Ikon versehen */
          {
            if (form_alert(1,
#ifdef GERMAN
              "[1][|Wollen Sie im ganzen|"
                   "Block alle aktiven|"
                   "Ikonen umwandeln?]"
                   "[Wandeln|Abbruch]") == 1)
#else
              "[1][|Change all active icons |"
                   "whithin the current|"
                   "block?]"
                   "[Change|Cancel]") == 1)
#endif
              blk_remap(scale_time(), GLOB anfang, GLOB ende,
                        b_inst2snd(obj));
          }
          else
          {
            if (form_alert(1,
#ifdef GERMAN
              "[1][|Sollen alle aktiven|"
                   "Ikonen der Globalen Score|"
                   "umgewandelt werden??]"
                   "[Wandeln|Abbruch]") == 1)
#else
              "[1][|Change all active icons |"
                   "of the whole global score?]"
                   "[Change|Cancel]") == 1)
#endif
              blk_remap(scale_time(), 1, 11360, b_inst2snd(obj));
          }
          break;
        case BSCORE:
          /* Netz unvollst\"andig definiert? */
          if (GLOB netz.defined == 1 || GLOB netz.defined == 2)
          {
            /* Lokale Score laden */
            b_move(BSCORE, BOPER, IDEN, score_time());
            p_copy(score_time());
            /* Und ornamator aufrufen */
            return 12;
          }
          /* f\"allt durch! */
        case BREGA:
        case BREGB:
        case BREGC:
        case BREGD:
        case BREGE:
        case BREGF:
        case BOPER:    /* Doppelklick auf ein Objekt mit der linken Maustaste */
          GLOB oper_obj = obj;
          return 10;
        case BTIMMAPK:
          tmap_edit();
          return 2;
        case GORNA:    /* Doppelklick auf Ornamente - Button */
          load_motiv(score_time(), 0, 0);
          break;
        case PERFORM:  /* Doppelklick auf Performance - Button */
          p_insert(score_time());
          b_update(BSCORE, scale_time());
          p_update(scale_time());
          break;
#ifndef JUNIOR
	case PBM1:
	case PBM2:
	case PBM3:
	  edit_motiv_names();
	  break;
#endif /*JUNIOR*/
        }
      }
    }
    if (event & MU_MESAG)
    {
      /* Ein Menubalken wurde angeklickt */
      if (buffer[0] == MN_SELECTED)
      {
        switch (buffer[4])
        {
        case ABOUT:     formular(GLOB copyrite);
                        break;
        case DNEW:      if (form_alert(1,
#ifdef GERMAN
"[3][Diese Operation l\224scht den|bestehenden Score-Inhalt][L\224schen|Abbruch]")
#else
"[3][|This operation deletes |the contents of the |current global score!][Delete|Cancel]")
#endif
                          == 1)
                        {
                          term_score();
                          reinit_score();
#ifdef GERMAN 
                          set_score_name("UNTITLED");
#else 
                          set_score_name("UNTITLED");
#endif 
                          blk_hide(0);
                          return 2;
                        }
                        break;
        case DLOAD:     if (load(0))
                          return 7;
                        else
                          break;
        case D2LOAD:    if (load(score_time()))
                          return 7;
                        else
                          break;
        case DSAVEB:    store(GLOB anfang, GLOB ende);
                        break;
        case DSAVE:     store(0, 0);
        		/* Namen sofort aktualisieren, nicht erst beim
        		 * n„chsten Betreten der Globalen Score
        		 */
        		objc_draw(GLOB graphinp, GNAME, MAX_DEPTH,
        		          GRECT(desk));
                        break;
        case DLOADM:    if (loadmidi(score_time()))
                          return 2;
                        else
                          break;
        case DSAVEM:    if (anfang)
                          storemidi(GLOB anfang, GLOB ende);
                        break;
        case DLOADT:    load_trafo();
                        break;
        case DSAVET:    save_trafo();
                        break;
        case DLOADO:    load_orna();
                        break;
        case DSAVEO:    save_orna();
                        break;
        case DPRINT:	kp_print();
        		break;
        case DDELETE:   delete();
                        break;
        case DQUIT:     ret = frage_reset();
                        if (ret)
                          return ret;
                        break;
#ifndef JUNIOR
        case OALTER:    if (formular(GLOB alterat) != ALTEROK)
        		  break;
        		/* Alterationsrichtung bestimmen */
        		buffer[4] = ALTERO; /* Default */
        		if (GLOB alterat[ALTERL].ob_state & SELECTED)
        		  buffer[4] = ALTERL;
        		if (GLOB alterat[ALTERR].ob_state & SELECTED)
        		  buffer[4] = ALTERR;
        		if (GLOB alterat[ALTERU].ob_state & SELECTED)
        		  buffer[4] = ALTERU;
        		/* Alterationsschiene bestimmen (default bereits gesetzt) */
        		if (GLOB alterat[ASVER].ob_state & SELECTED)
        		  schiene = ASVER;
        		if (GLOB alterat[ASHOR].ob_state & SELECTED)
        		  schiene = ASHOR;
        		if (GLOB alterat[ASDIA].ob_state & SELECTED)
        		  schiene = ASDIA;
        		if (GLOB alterat[ASGDI].ob_state & SELECTED)
        		  schiene = ASGDI;
        		if (GLOB alterat[ASBEL].ob_state & SELECTED)
        		  schiene = ASBEL;
        		/* Faellt durch! */
        case OSCHNITT: 
        case OVEREIN:   ornament(buffer[4], GLOB anfang, GLOB ende, schiene);
                        b_update(BSCORE, scale_time());
                        b_update(BTIMESCA, 0);
                        p_update(scale_time());
                        break;
#endif /*JUNIOR*/
        case BANFANG:   blk_start(scale_time(), score_time());
                        reset_realt();
                        break;
        case BENDE:     blk_end(scale_time(), score_time());
                        show_realt(score_time(), TRUE);
                        break;
        case BLOESCHM:  blk_hide(scale_time());
                        reset_realt();
                        break;
        case BVERSCH:   blk_move(scale_time(), score_time());
                        reset_realt();
                        break;
        case BKOPIERE:  blk_copy(scale_time(), score_time());
                        reset_realt();
                        break;
        case BVEREIN:   blk_merge(scale_time(), score_time());
                        break;
        case BENTFERN:  blk_erase(scale_time());
                        reset_realt();
                        break;
        case BLOESCH:   blk_delete(scale_time());
                        break;
        case BLOESCHT:  switch (GLOB xscore.contstate.major)
        		{
        		case 0:
        		  blk_ltmap(scale_time());
                          reset_realt();
                          break;
                        case 1:
                          break;
                        default:
                          cd_delete_mami(GLOB anfang, GLOB ende,
                                         GLOB xscore.contstate.major,
                                         GLOB xscore.contstate.minor, FALSE);
                          b_update(BTIMMAPK, score_time());
                          break;
                        }
                        break;
        case BSPLITT:   mt_split();
        		b_update(BTIMMAPK, scale_time());
        	        break;
        case BJOINT:    mt_join(score_time());
        		b_update(BTIMMAPK, scale_time());
        	        break;
        case BHIERAR:   mt_hierarchy(score_time());
        	        break;
        case STRANSP:   blk_transpo(scale_time());
                        break;
        case SKREBS:    blk_krebs(scale_time());
                        reset_realt();
                        break;
        case SUMKEHR:   blk_umkehr(scale_time());
                        break;
        case STRANSPT:  blk_ttmap(scale_time());
                        reset_realt();
                        break;
        case SDEHNT:    blk_dtmap(scale_time());
                        reset_realt();
                        break;
        case KOPSCORE:  GLOB oper_obj = BOPER;
                        return 10;
        case KTRAFO:    return 11;
        case KUNDO:     if (glob_undo())
                        {
                          b_update(BTIMESCA, 0);
                          b_update(BSCORE, scale_time());
                          p_update(scale_time());
                          b_update(BREGA, 0);
                          b_update(BREGB, 0);
                          b_update(BREGC, 0);
                          b_update(BREGD, 0);
                          b_update(BREGE, 0);
                          b_update(BREGF, 0);
                          b_update(BOPER, 0);
                        }
                        break;
        case OORNA:     return 12;
        case OZEIGEN:   GLOB zeigen = !GLOB zeigen;
                        menu_icheck(GLOB menutree, OZEIGEN, GLOB zeigen);
                        b_update(BSCORE, scale_time());
                        p_update(scale_time());
                        break;
        case OLOKAL:    load_motiv(score_time(), 0, 0);
                        break;
        case OBLOCK:    load_motiv(score_time(), GLOB anfang, GLOB ende);
                        break;
        case IORCH:     orchester();
                        break;
        case ITRKETTE:  trafo_dial();
                        break;
        case IPLAY:     GLOB autoplay = !GLOB autoplay;
                        menu_icheck(GLOB menutree, IPLAY, GLOB autoplay);
                        break;
        case IMETRO:    if (set_metronom(score_time()))
                        {
                          b_update(BMETRO, scale_time());
                          b_update(BTIMMAPK, scale_time());
                        }
                        metro_menu();
                        objc_draw(GLOB graphinp, METRO, MAX_DEPTH, GRECT(desk));
                        break;
        case ISMPTE:    smpte_dialog();
        	        reset_realt();
        	        break;
        case IRECORD:   return 3;
        case IPIANOLA:  GLOB pianola = !GLOB pianola;
                        menu_icheck(GLOB menutree, IPIANOLA, GLOB pianola);
                        b_update(BSCORE, scale_time());
                        p_update(scale_time());
                        b_update(BREGA, 0);
                        b_update(BREGB, 0);
                        b_update(BREGC, 0);
                        b_update(BREGD, 0);
                        b_update(BREGE, 0);
                        b_update(BREGF, 0);
                        b_update(BOPER, 0);
                        break;
        }
      }
    }
  } while (!GLOB redraw_graphinp);
  return 2;
}

