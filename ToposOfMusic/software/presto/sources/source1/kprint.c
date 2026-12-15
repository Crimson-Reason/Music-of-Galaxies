/*
** Ausdruck fuer Presto 1.5
**
** (c) 1993 Marcel Waldvogel
*/

#ifndef DEMO

#include "system.h"
#include <aes.h>
#include <vdi.h>
#include <tos.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include "mdz71.h"
#include "musik.h"
#include "kmn.h"
#include "presto.h"
#include "global.h"
#include "proto.h"

static Aint kp_handle, kp_fontid;
static Aint kp_y0, kp_x0;
static Aint work_out[57];


/* Low-Level-Drawing im Faktor PRINTER_SCALE (3) */

static Aint kp_bittest(Aint x, Aint y, const MFDB *mfdb)
{
  static const Aint mask[16] =
  {0x8000, 0x4000, 0x2000, 0x1000, 0x0800, 0x0400, 0x0200, 0x0100,
   0x0080, 0x0040, 0x0020, 0x0010, 0x0008, 0x0004, 0x0002, 0x0001};
  
  return ((Aint *)(mfdb->fd_addr))[x / 16 + y * mfdb->fd_wdwidth] & mask[x & 15];
}


static void kp_hline(Aint x1, Aint x2, Aint y)
{
  Aint xy[4];
  
  xy[0] = PRINTER_SCALE*x1 + kp_x0;
  xy[1] = xy[3] = PRINTER_SCALE*y + kp_y0;
  xy[2] = PRINTER_SCALE*x2 + kp_x0 + PRINTER_SCALE - 1;
  v_pline(kp_handle, 2, xy);
}

static void kp_vline(Aint y1, Aint y2, Aint x)
{
  /* Um 90 Grad rotierte kp_hline (mit anderen Offsets!!!) */
  Aint xy[4];
  
  xy[0] = xy[2] = SC_X0 - PRINTER_SCALE*x;
  /* -2, damit die Icons zentriert sind */
  xy[1] = PRINTER_SCALE*(y1-2) + SC_Y0;
  xy[3] = PRINTER_SCALE*(y2-2) + SC_Y0 + PRINTER_SCALE - 1;
  v_pline(kp_handle, 2, xy);
}


void kp_cpyfm(Aint pxy[8], const MFDB *mfdb, bool rotate)
{
  Aint x, y;
  Aint black;

  /* Bitblt auf ein Device, welches moeglicherweise bitblt nicht kennt.
  ** Vergroessert gleichzeitig um einen beliebigen Faktor
  ** und rotiert evt. noch um 90 Grad
  */
  for (y = pxy[1]; y <= pxy[3]; y++)
  {
    black = -1;
    for (x = pxy[0]; x <= pxy[2]; x++)
    {
      /* Auf "Flusswechsel" warten */
      if (black >= 0)
      {
        if (kp_bittest(x, y, mfdb) == 0)
        {
          if (rotate)
            kp_vline(pxy[4] - pxy[0] + black, pxy[4] - pxy[0] + x-1, pxy[5] - pxy[1] + y);
          else
            kp_hline(pxy[4] - pxy[0] + black, pxy[4] - pxy[0] + x-1, pxy[5] - pxy[1] + y);
          black = -1;
        }
      }
      else
      {
        if (kp_bittest(x, y, mfdb) != 0)
          black = x;
      }
    }
    if (black >= 0)
    {
      if (rotate)
        kp_vline(pxy[4] - pxy[0] + black, pxy[4] - pxy[0] + x-1, pxy[5] - pxy[1] + y);
      else
        kp_hline(pxy[4] - pxy[0] + black, pxy[4] - pxy[0] + x-1, pxy[5] - pxy[1] + y);
    }
  }
}


void kp_text(Aint x, Aint y, char *s, Aint *newx)
{
  Aint xy[8];

  if (kp_fontid >= 0)
  {
    /* Don't print anything if no printer is available */
    vswr_mode(kp_handle,  MD_TRANS);
    vqt_extent(kp_handle, s, xy);
    v_gtext(kp_handle, x * PRINTER_SCALE + kp_x0, y * PRINTER_SCALE + kp_y0, s);
    vswr_mode(kp_handle, MD_REPLACE);

    if (newx != NULL)
    {
      if (x + xy[2]/PRINTER_SCALE > *newx)
        *newx = x + xy[2]/PRINTER_SCALE;
    }
  }
}


void kp_line(Aint pxy[4])
{
  Aint xy[4];
  
  xy[0] = PRINTER_SCALE*pxy[0] + kp_x0;
  xy[1] = PRINTER_SCALE*pxy[1] + kp_y0;
  xy[2] = PRINTER_SCALE*pxy[2] + kp_x0;
  xy[3] = PRINTER_SCALE*pxy[3] + kp_y0;
  /* Noch zwei Pixel laenger machen */
  if (xy[0] < xy[2])
    xy[2] += PRINTER_SCALE-1;
  if (xy[1] < xy[3])
    xy[3] += PRINTER_SCALE-1;
  v_pline(kp_handle, 2, xy);
}

static void kp_line90(Aint x1, Aint y1, Aint x2, Aint y2)
{
  /*
  ** Um 90 Grad gedrehte Linien.
  ** Ziemlich haessliche Aufteilung, welche Koordinatentrafos
  ** bereits vorher gemcht wurden und welche erst jetzt gemacht werden
  */
  Aint xy[4];
  
  xy[0] = y1;
  xy[1] = SC_Y0 + 5*PRINTER_SCALE*x1;
  xy[2] = y2;
  xy[3] = SC_Y0 + 5*PRINTER_SCALE*x2;
  /* Noch zwei Pixel laenger machen */
  if (xy[0] < xy[2])
    xy[2] += PRINTER_SCALE-1;
  if (xy[1] < xy[3])
    xy[3] += PRINTER_SCALE-1;
  v_pline(kp_handle, 2, xy);
}


/* Der Rest */

static bool kp_open(void)
{
  Aint i, work_in[11], count;
  char name[33];

  graf_mouse(HOURGLASS, NULL);

  /* Reset Printer Port Status */
  for (i = 0; i < 100; i++)
  {
    if (Bcostat(0) != 0)
      break;
  }

  kp_handle = PRINTER_DEVICE;
  for (i = 1; i < 10; work_in[i++] = 1);
  work_in[0] = kp_handle;
  work_in[10] = 2;
  v_opnwk(work_in, &kp_handle, work_out);
  if (kp_handle <= 0)
  {
    graf_mouse(ARROW, NULL);
    form_alert(1, "[1][|Cannot access printer! |Printer driver nonexistant or |memory full!][Cancel]");
    return FALSE;
  }

  /* Defaults setzen */
  count = vst_load_fonts(kp_handle, 0);
  kp_fontid = -1;
  for (i = 0; i < count + 10 && kp_fontid < 0; i++)
    kp_fontid = vqt_name(kp_handle, i, name);

  if (kp_fontid < 0 || vst_font(kp_handle, kp_fontid) < 0)
  {
    graf_mouse(ARROW, NULL);
    if (1 == form_alert(1, "[1][|No valid fonts assigned |to the first printer! ][Cancel|Ignore]"))
    {
      v_clswk(kp_handle);
      return FALSE;
    }
    else
      graf_mouse(HOURGLASS, NULL);
  }
  
  return TRUE;
}

void kp_begin_page(void)
{
  Aint dum;
  
  vsl_width(kp_handle, PRINTER_SCALE);
  vsl_udsty(kp_handle, 0x5555);
  vsf_color(kp_handle, WHITE);
  vswr_mode(kp_handle, MD_TRANS);
  if (kp_fontid >= 0)
    vst_font(kp_handle, kp_fontid);
  vst_height(kp_handle, PRINTER_SCALE * (H * 2 - 2), &dum, &dum, &dum, &dum);
}

void kp_end_page(void)
{
  v_updwk(kp_handle);	/* Sicherheitshalber */
  v_clrwk(kp_handle);
}

void kp_close(void)
{
  vst_unload_fonts(kp_handle, 0);
  v_clswk(kp_handle);
}

static Aint kp_lin2log(double tempo)
{
  /* [32..4240] -> [DR..SC_X1-1+DR] (logarithmisch) */
  return (Aint)((log(tempo) / M_LN2 - 5.0) / 7.1 * SC_X1) + DR;
}

static void kp_sublines(SUBT_EVENT *st, Aint a, Aint e, SUBT_EVENT *valid[2])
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

    if (st->to >= a && e > st->from)
    {
      if (draw)
      {
        /* Besonders hervorheben? (benutzt so moeglichst wenige VDI-Aufrufe) */
        if (st == GLOB xscore.sub_pos)
          vsl_type(kp_handle, SOLID);
      
        /*
        ** Zeichnen
        */
        /* Ersten Punkt bestimmen */
        tie = st->tie_beg;
        if (st->from >= a)
        {
          oldx = st->from - a;
          oldy = kp_lin2log((double)st->ftempo);
        }
        else
        {
          while (tie != NULL && tie->time < a)
            tie = tie->next;
          oldx = -1;
          oldy = kp_lin2log((double)mt_get_tempo(st, a - 1));
        }
      
        /* Linien weiterfuehren */
        while (tie != NULL && tie->time < e)
        {
          x = tie->time - a;
          y = kp_lin2log((double)tie->tempo);
          kp_line90(oldx, oldy, x, y);
          oldx = x;
          oldy = y;
          tie = tie->next;
        }
      
        /* Linie abschliessen */
        if (tie == NULL || st->to >= e)
        {
          /* Letztes Segment */
          x = st->to - a;
          y = kp_lin2log((double)st->ttempo);
          /* Schlusspixel zeichnen */
          kp_line90(x, y, x, y);
        }
        else
        {
          /* Wuerde noch weitergehen */
          x = e;
          y = kp_lin2log((double)mt_get_tempo(st, e));
        }
        /* Letzte Verbindungslinie zeichnen */
        kp_line90(oldx, oldy, x, y);
      
        /* War dieser hervorzuheben? Wieder zurueck! */
        if (st == GLOB xscore.sub_pos)
          vsl_type(kp_handle, USERLINE);
      } /* if (draw) */

      /* Noch Kinderkurven zeichnen? */
      if (st->children)
        kp_sublines(st->children, a, e, valid);
    }
    st = st->next;
  }
}

static void kp_print_score(void)
{
  NOTE_EVENT *noe;
  TIME_EVENT *tie;
  TAKT_EVENT *tae_pos, *tae_pre;
  SUBT_EVENT *valid[2];
  Aint a, e, xy[8], x, y, x_prev, y_prev, y_real, acttime, endtime;
  static MFDB pixform = {NULL /* will change! */,
                         16, 16, 1, 1, 1, 0, 0, 0};

  if (!kp_open())
    return;

  /*
  ** Aktuellen Popup-Stand sichern, damit er auch genommen wird,
  ** falls TEMPO gerade aktiv ist
  */
  GLOB xscore.contstate.minor_arr[GLOB xscore.contstate.major] = GLOB xscore.contstate.minor;

  /* Welche Kurven sind sichtbar */
  valid[0] = GLOB xscore.sub_pos;
  switch (GLOB xscore.contstate.minor_arr[0])
  {
  case 1:	if (valid[0] != NULL)	/* Active and parent */
  		  valid[1] = valid[0]->parent;
  		break;
  case 2:	valid[1] = NULL;	/* Active and master */
  		break;
  case 3:	valid[1] = valid[0];	/* Active only */
  		break;
  }
  
  noe = GLOB score.noe_beg;  
  a = GLOB anfang;
  while (noe != NULL && noe->time < a)
    noe = noe->next;
  while (a < GLOB ende)
  {
    kp_begin_page();
    if (GLOB ende > a + work_out[1] / PRINTER_SCALE / 5 - DR)
      e = a + work_out[1] / PRINTER_SCALE / 5 - DR;
    else
      e = GLOB ende;

    /* Toene zeichnen */
    while (noe != NULL && noe->time < e)
    {
      if (GLOB score.enabled[noe->sound - 1])
      {
        xy[0] = 6;
        xy[1] = 5;
        xy[2] = 10;
        xy[3] = 9;
        xy[4] = (noe->time - a) * 5;
        xy[5] = (71 - noe->hoehe) * 5;
        xy[6] = (noe->time - a) * 5 + 4;
        xy[7] = (71 - noe->hoehe) * 5 + 4;
        pixform.fd_addr = GLOB icon[noe->sound - 1];
        kp_cpyfm(xy, &pixform, TRUE);
      }
      noe = noe->next;
    }

    /* Tempokurven zeichnen */
    /* Zuerst die Hilfslinien (sehr duenn) */
    vsl_width(kp_handle, 1);
    vsl_type(kp_handle, USERLINE);
    for (y = 32; y <= 4096; y *= 2)
    {
      y_real = kp_lin2log(y);
      kp_line90(0, y_real, e - a, y_real);
    }
    /* Takte einzeichnen */
    tae_pos = GLOB score.tae_beg;
    tae_pre = NULL;
    while (tae_pos != NULL && tae_pos->time <= a)
    {
      tae_pre = tae_pos;
      tae_pos = tae_pos->next;
    }
    acttime = a;
    do{
      if (tae_pos != NULL && tae_pos->time < e)
        endtime = tae_pos->time;
      else
        endtime = e;
      if (tae_pre->aufloesung != 0)
      {
        for (x = acttime; x < endtime; x++)
        {
          if ((x - tae_pre->time) % tae_pre->aufloesung == 0)
          {
            /* Takt oder nur xtel? */
            if (((x - tae_pre->time) / tae_pre->aufloesung)
                % tae_pre->zaehler == 0)
              kp_line90(x - a, DR, x - a, SC_X0);
            else
              kp_line90(x - a, DR, x - a, SC_X0 - DR - DR);
          }
        }
      }
      tae_pre = tae_pos;
      if (tae_pos != NULL)
      {
        acttime = tae_pos->time;
        tae_pos = tae_pos->next;
      }
    }while (tae_pre != NULL && acttime < e);

    vsl_width(kp_handle, PRINTER_SCALE);
    
    /* Welche ist aktiv? (USERLINEs funktionieren nicht mit Dicke != 1) */
    if (GLOB xscore.sub_pos == NULL)
      vsl_type(kp_handle, SOLID);
    else
      vsl_type(kp_handle, USERLINE);

    /* Muss Master gezeichnet werden? */
    if (GLOB xscore.contstate.minor_arr[0] == 0 ||
        valid[0] == NULL || valid[1] == NULL)
    {
      /*
      ** Suche nach dem ersten Tempoereignis mit t >= time
      */
      tie = GLOB score.tie_beg;
      while (tie != NULL && tie->time < a)
        tie = tie->next;
  
      /*
      ** berechne Tempo zu Beginn der Darstellungszeit
      */
      if (tie->time != a)
      {
        x_prev = 0;
        y_prev = kp_lin2log(get_tempo(a));
      }
      else
      {
        /*
        ** Genau zur Darstellungszeit 1 existiert ein Ereignis,
        ** also keine Interpolation noetig.
        */
        x_prev = 0;
        y_prev = kp_lin2log((double)tie->tempo);
      }
  
      while (tie != NULL && tie->time < e)
      {
        x = tie->time - a;
        y = kp_lin2log((double)tie->tempo);
  
        kp_line90(x_prev, y_prev, x, y);
  
        tie = tie->next;
        x_prev = x;
        y_prev = y;
      }
  
      if (tie->time == e)
      {
        x = e - a;
        y = kp_lin2log((double)tie->tempo);
      }
      else
      {
        /*
        ** Berechnung des Tempos zum Zeitpunkt e
        */
        x = e - a + 1;
        y = kp_lin2log(get_tempo(e));
      }
  
      /*
      ** Aufruf der Graphik-Funktion
      */
      kp_line90(x_prev, y_prev, x, y);
    }
    
    /* Noch allfaellige Kinderkurven zeichnen */
    vsl_type(kp_handle, USERLINE);
    kp_sublines(GLOB xscore.sub_beg, a, e, valid);
    vsl_type(kp_handle, SOLID);
    
    a = e;
    kp_end_page();
  }
  
  kp_close();
}

static void kp_print_notes(void)
{
  Aint a, olda, x;
  Aint xy[4];
  TAKTPOS tp;
  bool resume;

  if (!kp_open())
    return;
    
  km_printing = TRUE;
  a = GLOB anfang;
  km_x0 = 0;
  km_x1 = work_out[0] / PRINTER_SCALE - DR;	/* Ein bisschen Rand */
  km_y0 = DY;
  kp_x0 = 0;
  kp_y0 = KP_Y0 * PRINTER_SCALE;
  kp_begin_page();
  resume = FALSE;
  do{
    /* Mal zeichnen soweit es geht */
    olda = a;
    a = km_do_show(GLOB score.noe_beg, a, GLOB ende, 0, &x, resume);
    /*
    ** Damit die ueberbleibsel[] von der einen auf die naechste Linie
    ** oder gar Seite erhalten werden
    */
    resume = TRUE;

    if (a <= olda)
    {
      /* == heisst, dass der Takt zu breit ist, < sollte nie vorkommen... */
      /* Moeglichst viel davon stehenlassen und zum naechsten gehen */
      km_taktinfo(olda, &tp);
      km_nexttakt(&tp, &tp);
      a = tp.time;
    }
    else
    {
      /* Dann ueberzaehliges wieder loeschen (letzter Teiltakt) */
      xy[0] = x*PRINTER_SCALE + kp_x0;
      xy[1] = 0*PRINTER_SCALE + kp_y0;
      xy[2] = km_x1*PRINTER_SCALE + kp_x0;
      xy[3] = DH * PRINTER_SCALE + kp_y0;
      v_bar(kp_handle, xy);
    }
    
    /* Dann zur naechsten Zeile */
    kp_y0 += PRINTER_SCALE*DH;
    
    /* Das +DY sollte eigentlich nicht da sein... */
    if (kp_y0 > work_out[1] - (DH+DY)* PRINTER_SCALE || a >= GLOB ende)
    {
      /* Seitenende */
      kp_y0 = KP_Y0 * PRINTER_SCALE;
      kp_end_page();
      kp_begin_page();
    }
  }while (a < GLOB ende);
  kp_end_page();
  kp_close();
  km_printing = FALSE;
  graf_mouse(ARROW, NULL);
}

static Aint kp_popup(Aint index)
{
  km_popup(GLOB print, index);	/* index == PPOPUP */
  return 0;
}

void kp_print(void)
{
  Aint retval;

  if (!vq_gdos())
  {
    form_alert(1, "[1][|GDOS not installed! ][Cancel]");
    return;
  }

  /* Kein Block,dann ist der Menupunkt disabled */
  if (GLOB anfang == 0)
    return;

  km_set_popup(GLOB print, PPOPUP);
  retval = do_xdialog(GLOB print, 0, kp_popup);
  km_set_popup(GLOB notes, NPOPUP);

  switch (retval)
  {
  case PNOTES:
    kp_print_notes();
    break;
  case PSCORE:
    kp_print_score();
    break;
  }
  graf_mouse(ARROW, NULL);
}

#else
void kp_print(void)
{
}
#endif /* DEMO */
