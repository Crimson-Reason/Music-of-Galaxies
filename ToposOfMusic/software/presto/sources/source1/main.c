/*
 * main.c: Das Hauptprogramm
 *
 * $Log:	main.c,v $
 * Revision 14.12  92/06/23  00:35:51  marcel
 * NeXTified, so that it can be compiled on a NeXT
 * 
 * Revision 14.11  92/06/09  03:22:04  marcel
 * First revision with RCS IDs
 * 
 */

#ifndef	NORCSID
static char rcsid[] = "$Header: /home/marcel/Atari/Presto/RCS/main.c,v 14.12 92/06/23 00:35:51 marcel Exp $";
#endif

#include "system.h"

#include "presto.h"
#include "musik.h"
#include "mdz71.h"
#include "update.h"

#include <tos.h>
#include <aes.h>
#include <vdi.h>
#include <stdlib.h>
#include "ftools.h"
#include <string.h>

#include "global.h"
#include "proto.h"
#include <tss_lib.h>

static const USERBLK userblk =
{desk_redraw, 0xfb3872L /* dummy */};

static OBJECT redraw_tree[2] =
{
{-1, 1, 1,
 G_BOX, NONE, NORMAL,
 0x00000041,
 0, 0,
 640, 400},
{0, -1, -1,
 G_USERDEF, LASTOB, NORMAL,
 (long) &userblk,
 0, 0,
 640, 400}
};


void term(void)
{
  o_oneplay(NULL); /* Allf\"allige Note abschalten */
  term_musik();
  term_interrupt();
  wind_set(0, WF_NEWDESK, 0, 0, 0, 0);
  menu_bar(GLOB menutree, 0);
  v_clsvwk(GLOB vdi_hand);
  exit_xdial();
  appl_exit();
  exit(0);
}


void init_rsc(void)
{
#if 0
  Aint found;
  DTA *olddta, dta;

  olddta = Fgetdta();
  Fsetdta(&dta);
  found = Fsfirst("PRESTO.RSC", 0);
  Fsetdta(olddta);

  /* Nicht gefunden oder Fehler bei rsrc_load() */
  if (found != 0 || !rsrc_load("PRESTO.RSC"))
  {
    mrsrc_load(rsc_datei, fontw, fonth);
    rsc = rsc_datei;
  }
#else
  if (!rsrc_load("PRESTO.RSC"))
  {
#ifdef GERMAN
    form_alert(1, "[1][|PRESTO.RSC nicht gefunden!][Abbruch]");
#else
    form_alert(1, "[1][|PRESTO.RSC not found!][Cancel]");
#endif
    v_clsvwk(GLOB vdi_hand);
    appl_exit();
    exit(1);
  }
#endif
}

static void xmrsrc_gaddr(Aint id, OBJECT **retadr)
{
#if 0
  mrsrc_gaddr(GLOB rsc, R_TREE, id, retadr);
#else
  rsrc_gaddr(R_TREE, id, retadr);
#endif
  if (*retadr != NULL)
    CompileObjectTree(*retadr, FALSE);
}


bool init(void)
{
  Aint i, dummy, drive, work_in[11], work_out[57];
  Aint handle, found;
  long drvmap;

  gl_apid = appl_init();
  identify();
  if (!ki_init("PRESTO.NTN") && !ki_init("PRESTO.IMG"))
  {
#ifdef GERMAN
    form_alert(1, "[1][|PRESTO.NTN nicht gefunden!][Abbruch]");
#else
    form_alert(1, "[1][|PRESTO.NTN not found!][Cancel]");
#endif
    appl_exit();
    exit(1);
  }

  handle = graf_handle(&fontw, &fonth, &dummy, &dummy);
  for (i = 0; i < 10; work_in[i++] = 1);
  work_in[10] = 2;
  v_opnvwk(work_in, &handle, work_out);
  if (handle <= 0)
  {
#ifdef GERMAN
    form_alert(1, "[1][|VDI-Handles sind alle!][Abbruch]");
#else
    form_alert(1, "[1][|No more VDI handles!][Cancel]");
#endif
    appl_exit();
    exit(1);
  }
  GLOB vdi_hand = handle;
  GLOB scrn_w = work_out[0];
  GLOB scrn_h = work_out[1];
  if (scrn_w < 640-1 || scrn_h < 400-1)
  {
#ifdef GERMAN
    form_alert(1, "[1][|Aufl\224sung zu gering!][Abbruch]");
#else
    form_alert(1, "[1][|Resolution too low!][Cancel]");
#endif
    v_clsvwk(handle);
    appl_exit();
    exit(1);
  }
  if (_GemParBlk.global[10] != 1) /* ap_nplanes */
  {
#ifdef GERMAN
    form_alert(1, "[1][|presto l\204uft nur monochrom!][Abbruch]");
#else
    form_alert(1, "[1][|presto only runs on |monochrome screens!][Cancel]");
#endif
    v_clsvwk(handle);
    appl_exit();
    exit(0);
  }

  found = FALSE;
  drvmap = Drvmap();
#ifdef PRESTO_FROM_MODULE
  /*
  ** Suche auf allen angemeldeten Laufwerken >= C: nach einem
  ** Ordner \PRESTO
  */
  old_dta = Fgetdta();
  Fsetdta(&my_dta);
  drive = 0x4; /* Laufwerksbit C: */
  strcpy(GLOB ppath, "C:\\PRESTO");
  while (GLOB ppath[0] <= 'P' && !found)
  {
    if (drvmap & drive
        && Fsfirst(GLOB ppath, 0x10) == 0
        && my_dta.d_attrib & 0x10) /* Ordner = 0x10 */
      found = TRUE;
    else
    {
      GLOB ppath[0]++;
      drive <<= 1;
    }
  }
  Fsetdta(old_dta);
#endif

  if (!found)
  {
    /*
    ** Nicht gefunden, dann aktuellen Ordner nehmen
    */
    strcpy(GLOB ppath, "A:"); /* F\"ugt noch ein \0 an, falls Dgetpath fehlschagen sollte */
    drive = Dgetdrv();
    if (drive >= 32)       /* Das TOS 1.0 liefert als Laufwerk klein c: */
    {
      if (drvmap & 0x04)   /* Laufwerk C: existiert */
        drive = 2;         /* Dann nimm Laufwerk C: */
      else
        drive = 0;         /* Sonst Laufwerk A: */
    }
    GLOB ppath[0] += drive;
    Dgetpath(&GLOB ppath[2], drive + 1); /* Hole aktuellen Ordner */
                          /* + 1, da bei Dgetpath() A: = 1 ist... */
  }
  strcpy(GLOB mpath, GLOB ppath);   /* Alle Pfade dieselben */
  strcpy(GLOB dpath, GLOB ppath);
  strcpy(GLOB tpath, GLOB ppath);
  strcpy(GLOB opath, GLOB ppath);
  strcat(GLOB ppath, "\\*.STO");
  strcat(GLOB mpath, "\\*.MID");
  strcat(GLOB dpath, "\\*.*");
  strcat(GLOB tpath, "\\*.TRA");
  strcat(GLOB opath, "\\*.ORN");
  GLOB dname[0] = GLOB mname[0] = GLOB pname[0] = GLOB tname[0] =
    GLOB oname[0] = '\0'; /* Leerstring */

  /* TC hatte Probleme, als init_rsc() hier drin getan wurde... */
  init_rsc();
  InitUserBlocks();
/*$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$
  ###################################################################
  %%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
  !!! Wahrscheinlich funktioniert pre_allocate=TRUE nicht richtig !!!
  %%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
  ###################################################################
  $$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$*/
  if (init_xdial(FALSE) != 0)
  {
#ifdef GERMAN
    form_alert(1, "[1][|Keine VDI-Handles mehr!][ Abbruch ]");
#else
    form_alert(1, "[1][|No more VDI handles!][ Cancel ]");
#endif
    v_clsvwk(handle);
    appl_exit();
    exit(1);
  }
  xmrsrc_gaddr(GRAPHINP, &GLOB graphinp);
  xmrsrc_gaddr(COPYTREE, &GLOB copytree);
  xmrsrc_gaddr(BTIMMAPG, &GLOB btimmapg);
  xmrsrc_gaddr(ORNA,     &GLOB orna);
  xmrsrc_gaddr(SKALA,    &GLOB skala);
  xmrsrc_gaddr(QUANT,    &GLOB quant);
  xmrsrc_gaddr(COPYRITE, &GLOB copyrite);
  xmrsrc_gaddr(OPSCORE,  &GLOB opscore);
  xmrsrc_gaddr(KEYBINP,  &GLOB keybinp);
  xmrsrc_gaddr(TRAFODIA, &GLOB trafo);
  xmrsrc_gaddr(ALTERAT,  &GLOB alterat);
  xmrsrc_gaddr(ONEEDIT,  &GLOB oneedit);
  xmrsrc_gaddr(MENUTREE, &GLOB menutree);
  xmrsrc_gaddr(METRONOM, &GLOB metronom);
  xmrsrc_gaddr(ORCHEST,  &GLOB orchest);
  xmrsrc_gaddr(TRANSPO,  &GLOB transpo);
  xmrsrc_gaddr(TEMPOT,   &GLOB tempot);
  xmrsrc_gaddr(TEMPOD,   &GLOB tempod);
  xmrsrc_gaddr(KLAVIER,  &GLOB klavier);
  xmrsrc_gaddr(KETTEN,   &GLOB ketten);
  xmrsrc_gaddr(SELECT,   &GLOB selectdial);
  xmrsrc_gaddr(TMAPCLR,  &GLOB tmapclr);
  xmrsrc_gaddr(SMPTE,    &GLOB smpte);
  xmrsrc_gaddr(MULTIT,   &GLOB multit);
  xmrsrc_gaddr(HIERAR,   &GLOB hierarchy);
  xmrsrc_gaddr(AKKORDE,  &GLOB akkorde);
  xmrsrc_gaddr(DRUMMAP,  &GLOB drummap);
  xmrsrc_gaddr(NAMES,    &GLOB names);
  xmrsrc_gaddr(ONEEDIT2, &GLOB oneedit2);
  xmrsrc_gaddr(LOGIN,    &GLOB logindial);
  xmrsrc_gaddr(LOOPDIAL, &GLOB loopdial);
  xmrsrc_gaddr(NOTES,    &GLOB notes);
  xmrsrc_gaddr(PRINT,    &GLOB print);
  xmrsrc_gaddr(IDENTIFY, &GLOB identifydial);

  /* Free Images */
  rsrc_gaddr(R_IMAGEDATA, MBUTTON,  &GLOB mbutton);
  rsrc_gaddr(R_IMAGEDATA, BUTTONS,  &GLOB buttons);
  rsrc_gaddr(R_IMAGEDATA, PBUTTONS, &GLOB pbuttons);
  rsrc_gaddr(R_IMAGEDATA, HBUTTONS, &GLOB hbuttons);

  wind_get(0, WF_WORKXYWH, &GLOB desk.g_x, &GLOB desk.g_y, &GLOB desk.g_w, &GLOB desk.g_h);
  desk640.g_x = 0;
  desk640.g_w = 640;
  desk640.g_y = desk.g_y;
  desk640.g_h = 400 - desk.g_y;

  /* Einige Dialoge positionieren */
  GLOB graphinp[ROOT].ob_y = desk.g_y - 1;
  objc_offset(GLOB opscore, OMDIAL, &GLOB trafo[ROOT].ob_x, &GLOB trafo[ROOT].ob_y);
  objc_offset(GLOB opscore, OMDIAL, &GLOB orna[ROOT].ob_x,  &GLOB orna[ROOT].ob_y);
  GLOB keybinp[ROOT].ob_y = 400 - GLOB keybinp[ROOT].ob_height;
  GLOB keybinp[ROOT].ob_width = 640;
  GLOB btimmapg[ROOT].ob_y = 400 - GLOB btimmapg[ROOT].ob_height;
  GLOB akkorde[ROOT].ob_y = 400 - 3 - GLOB akkorde[ROOT].ob_height;
  GLOB akkorde[ROOT].ob_x = 640 - 3 - GLOB akkorde[ROOT].ob_width;
  GLOB hierarchy[ROOT].ob_y = GLOB desk.g_y + 3;

  /* Richtigen Untertitel im Copyright aktivieren */
#ifdef DEMO
  GLOB copyrite[CLIGHT].ob_flags  |= HIDETREE;
  GLOB copyrite[CMASTER].ob_flags |= HIDETREE;
#else
  GLOB copyrite[CDEMO].ob_flags   |= HIDETREE;
#ifdef JUNIOR
  GLOB copyrite[CMASTER].ob_flags |= HIDETREE;
#else
  GLOB copyrite[CLIGHT].ob_flags  |= HIDETREE;
#endif /*JUNIOR*/
#endif /*DEMO*/

#ifdef JUNIOR
  /* Noch einige Objekte verstecken (Place Block Motif-Gruppe) */
  GLOB graphinp[PBMNIX].ob_flags |= HIDETREE;
  GLOB graphinp[PBM1].ob_flags   |= HIDETREE;
  GLOB graphinp[PBM2].ob_flags   |= HIDETREE;
  GLOB graphinp[PBM3].ob_flags   |= HIDETREE;
  GLOB graphinp[GORNA].ob_flags  |= HIDETREE;
#endif /*JUNIOR*/

  /*
  ** Neuen Desktop anmelden
  */
  redraw_tree[0].ob_x      = desk.g_x;
  redraw_tree[0].ob_y      = desk.g_y;
  redraw_tree[0].ob_width  = desk.g_w;
  redraw_tree[0].ob_height = desk.g_h;
  redraw_tree[1].ob_width  = desk640.g_w;
  redraw_tree[1].ob_height = desk640.g_h;
  wind_set(0, WF_NEWDESK, &redraw_tree, ((long) &redraw_tree) >> 16, 0, 0);
  menu_bar(GLOB menutree, 1);

  GLOB aufgenommen = 2;
  GLOB autoplay = TRUE;
  GLOB delta = 1;
  GLOB sprit1_x = GLOB sprit2_x = 38;

  GLOB spiegel  = 1;
  GLOB drehung  = 6;
  GLOB scherung = 3;
  GLOB streck   = 2;
  GLOB strachs  = STRECK_X;
  GLOB anfang   = GLOB ende = 0;
  GLOB old_anf  = GLOB old_end = 0;
  GLOB the_takt = 1;
  GLOB scale    = 12000.0;

  GLOB om_note    = 3;
  GLOB om_tonart  = 8;
  GLOB om_prozent = 100;
  GLOB om_zaehler = 1;
  GLOB om_nenner  = 16;

  vsl_udsty(GLOB vdi_hand, 0xaaaa); /* Punktierte Linie */
  init_pixel();
  l_init();
  init_musik();
  init_interrupt();

  graf_mouse(ARROW, NULL);
  if (login())
  {
    cd_popup_init();
    tx_rsc_init();
    mt_rsc_init();
    key_init();
    return TRUE;
  }
  else
    return FALSE;
}


static Aint cdecl desk_redraw(pb)
PARMBLK *pb;
{
  GRECT draw;
#if 0
  GRECT area;
#endif
  Aint xy[4];

  /* Clipping loeschen (Koordinaten eigentlich unnoetig) */
  xy[0] = pb->pb_xc;
  xy[1] = pb->pb_yc;
  xy[2] = pb->pb_xc + pb->pb_wc - 1;
  xy[3] = pb->pb_yc + pb->pb_hc - 1;
  vs_clip(GLOB vdi_hand, FALSE, xy);

  draw.g_x = pb->pb_xc;
  draw.g_y = pb->pb_yc;
  draw.g_w = pb->pb_wc;
  draw.g_h = pb->pb_hc;

  /* Redraw the following rectangles:
   *
   *  +----------+----+
   *  | 1 (work) |  2 |
   *  |          |    |
   *  +----------+----+
   *  |        3      |
   *  +---------------+
   */
#if 1
  if (rc_intersect(&desk640, &draw))
    show_sprite(FORMULAR, GRECT(draw));
#else
  /* These should no longer happen in that tree, because the root
   * object has now the same size as the screen
   */
  if (rc_intersect(&desk640, &draw))
  {
    /* Something to do... */
    area.g_x = area.g_y = 0;
    area.g_w = 640;
    area.g_h = 400;
    if (rc_intersect(&draw, &area))
    {
      show_sprite(FORMULAR, GRECT(area));
    }

    area.g_x = 640;
    area.g_y = desk640.g_h;
    area.g_w = desk640.g_w - 640;
    area.g_h = 400-desk640.g_h;
    if (rc_intersect(&draw, &area))
      cls(GRECT(area));

    area.g_x = desk640.g_x;
    area.g_y = 400;
    area.g_w = desk640.g_w;
    area.g_h = desk640.g_h + desk640.g_y - 400;
    if (rc_intersect(&draw, &area))
      cls(GRECT(area));
  }
#endif
  return NORMAL;
}


Aint wind_topped(Aint event)
{
  Aint dummy, handle;

  wind_get(0, WF_TOP, &handle, &dummy, &dummy, &dummy);
  if (handle != 0)
  {
    if (event & MU_MESAG)
#ifdef GERMAN
      form_alert(1, "[3][|Bitte zuerst Accessories|schliessen!][Abbruch]");
#else
      form_alert(1, "[3][|Close accessories first!][Cancel]");
#endif
    else
      if (event & MU_BUTTON)
        Bconout(2, 7);

    if (event != 0)
    {
      /*
      ** Eine halbe Sekunde warten
      */
      left_release();
      evnt_timer(500, 0);
    }
  }
  return handle;
}


void save_desk()
{
  wind_update(BEG_UPDATE);
  v_hide_c(GLOB vdi_hand);
  if (!wind_topped(0))
    save_sprite(FORMULAR, GRECT(desk));
  v_show_c(GLOB vdi_hand, 1);
  wind_update(END_UPDATE);
}


void xcls(Aint x, Aint y, Aint w, Aint h, MFDB *pdst)
{
  Aint pxyarray[8];

  pxyarray[0] = pxyarray[4] = x;
  pxyarray[1] = pxyarray[5] = y;
  pxyarray[2] = pxyarray[6] = x + w - 1;
  pxyarray[3] = pxyarray[7] = y + h - 1;
  v_hide_c(GLOB vdi_hand);
  vro_cpyfm(GLOB vdi_hand, ALL_WHITE, pxyarray, pdst, pdst);
  v_show_c(GLOB vdi_hand, 1);
}

void cls(Aint x, Aint y, Aint w, Aint h)
{
  xcls(x, y, w, h, &screen);
}

Aint editone(OBJECT *tree, Aint obj)
{
  Aint state;

  left_release();
  objc_offset(tree, obj, &GLOB oneedit[THEEDIT].ob_x, &GLOB oneedit[THEEDIT].ob_y);
  GLOB oneedit[THEEDIT].ob_width  = tree[obj].ob_width;
  GLOB oneedit[THEEDIT].ob_height = tree[obj].ob_height;
  GLOB oneedit[THEEDIT].ob_state  = state = tree[obj].ob_state;
  GLOB oneedit[THEEDIT].ob_spec   = tree[obj].ob_spec;
  form_do(GLOB oneedit, THEEDIT);
  objc_change(GLOB oneedit, THEEDIT, 0, GRECT(GLOB desk), state & ~SELECTED, 1);
  return atoi(PTEXT(GLOB oneedit, THEEDIT));
}

Aint editone2(OBJECT *tree, Aint obj)
{
  /* Oeffnet eigene Dialogbox im Gegensatz zu editone (editieren im
   * kleinen Font geht nicht richtig!
   */
  GRECT g;

  objc_xywh(tree, obj, &g);
  GLOB oneedit2[THEEDIT2].ob_state = tree[obj].ob_state;
  GLOB oneedit2[THEEDIT2].ob_spec  = tree[obj].ob_spec;
  GLOB oneedit2[THEEDIT2].ob_width = tree[obj].ob_spec.tedinfo->te_tmplen * GLOB fontw;
  GLOB oneedit2[THEEDIT2].ob_spec.tedinfo->te_font = IBM;
  GLOB oneedit2[ROOT].ob_width = GLOB oneedit2[THEEDIT2].ob_width + 4 * GLOB fontw;
  GLOB oneedit2[ROOT].ob_x = g.g_x + (g.g_w - GLOB oneedit2[ROOT].ob_width) / 2;
  GLOB oneedit2[ROOT].ob_y = g.g_y + 2 + fonth;
  left_release();
  formular(GLOB oneedit2);
  GLOB oneedit2[THEEDIT2].ob_spec.tedinfo->te_font = SMALL;
  objc_draw(GLOB tree, obj, MAX_DEPTH, GRECT(GLOB desk));
  return atoi(PTEXT(GLOB oneedit2, THEEDIT2));
}

void main(void)
{
  Aint ereignis;

  if (init())
    ereignis = 2;
  else
    ereignis = 6;

  /* Laden, falls vorhanden */
  if (load_score("PRESTO.STO", NULL, 0))
  {
#if 0
    /* Es ist sicherer fuer das Templatedokument, wenn es nicht so
     * leicht zu ueberschreiben ist (also ^S nach einem Filenamen fragt)
     */
    
    strcpy(GLOB pname, "PRESTO.STO");
    set_score_name(GLOB pname);
#endif
  }

  for (;;)	/* FOREVER */
  {
    switch(ereignis)
    {
    case 2:
      ereignis = graphik_input();
      break;
    case 3:
      ereignis = key_input();
      break;
    case 6:
      /* Beenden */
      term();
      exit(0);
      break;
    case 7:
      ereignis = 2;
      break;
    case 10:
      cls(GRECT(GLOB desk640));
      ereignis = oper_sco(GLOB oper_obj);
      /*
      ** verhindern, dass sp\"ater bei Ereignis 10 wieder neu kopiert wird
      */
      GLOB oper_obj = BOPER;
      break;
    case 11:
      cls(GRECT(GLOB desk640));
      ereignis = trafomator();
      break;
    case 12:
      cls(GRECT(GLOB desk640));
      ereignis = ornamator();
      break;
    default:
#ifndef NDEBUG
      printf("\033H\033p(main) bad return value %d\033q", ereignis);
#endif NDEBUG
      ereignis = 2;
      break;
    }
  }
}

