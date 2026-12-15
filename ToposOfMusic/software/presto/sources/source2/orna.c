/*
 * ORNA.C - Ornamator
 *
 * $Log:	orna.c,v $
 * Revision 14.11  92/06/09  03:22:31  marcel
 * First revision with RCS IDs
 * 
 */

#ifndef	NORCSID
static char rcsid[] = "$Header: /home/marcel/Atari/Presto/RCS/orna.c,v 14.11 92/06/09 03:22:31 marcel Exp $";
#endif

#include "system.h"

#include "musik.h"
#include "presto.h"

#include "portab.h"
#include <aes.h>
#include <vdi.h>
#include <stdlib.h>
#include "ftools.h"
#include <string.h>
#include "global.h"
#include "proto.h"

#include "timemap.h"
#include "update.h"
#include "mdz71.h"


void fill_orna(Aint x1, Aint y1, Aint x2, Aint y2, Aint x3, Aint y3)
{
  Aint pxyarray[10];

  vswr_mode(GLOB vdi_hand, 2);
  vsf_interior(GLOB vdi_hand, 2);
  vsf_color(GLOB vdi_hand, 1);

  pxyarray[0] = O_XMIN;
  pxyarray[1] = O_YMIN;
  pxyarray[2] = O_XMAX;
  pxyarray[3] = O_YMAX;
  vs_clip(GLOB vdi_hand, 1, pxyarray);

  pxyarray[0] = x1;
  pxyarray[1] = y1;
  pxyarray[2] = x2;
  pxyarray[3] = y2;
  pxyarray[4] = x2 + x3 - x1;
  pxyarray[5] = y2 + y3 - y1;
  pxyarray[6] = x3;
  pxyarray[7] = y3;
  pxyarray[8] = x1;
  pxyarray[9] = y1;

  v_fillarea(GLOB vdi_hand, 5, pxyarray);

  pxyarray[0] = 0;
  pxyarray[1] = 0;
  pxyarray[2] = 639;
  pxyarray[3] = 399;
  vs_clip(GLOB vdi_hand, 0, pxyarray);
  vsf_interior(GLOB vdi_hand, 1);
  vswr_mode(GLOB vdi_hand, 1);
}


static void orna_draw(void)
{
  Aint x1, y1, x2, y2, x3, y3;
  Aint xy[4];

  xy[0] = O_XMIN;
  xy[1] = O_YMIN;
  xy[2] = O_XMAX;
  xy[3] = O_YMAX;
  vs_clip(GLOB vdi_hand, 1, xy);

  x1 = (GLOB netz.start.t0 - GLOB oper.time)*5 + O_XMIN - 1;
  y1 = O_YMAX + 1 - GLOB netz.start.t1*5;
  x2 = x1 + 5*GLOB netz.v1.t0;
  y2 = y1 - 5*GLOB netz.v1.t1;
  x3 = x1 + 5*GLOB netz.v2.t0;
  y3 = y1 - 5*GLOB netz.v2.t1;

  /* Alle fallen durch! */
  switch (GLOB netz.defined)
  {
  case 3:	fill_orna(x1, y1, x2, y2, x3, y3);	/* Setzt Clipping zur\"uck */
		vs_clip(GLOB vdi_hand, 1, xy);
		pline(x1, y1, x3, y3);
		big_pixel(x3, y3);
  case 2:	pline(x1, y1, x2, y2);
		big_pixel(x2, y2);
  case 1:	big_pixel(x1, y1);
  }
  vs_clip(GLOB vdi_hand, 0, xy);
}


void set4(char *s, Aint val)
{
  if (val > 9999 || val < -999)
    strcpy(s, "****");
  else
    sprintf(s, "%4d", val);
}

void update_orna()
{
  set4(PTMPLT(GLOB orna, HT0), GLOB netz.v1.t0);
  set4(PTMPLT(GLOB orna, HT1), GLOB netz.v1.t1);
  set4(PTMPLT(GLOB orna, VT0), GLOB netz.v2.t0);
  set4(PTMPLT(GLOB orna, VT1), GLOB netz.v2.t1);
  sprintf(PTEXT(GLOB orna, HGELT1), "%6d", GLOB netz.v1_min);
  sprintf(PTEXT(GLOB orna, HGELT2), "%6d", GLOB netz.v1_max);
  sprintf(PTEXT(GLOB orna, VGELT1), "%6d", GLOB netz.v2_min);
  sprintf(PTEXT(GLOB orna, VGELT2), "%6d", GLOB netz.v2_max);
  GLOB orna[ORPERSP].ob_spec.free_string = o_get3popupstr();

  objc_draw(GLOB orna, ROOT, MAX_DEPTH, GRECT(GLOB desk));
}


Aint ornamator(void)
{
#ifndef JUNIOR
  Aint x, y, ret;
  Aint oldx, oldy, gedrueckt, event, buffer[8], key;
  Aint obj, clicks, offset;
  Aint h, dum;
  TAKT_EVENT *tae;

  v_hide_c(GLOB vdi_hand);
  /*
  ** Daf\"ur sorgen, dass kein Men\"u heruntergeklappt ist
  */
  wind_update(BEG_UPDATE);
  wind_update(BEG_MCTRL);
  wind_update(END_UPDATE);
  work_menu(FALSE);
  set_prozent_edit(GLOB orna, ORNQ2);
  set_takt_edit(GLOB orna, ORNQ3);
  update_orna();
  show_time(OPEX, 0);
  show_time(OPEH, 0);
  oldx = -1;
  oldy = -1;
  objc_draw(GLOB klavier, ROOT, MAX_DEPTH, GRECT(GLOB desk));
  o_update(EINSATZZEIT, GLOB grachse);
  orna_draw();
  do{
    if (!oper_mouse(&x, &y, &gedrueckt, 0))
    {
      if (oldx >= 0)
      {
        o_cross(oldx, oldy);
        oldx = oldy = -1;
      }
      v_show_c(GLOB vdi_hand, 0);
      wind_update(END_MCTRL);
      left_release();
      save_desk();
      do{
        my_wind_reset();
        event = evnt_multi(MU_BUTTON|MU_M1|MU_MESAG|MU_KEYBD, 2, 1, 1,
                0, O_XMIN+1, O_YMIN+1, O_XMAX-O_XMIN+1, O_YMAX-O_YMIN+1,
                0, 0, 0, 0, 0,
                buffer, 0, 0,
                &x, &y, &gedrueckt, &dum, &key, &clicks);
        event = hndl_key(event, &key, buffer);
        if (event & MU_MESAG && buffer[0] == MN_SELECTED)
          menu_tnormal(GLOB menutree, buffer[3], 1);
      }while (wind_topped(event));
      if (event & MU_BUTTON)
      {
        obj = objc_find(GLOB orna, ROOT, MAX_DEPTH, x, y);

        switch (obj)
        {
        case OLOC:
	  GLOB oper_obj = BOPER;
          return 10;
        case ORPERSP:
          if (o_3popup(GLOB orna, obj, GLOB graphinp, GVIEW))
          {
            o_update(EINSATZZEIT, GLOB grachse);
            orna_draw();
          }
          break;
        case OSGRID:
          if (clicks == 2)
            edit_motiv_names();
          else
          {
            if (get_netz_popup(GLOB orna, obj, 7))
            {
              o_update(EINSATZZEIT, GLOB grachse);
              orna_draw();
              update_orna();
            }
          }
          break;
        case OSMOTIF:
          if (clicks == 2)
            edit_motiv_names();
          else
          {
            if (get_motiv_popup(GLOB orna, obj, 7))
            {
              if (motiv_is_local(&GLOB motiv))
              {
                copy_motiv(&GLOB motiv, &GLOB oper);
                o_update(EINSATZZEIT, GLOB grachse);
                orna_draw();
              }
              else
                form_alert(1, "[1][|Cannot display block motif! ][Cancel]");
            }
          }
          break;
        case OPGRID:
          if (clicks == 2)
            edit_motiv_names();
          else
            put_netz_popup(GLOB orna, obj, 7);
          break;
        case OPMOTIF:
          if (clicks == 2)
            edit_motiv_names();
          else
          {
            copy_motiv(&GLOB oper, &GLOB motiv);
            put_motiv_popup(GLOB orna, obj, 7, 0, 0);
          }
          break;
        case HGELT1:
        case HGELT2:
        case VGELT1:
        case VGELT2:
          h = editone(GLOB orna, obj);
          if (h > 11360)
            h = 11360;
          if (h < -11360)
            h = -11360;
          switch (obj)
          {
          case HGELT1: if (h > GLOB netz.v1_max)
                         h = GLOB netz.v1_max;
                       GLOB netz.v1_min = h;
                       break;
          case HGELT2: if (h < GLOB netz.v1_min)
                         h = GLOB netz.v1_min;
                       GLOB netz.v1_max = h;
                       break;
          case VGELT1: if (h > GLOB netz.v2_max)
                         h = GLOB netz.v2_max;
                       GLOB netz.v2_min = h;
                       break;
          case VGELT2: if (h < GLOB netz.v2_min)
                         h = GLOB netz.v2_min;
                       GLOB netz.v2_max = h;
                       break;
          }
          sprintf(PTEXT(GLOB orna, obj), "%d", h);
          objc_draw(GLOB orna, obj, 0, GRECT(GLOB desk));
          break;
        case ORNQ2:
          get_prozent_edit(GLOB orna, obj);
          break;
        case ORNQ3:
          if (get_takt_edit(GLOB orna, obj))
          {
            tae = get_takt(GLOB anfang == 0 ? score_time() : GLOB anfang);
            offset = (int)(((long)tae->nenner * tae->aufloesung * GLOB om_zaehler)
                   / (long)GLOB om_nenner);
            if (offset > 1)
            {
              /* Dauer aktivieren */
              o_3popup_nopopup(GLOB orna, ORPERSP, GLOB graphinp, GVIEW, 1);
              clear_oper();
              if (GLOB anfang != 0)
                GLOB oper.time = GLOB anfang;
              else
                GLOB oper.time = score_time();
              o_edit(EINSATZZEIT, GLOB grachse, 1, offset,
                     GLOB score.sound, 1);
              copy_motiv(&GLOB oper, &GLOB motiv);
	      GLOB netz.v1.t0 = 0;
	      GLOB netz.v1.t1 = offset;
	      GLOB netz.v2.t0 = offset;
	      GLOB netz.v2.t1 = 0;
	      GLOB netz.v1_min = 0;
	      GLOB netz.v2_min = 0;
	      GLOB netz.v1_max = 71 / offset;
	      GLOB netz.v2_max = (GLOB anfang == 0 ? 567 : GLOB ende - GLOB anfang)
	                         / offset;
	      update_range();
              o_update(EINSATZZEIT, GLOB grachse);
              orna_draw();
            }
          }
          break;
        case ONOTE:
          if (get_note_popup(GLOB orna, obj, 9))
          {
            set_scale(FALSE);
            update_range();
            o_update(EINSATZZEIT, GLOB grachse);
            orna_draw();
          }
          break;
        case OTONART:
          if (get_tonart_popup(GLOB orna, obj, 9))
          {
            set_scale(FALSE);
            update_range();
            o_update(EINSATZZEIT, GLOB grachse);
            orna_draw();
          }
          break;
        } /* end switch */
      }
      else
        if (event & MU_MESAG)
          if (buffer[0] == MN_SELECTED)
          {
            menu_tnormal(GLOB menutree, buffer[3], 1);
            ret = o_menu(buffer[4], 12);
            if (ret != 12)
              return ret;
          }
      /*
      ** Daf\"ur sorgen, dass kein Men\"u heruntergeklappt ist
      */
      wind_update(BEG_UPDATE);
      save_sprite(FORMULAR, GRECT(desk));
      wind_update(BEG_MCTRL);
      wind_update(END_UPDATE);
      v_hide_c(GLOB vdi_hand);
    }
    else
    {
      if (gedrueckt & 0x01)
      {
        o_cross(oldx, oldy);
        switch (GLOB netz.defined)
        {
        case 3:
          /* Bestehendes Ornament zuerst l\"oschen */
          o_update(EINSATZZEIT, GLOB grachse);
          /* F\"allt durch! */
        case 0:
          GLOB netz.defined = 1;
          GLOB netz.start.t0 = (x - O_XMIN + 1) / 5 + GLOB oper.time;
          GLOB netz.start.t1 = (O_YMAX + 1 - y) / 5;
          orna_draw();
          break;
        case 1:
          GLOB netz.defined = 2;
          GLOB netz.v1.t0 = (x - O_XMIN + 1) / 5 - (GLOB netz.start.t0 - GLOB oper.time);
          GLOB netz.v1.t1 = (O_YMAX + 1 - y) / 5 - GLOB netz.start.t1;
          update_orna();
          orna_draw();
          break;
        case 2:
          GLOB netz.defined = 3;
          GLOB netz.v2.t0 = (x - O_XMIN + 1) / 5 - (GLOB netz.start.t0 - GLOB oper.time);
          GLOB netz.v2.t1 = (O_YMAX + 1 - y) / 5 - GLOB netz.start.t1;
          update_orna();
          orna_draw();
          break;
        }
        left_release();
        o_cross(oldx, oldy);
      }
      else
      {
        GLOB is_orna = 1;
        o_move_cross(x, y, &oldx, &oldy);
        GLOB is_orna = 0;
      }
    }
  }while (1);
#else
  return 2;
#endif /*JUNIOR*/
}

