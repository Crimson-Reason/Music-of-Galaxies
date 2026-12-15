/*
 * trafo.c: Transformationsbildschirm
 *
 * $Log:        trafo.c,v $
 * Revision 14.11  92/06/09  03:22:40  marcel
 * First revision with RCS IDs
 *
 */

#ifndef NORCSID
static char rcsid[] = "$Header: /home/marcel/Atari/Presto/RCS/trafo.c,v 14.11 92/06/09 03:22:40 marcel Exp $";
#endif

#include "system.h"

#include "portab.h"
#include "ftools.h"
#include <aes.h>
#include <vdi.h>
#include <string.h>

#include "musik.h"
#include "presto.h"
#include "timemap.h"
#include "update.h"
#include "mdz71.h"
#include "global.h"
#include "proto.h"


#ifdef GERMAN
const char help1[] = "Bild des Mittelpunktes oder";
const char help2[] = "Standardtransformation w\204hlen";
const char help3[] = "Bild der x-Einheit oder";
const char help4[] = "Bild der y-Einheit w\204hlen";
const char help5[] = "";
const char help6[] = "Fixpunkt w\204hlen";
#else
const char help1[] = "Choose image of the center";
const char help2[] = "or standard transform";
const char help3[] = "Choose image of the X unit";
const char help4[] = "Choose image of the Y unit";
const char help5[] = "";
const char help6[] = "Choose fix point";
#endif


void setstr(Aint obj, char *str)
{
  if (PTEXT(GLOB trafo, obj) != str)
  {
    PTEXT(GLOB trafo, obj) = str;
    objc_draw(GLOB trafo, obj, 1, GRECT(GLOB desk));
  }
}

void set_help(Aint tra_flag)
{
  switch (tra_flag)
  {
  case 0x00: setstr(THELP1, help1);
             setstr(THELP2, help2);
             break;
  case 0x10: setstr(THELP1, help3);
             setstr(THELP2, help2);
             break;
  case 0x30: setstr(THELP1, help4);
             setstr(THELP2, help5);
             break;
  case 0x81:
  case 0x82:
  case 0x84:
  case 0x88: setstr(THELP1, help6);
             setstr(THELP2, help5);
             break;
  default:   check_(TRUE, "(set_help) tra_flag falsch: %d", tra_flag);
  }
}


static void draw_trafo(void)
{
  Aint x1, y1, x2, y2, x3, y3;
  Aint xy[4];

  /* Einheitsmatrix nicht darstellen */
  if (GLOB vektor.t0 == 0 && GLOB vektor.t1 == 0 && GLOB matrix.a == 1
   && GLOB matrix.b == 0 && GLOB matrix.c == 0 && GLOB matrix.d == 1)
  return;

  x1 = 5 * mod_71(vektor.t0 + 36) + O_XMIN - 1;
  y1 = O_YMAX - 5 * mod_71(vektor.t1 + 36) + 1;
  x2 = x1 + 5 * matrix.a;
  y2 = y1 - 5 * matrix.b;
  x3 = x1 + 5 * matrix.c;
  y3 = y1 - 5 * matrix.d;

  xy[0] = O_XMIN;
  xy[1] = O_YMIN;
  xy[2] = O_XMAX;
  xy[3] = O_YMAX;
  vs_clip(GLOB vdi_hand, 1, xy);

  /* Pixel mit Clipping zeichnen (k\"onnen bei inverser Trafo ausserhalb sein) */
  big_pixel(x1, y1);
  big_pixel(x2, y2);
  big_pixel(x3, y3);
  fill_trafo(x1, y1, x2, y2, x3, y3);

  vs_clip(GLOB vdi_hand, 0, xy);
}


void fill_trafo(Aint x1, Aint y1, Aint x2, Aint y2, Aint x3, Aint y3)
{
  Aint pxyarray[10], i, j, x, y;

  vswr_mode(GLOB vdi_hand, 2);
  vsf_interior(GLOB vdi_hand, 2);
  vsf_color(GLOB vdi_hand, 1);
  vsl_color(GLOB vdi_hand, 1);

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

  x = -355;
  y = -355;
  for (j = 1; j <= 9; j++)
  {
    for (i = 0; i <= 9; i += 2)
    {
      pxyarray[i  ] += x;
      pxyarray[i+1] += y;
    }
    vswr_mode(GLOB vdi_hand, MD_XOR);
    v_fillarea(GLOB vdi_hand, 5, pxyarray);
    vswr_mode(GLOB vdi_hand, MD_REPLACE);
    v_pline(GLOB vdi_hand, 5, pxyarray);
    if (j % 3)
    {
      x = 355;
      y = 0;
    }
    else
    {
      x = -710;
      y = 355;
    }
  }
  pxyarray[0] = 0;
  pxyarray[1] = 0;
  pxyarray[2] = 639;
  pxyarray[3] = 399;
  vs_clip(GLOB vdi_hand, 1, pxyarray);
  vsf_interior(GLOB vdi_hand, 1);
  vswr_mode(GLOB vdi_hand, 1);
}


void update_matrix(Aint obj)
{
  sprintf(PTEXT(GLOB trafo, TT0), "% 3d", GLOB vektor.t0);
  sprintf(PTEXT(GLOB trafo, TT1), "% 3d", GLOB vektor.t1);
  sprintf(PTEXT(GLOB trafo, TA),  "% 3d", GLOB matrix.a);
  sprintf(PTEXT(GLOB trafo, TB),  "% 3d", GLOB matrix.b);
  sprintf(PTEXT(GLOB trafo, TC),  "% 3d", GLOB matrix.c);
  sprintf(PTEXT(GLOB trafo, TD),  "% 3d", GLOB matrix.d);
  GLOB trafo[TRPERSP].ob_spec.free_string = o_get6popupstr();

  objc_draw(GLOB trafo, obj, MAX_DEPTH, GRECT(GLOB desk));
}


void t_select(Aint obj)
{
  objc_change(GLOB trafo, obj, 0, GRECT(GLOB desk), SELECTED, TRUE);
}


void t_deselect(Aint obj)
{
  objc_change(GLOB trafo, obj, 0, GRECT(GLOB desk), NORMAL, TRUE);
}


void set_spiegel(Aint obj)
{
  if (!(GLOB trafo[obj].ob_state & SELECTED))
  {
    t_deselect(TSPGEG);
    t_deselect(TSPDIAG);
    t_deselect(TSPHORI);
    t_deselect(TSPVERT);
    t_select(obj);

    switch (obj)
    {
    case TSPHORI: GLOB spiegel = 1; break;
    case TSPVERT: GLOB spiegel = 2; break;
    case TSPDIAG: GLOB spiegel = 3; break;
    case TSPGEG:  GLOB spiegel = 4; break;
    }
  }
}


void set_scherung(Aint obj)
{
  if (!(GLOB trafo[obj].ob_state & SELECTED))
  {
    t_deselect(TSCUP);
    t_deselect(TSCDN);
    t_deselect(TSCRT);
    t_deselect(TSCLT);
    t_select(obj);

    switch (obj)
    {
    case TSCUP: GLOB scherung = 1; break;
    case TSCLT: GLOB scherung = 2; break;
    case TSCRT: GLOB scherung = 3; break;
    case TSCDN: GLOB scherung = 4; break;
    }
  }
}


void set_drehung(Aint obj)
{
  Aint gedrueckt, dum, drehtext;

  do{
    if (obj == TDRMINUS)
      GLOB drehung--;
    else
      GLOB drehung++;
    if (GLOB drehung > 23)
      GLOB drehung = 0;
    if (GLOB drehung < 0)
      GLOB drehung = 23;
    if (GLOB drehung != 0)
      drehtext = GLOB drehung;
    else
      drehtext = 24;
    sprintf(PTEXT(GLOB trafo, TDRTEXT), "%2dx", drehtext);
    objc_draw(GLOB trafo, TDRTEXT, 1, GRECT(GLOB desk));
    evnt_timer(100, 0);
    graf_mkstate(&dum, &dum, &gedrueckt, &dum);
  }while (gedrueckt & 0x01);
}


void set_streckung(Aint obj)
{
  Aint gedrueckt, dum;

  do{
    if (obj == TSTMINUS)
      GLOB streck--;
    else
      GLOB streck++;
    if (GLOB streck > 35)
      GLOB streck = 2;
    if (GLOB streck < 2)
      GLOB streck = 35;
    sprintf(PTEXT(GLOB trafo, TSTTEXT), "%2dx", GLOB streck);
    objc_draw(GLOB trafo, TSTTEXT, 1, GRECT(GLOB desk));
    evnt_timer(100, 0);
    graf_mkstate(&dum, &dum, &gedrueckt, &dum);
  }while (gedrueckt & 0x01);
}


void set_achs(Aint obj)
{
  if (!(GLOB trafo[obj].ob_state & SELECTED))
  {
    if (obj == TSTHORI)
    {
      t_deselect(TSTVERT);
      t_select(TSTHORI);
      GLOB strachs = STRECK_X;
    }
    else
    {
      t_deselect(TSTHORI);
      t_select(TSTVERT);
      GLOB strachs = STRECK_Y;
    }
  }
}

static void t_update(void)
{
  v_hide_c(GLOB vdi_hand);
  o_update(GLOB achsenx, GLOB achseny);
  vsl_type(GLOB vdi_hand, DOT);
  pline(O_XMIN, (O_YMIN + O_YMAX)/2, O_XMAX, (O_YMIN + O_YMAX)/2);
  pline((O_XMIN+O_XMAX)/2, O_YMIN, (O_XMIN+O_XMAX)/2, O_YMAX);
  vsl_type(GLOB vdi_hand, SOLID);
  v_show_c(GLOB vdi_hand, 1);
}

Aint trafomator(void)
{
  Aint x, y, x1, y1;
  Aint oldx, oldy, gedrueckt, event, dum, buffer[8];
  Aint obj, clicks, art, ret, key;
  Aint i;
  long nr;
  unsigned Aint tra_flag;

  v_hide_c(GLOB vdi_hand);
  /*
  ** Daf\"ur sorgen, dass kein Men\"u heruntergeklappt ist
  */
  wind_update(BEG_UPDATE);
  wind_update(BEG_MCTRL);
  wind_update(END_UPDATE);
  work_menu(FALSE);
  tra_flag = 0x00;
  PTEXT(GLOB trafo, THELP1) = help1;
  PTEXT(GLOB trafo, THELP2) = help2;
  update_matrix(ROOT);
  show_time(OPEX, 0);
  show_time(OPEH, 0);
  oldx = -1;
  oldy = -1;
#if 0
  for (i=0; i < 2; i++)
  {
    pxyarray[0] = O_XMIN - i;
    pxyarray[1] = O_YMIN - i;
    pxyarray[2] = O_XMAX + i;
    pxyarray[3] = O_YMIN - i;
    pxyarray[4] = O_XMAX + i;
    pxyarray[5] = O_YMAX + i;
    pxyarray[6] = O_XMIN - i;
    pxyarray[7] = O_YMAX + i;
    pxyarray[8] = O_XMIN - i;
    pxyarray[9] = O_YMIN - i;
    v_pline(GLOB vdi_hand, 5, pxyarray);
  }
#endif
  objc_draw(GLOB klavier, ROOT, MAX_DEPTH, GRECT(GLOB desk));
  t_update();
  draw_trafo();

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
        obj = objc_find(GLOB trafo, ROOT, MAX_DEPTH, x, y);

        switch (obj)
        {
        case TRPERSP:
          o_6popup(GLOB trafo, TRPERSP, GLOB opscore, OPOPUP);
          break;
        case TOPSCORE:
          return 10;
        case TNEUWAHL:
          blink(GLOB trafo, TNEUWAHL);
          t_update();
          tra_flag = 0x00;
          break;
        case TRTPOPUP:
          i = update_trafo_popup(GLOB trafo, TRTPOPUP, 0, 4, GLOB opscore, TOPOPUP);
          if (i != -1)
          {
            set_trafo(i - 4);
            update_matrix(TMATRIX);
            t_update();
            draw_trafo();
            tra_flag = 0x00;
          }
          break;
        case TRSPOPUP:
          i = trafo_popup(GLOB trafo, TRSPOPUP, 5, 0);
          if (i != -1)
          {
            trafos[i+1].m = matrix;
            trafos[i+1].v = vektor;
          }
          break;
        case TINVERS:
          GLOB reverse = !GLOB reverse;
          objc_change(GLOB trafo, TINVERS, 0, GRECT(GLOB desk),
                      GLOB reverse ? SELECTED : NORMAL, 1);
          break;
        case TSPGEG:
        case TSPDIAG:
        case TSPHORI:
        case TSPVERT:
          set_spiegel(obj);
          break;
        case TDRMINUS:
        case TDRPLUS:
          set_drehung(obj);
          break;
        case TSCUP:
        case TSCDN:
        case TSCRT:
        case TSCLT:
          set_scherung(obj);
          break;
        case TSTMINUS:
        case TSTPLUS:
          set_streckung(obj);
          break;
        case TSTVERT:
        case TSTHORI:
          set_achs(obj);
          break;
        case TSPIEGEL:
          if (tra_flag == 0x00)
          {
            blink(GLOB trafo, TSPIEGEL);
            t_update();
            tra_flag = 0x81;
            art = TSPIEGEL;
            nr = GLOB spiegel;
          }
          if (tra_flag == 0x10)
          {
            blink(GLOB trafo, TSPIEGEL);
            art = TSPIEGEL;
            nr = GLOB spiegel;
            set_matrix(2, GLOB reverse, GLOB t0, GLOB t1, art, nr);
            tra_flag = 0x00;
          }
          break;
        case TDREHUNG:
          if (tra_flag == 0x00)
          {
            blink(GLOB trafo, TDREHUNG);
            t_update();
            tra_flag = 0x82;
            art = TDREHUNG;
            nr = GLOB drehung;
          }
          if (tra_flag == 0x10)
          {
            blink(GLOB trafo, TDREHUNG);
            art = TDREHUNG;
            nr = GLOB drehung;
            set_matrix(2, GLOB reverse, GLOB t0, GLOB t1, art, nr);
            tra_flag = 0x00;
          }
          break;
        case TSCHER:
          if (tra_flag == 0x00)
          {
            blink(GLOB trafo, TSCHER);
            t_update();
            tra_flag = 0x84;
            art = TSCHER;
            nr = GLOB scherung;
          }
          if (tra_flag == 0x10)
          {
            blink(GLOB trafo, TSCHER);
            art = TSCHER;
            nr = GLOB scherung;
            set_matrix(2, GLOB reverse, GLOB t0, GLOB t1, art, nr);
            tra_flag = 0x00;
          }
          break;
        case TSTRECK:
          if (tra_flag == 0x00)
          {
            blink(GLOB trafo, TSTRECK);
            t_update();
            tra_flag = 0x88;
            art = GLOB strachs;
            nr = GLOB streck;
          }
          if (tra_flag == 0x10)
          {
            blink(GLOB trafo, TSTRECK);
            art = GLOB strachs;
            nr = GLOB streck;
            set_matrix(2, GLOB reverse, GLOB t0, GLOB t1, art, nr);
            tra_flag = 0x00;
          }
          break;
        }
        set_help(tra_flag);
        left_release();
      }
      else
        if (event & MU_MESAG)
          if (buffer[0] == MN_SELECTED)
          {
            menu_tnormal(GLOB menutree, buffer[3], 1);
            ret = o_menu(buffer[4], 11);
            if (ret != 11)
              return ret;
          }
      /*
      ** Daf\"ur sorgen, dass kein Men\"u heruntergeklappt ist
      */
      wind_update(BEG_MCTRL);
      v_hide_c(GLOB vdi_hand);
    }
    else
    {
      if (gedrueckt & 0x01)
      {
        o_cross(oldx, oldy);
        switch (tra_flag)
        {
        case 0x00:
          tra_flag = 0x10;
          t_update();
          GLOB t0 = (x - O_XMIN + 1) / 5;
          GLOB t1 = (O_YMAX + 1 - y) / 5;
          big_pixel(x, y);
          break;
        case 0x10:
          tra_flag = 0x30;
          m.a = (x - O_XMIN + 1) / 5 - GLOB t0;
          m.b = (O_YMAX + 1 - y) / 5 - GLOB t1;
          big_pixel(x, y);
          pline(GLOB t0*5 + O_XMIN - 1, O_YMAX + 1 - GLOB t1*5, x, y);
          break;
        case 0x30:
#ifndef JUNIOR
          m.c = (x - O_XMIN + 1) / 5 - GLOB t0;
          m.d = (O_YMAX + 1 - y) / 5 - GLOB t1;
          big_pixel(x, y);
          x1 = GLOB t0*5 + O_XMIN - 1;
          y1 = O_YMAX + 1 - GLOB t1*5;
          pline(x1, y1, x, y);
          fill_trafo(x1, y1, x1 + 5*m.a, y1 - 5*m.b, x1 + 5*m.c, y1-5*m.d);
          set_matrix(1, GLOB reverse, GLOB t0, GLOB t1, 0, (long) &m);
#else
          update_matrix(TMATRIX);
          t_update();
          draw_trafo();
#endif /*JUNIOR*/
          tra_flag = 0x00;
          break;
        case 0x81:
        case 0x82:
        case 0x84:
        case 0x88:
          GLOB t0 = (x - O_XMIN + 1) / 5;
          GLOB t1 = (O_YMAX + 1 - y) / 5;
          tra_flag = 0x00;
          big_pixel(x, y);
          set_matrix(3, GLOB reverse, GLOB t0, GLOB t1, art, nr);
          break;
        }
        o_cross(oldx, oldy);
        set_help(tra_flag);
        left_release();
      }
      else
        o_move_cross(x, y, &oldx, &oldy);
    }
  } while (1);
}

