/*
 * POPUP.C - Popupmen\"us (basierend auf WINDMENU)
 *
 * $Log:	popup.c,v $
 * Revision 14.11  92/06/09  03:22:33  marcel
 * First revision with RCS IDs
 * 
 */

#ifndef	NORCSID
static char rcsid[] = "$Header: /home/marcel/Atari/Presto/RCS/popup.c,v 14.11 92/06/09 03:22:33 marcel Exp $";
#endif

#include "system.h"

#include <aes.h>
#include <vdi.h>
#include <tos.h>
#include "ftools.h"

#include "mdz71.h"
#include "global.h"
#include "proto.h"

#define MAXPOPUP	20

#define M1_ENTER	0
#define M1_EXIT		1

/* Sind lokal zu wmenu_entered() und seinen Unterfunktionen */
static GRECT mouse1;
static Aint flag1;
static Aint eobj;
/* F\"ur wm_save()/wm_restore() */
static MFDB saveform;
static GRECT saverect;
static Aint  savepxy[8];
static OBJECT popuptree[MAXPOPUP + 1];
static void *buf;

/*
** wait_multi(): Wie evnt_multi(), nur werden nicht zur\"uckgelieferte
**		 Werte beibehalten bzw. auf sinnvolle neue Werte gesetzt.
*/
Aint wait_multi(Aint flags, Aint bclicks, Aint bmask,
               Aint bstate, Aint m1flags, Aint m1x,
               Aint m1y, Aint m1width, Aint m1height,
               Aint m2flags, Aint m2x, Aint m2y,
               Aint m2width, Aint m2height,
               Aint *mgpbuff, Aint tlocount,
               Aint thicount, Aint *mox, Aint *moy,
               Aint *mbutton, Aint *mokstate,
               Aint *kreturn, Aint *breturn )
{
  Aint evnts, x, y, b, ks, key, clicks;

  evnts = evnt_multi(flags, bclicks, bmask, bstate,
		     m1flags, m1x, m1y, m1width, m1height,
		     m2flags, m2x, m2y, m2width, m2height,
		     mgpbuff,
		     tlocount, thicount,
		     &x, &y, &b, &ks, &key, &clicks);

  if (evnts & MU_BUTTON)
  {
    *mbutton = b;
    *breturn = clicks;
    *mokstate = ks;
  }
  else
    *breturn = 0;
  if (evnts & (MU_BUTTON | MU_M1 | MU_M2))
  {
    *mox = x;
    *moy = y;
  }
  if (evnts & MU_KEYBD)
    *kreturn = key;
  else
    *kreturn = 0;
  return evnts;
}


bool rc_inside(Aint x, Aint y, const GRECT *r)
/******************************************/
{
  return x >= r->g_x && y >= r->g_y
      && x < r->g_x + r->g_w && y < r->g_y + r->g_h;
}


bool rc_intersect(const GRECT *r1, GRECT *r2)	/* Durchschnitt */
/*******************************************/
{
  Aint x1, x2, y1, y2;	/* Rechte untere Ecken, 1 zu gross (hebt sich auf) */

  x1 = r1->g_x + r1->g_w;	/* Rechte Seite clippen */
  x2 = r2->g_x + r2->g_w;
  if (x2 > x1)
    x2 = x1;
  if (r2->g_x < r1->g_x)	/* Linke Seite clippen */
    r2->g_x = r1->g_x;
  r2->g_w = x2 - r2->g_x;	/* Neue Breite setzen */

  y1 = r2->g_y + r2->g_h;	/* Untere Seite clippen */
  y2 = r1->g_y + r1->g_h;
  if (y2 > y1)
    y2 = y1;
  if (r2->g_y < r1->g_y)	/* Obere Seite clippen */
    r2->g_y = r1->g_y;
  r2->g_h = y2 - r2->g_y;	/* Neue H\"ohe setzen */

  return r2->g_w > 0 && r2->g_h > 0; /* Rechteck leer? */
}


void rc_union(const GRECT *r1, GRECT *r2)	/* Vereinigung */
/***************************************/
{
  Aint x1, x2, y1, y2;	/* Rechte untere Ecken, 1 zu gross (hebt sich auf) */

  if (r2->g_w == 0 || r2->g_h == 0)	/* Dest leer -> Dest = Source */
    *r2 = *r1;
  else
    if (r1->g_w != 0 && r1->g_h != 0)	/* Source nicht leer -> do it! */
    {
      x1 = r1->g_x + r1->g_w;	/* Rechte Seite vereinigen */
      x2 = r2->g_x + r2->g_w;
      if (x2 < x1)
        x2 = x1;
      if (r2->g_x > r1->g_x)	/* Linke Seite vereinigen */
        r2->g_x = r1->g_x;
      r2->g_w = x2 - r2->g_x;	/* Neue Breite setzen */

      y1 = r2->g_y + r2->g_h;	/* Untere Seite vereinigen */
      y2 = r1->g_y + r1->g_h;
      if (y2 < y1)
        y2 = y1;
      if (r2->g_y > r1->g_y)	/* Obere Seite vereinigen */
        r2->g_y = r1->g_y;
      r2->g_h = y2 - r2->g_y;	/* Neue H\"ohe setzen */
    }
}


bool rc_equal(const GRECT *r1, const GRECT *r2)
/*********************************************/
{
  return r1->g_x == r2->g_x && r1->g_y == r2->g_y
      && r1->g_w == r2->g_w && r1->g_h == r2->g_h;
}


bool rc_rinr(const GRECT *r1, const GRECT *r2)	/* r1 in r2 */
/********************************************/
{
  return r1->g_x >= r2->g_x && r1->g_x + r1->g_w <= r2->g_x + r2->g_w
      && r1->g_y >= r2->g_y && r1->g_y + r1->g_h <= r2->g_y + r2->g_h;
}


void hide(void)
/*************/
{
  v_hide_c(GLOB vdi_hand);
}

void show(void)
/*************/
{
  v_show_c(GLOB vdi_hand, 1);
}


Aint wo_find(const OBJECT *tree, Aint mx, Aint my, GRECT *g, Aint obj,
            Aint xoff, Aint yoff, Aint parent, Aint foundobj)
{
  GRECT r;
  
  while (obj != parent && obj >= 0)
  {
    r.g_x = xoff + tree[obj].ob_x;
    r.g_y = yoff + tree[obj].ob_y;
    r.g_w = tree[obj].ob_width;
    r.g_h = tree[obj].ob_height;
    if (rc_inside(mx, my, &r))
    {
      foundobj = obj;
      *g = r;
    }
    if (tree[obj].ob_head >= 0)
      wo_find(tree, mx, my, g, tree[obj].ob_head, r.g_x, r.g_y, obj, foundobj);
    obj = tree[obj].ob_next;
  }
  return foundobj;
}

Aint wobjc_find(const OBJECT *tree, Aint mx, Aint my, GRECT *g)
/**********************************************************/
{
  return wo_find(tree, mx, my, g, 0, 0, 0, -1, -1);
}


void wobjc_change(OBJECT *tree, Aint obj, Aint newstate)
/****************************************************/
{
  Aint oldstate;

  oldstate = tree[obj].ob_state;
  if (oldstate != newstate)
  {
    objc_change(tree, obj, 0, GRECT(desk), newstate, TRUE);
  }
}


bool wmenu_tnormal(Aint obj, bool normal)
/**************************************/
{
  if (obj >= 0)
  {
    menu_tnormal(popuptree, obj, normal);
    return TRUE;
  }
  return FALSE;
}

bool wmenu_disabled(Aint obj)
/**************************/
{
  if (popuptree[obj].ob_state & DISABLED)
    return TRUE;
  else
    return FALSE;
}



static void wm_save(void)
{
  long size, osbufsize = 0;
  void *osbuf = NULL;
  Aint  diff;
  union {
    long l;
    struct {
      Aint high;
      Aint low;
    } w;
  } adr, sz;

  /*
  ** Hole Adresse des Betriebssystembuffers f\"ur Men\"us und Alerts
  */
  if (wind_get(0, WF_SCREEN, &adr.w.high, &adr.w.low,
               &sz.w.high, &sz.w.low))
  {
    if (adr.l != 0)
    {
      osbuf = (void *) adr.l;
      if (sz.l == 0)	/* Blitter-TOS-Bug */
        osbufsize = 8000;
      else
        osbufsize = sz.l;
    }
  }

  saverect.g_x = popuptree[ROOT].ob_x;
  saverect.g_y = popuptree[ROOT].ob_y;
  saverect.g_w = popuptree[ROOT].ob_width;
  saverect.g_h = popuptree[ROOT].ob_height;
  /* Es sollte m\"oglichst ohne Shiftoperationen im vro_cpyfm() gehen... */
  saverect.g_x--;
  /* Obere Pixelzeile auch saven (wird dadurch eins h\"oher) */
  saverect.g_y--;
  saverect.g_h++;

  diff = saverect.g_x & 0xf;	/* Bits seit der letzten Wortgrenze */
  saverect.g_x &= 0xfff0;	/* Abrunden */
  saverect.g_w += 2 + diff + 0xf;	/* Linker und rechter Rand je ein Pixel */
  saverect.g_w &= 0xfff0;
  saverect.g_h++;	/* Unten noch die zus\"atzliche Zeile mitnehmen */
  savepxy[0] = saverect.g_x;
  savepxy[1] = saverect.g_y;
  savepxy[2] = saverect.g_x + saverect.g_w - 1 + 2;
  savepxy[3] = saverect.g_y + saverect.g_h - 1 + 2;
  savepxy[4] = saverect.g_x & 0xf;	/* Ganz nach links schieben */
  savepxy[5] = 0;			/* ...aber dasselbe Bitoffset */
  savepxy[6] = savepxy[4] + saverect.g_w - 1 + 2;
  savepxy[7] = saverect.g_h - 1 + 2;
  saveform.fd_w       = (savepxy[6] + 15) & 0xfff0;
  saveform.fd_h       = saverect.g_h;
  saveform.fd_nplanes = _GemParBlk.global[10]; /* Anzahl Planes */
  saveform.fd_stand   = 0;
  saveform.fd_wdwidth = saveform.fd_w/16;
  saveform.fd_r1 = saveform.fd_r2 = saveform.fd_r3 = 0;
  size = 2L * (long) saveform.fd_wdwidth * (long) saveform.fd_h
         * (long) saveform.fd_nplanes;

  if (size > osbufsize)	/* Kann der AES-Buffer benutzt werden? */
  {
    buf = Malloc(size);
    if (buf == NULL)
    {
      Bconout(2, 7);
      saveform.fd_addr = NULL;
      return;
    }
    saveform.fd_addr = buf;
  }
  else
    saveform.fd_addr = osbuf;

  hide();
  vro_cpyfm(GLOB vdi_hand, S_ONLY, savepxy, &screen, &saveform);
  show();
}


static void wm_restore(void)
{
  Aint pxy[8], *spxy = savepxy;

  pxy[4] = *spxy++;	/* Beide Rechtecke vertauschen */
  pxy[5] = *spxy++;
  pxy[6] = *spxy++;
  pxy[7] = *spxy++;
  pxy[0] = *spxy++;
  pxy[1] = *spxy++;
  pxy[2] = *spxy++;
  pxy[3] = *spxy++;

  hide();
  if (saveform.fd_addr != NULL)
    vro_cpyfm(GLOB vdi_hand, S_ONLY, pxy, &saveform, &screen);
  if (buf != NULL)
  {
    Mfree(buf);
    buf = NULL;
  }
  show();
}


static void wm_dropdown(Aint obj)
{
  if (obj < 0)	/* Ausserhalb, dann warte auf Betreten */
  {
    objc_xywh(popuptree, ROOT, &mouse1);
    flag1 = M1_ENTER;
  }
  else
  {
    objc_xywh(popuptree, obj, &mouse1);
    flag1 = M1_EXIT;
  }
  if (obj != eobj)
  {
    if (eobj >= 0)
      wobjc_change(popuptree, eobj, NORMAL);
    if (obj >= 0)
      wobjc_change(popuptree, obj, SELECTED);
    eobj = obj;
  }
}


Aint do_menu(void)
/***************/
{
  Aint msg[8], obj, mx, my, mb;
  Aint events, dummy;
  Aint quit = 0;

  wind_update(BEG_MCTRL);

  eobj = -1;

  wm_save();
  graf_mkstate(&mx, &my, &mb, &dummy);
  if ((mb & 1) == 0)
  {
    wind_update(END_MCTRL);
    return -1;
  }
  objc_draw(popuptree, ROOT, MAX_DEPTH, GRECT(desk));
  wm_dropdown(eobj);

  while (!quit)
  {
    events = wait_multi(MU_M1 | MU_BUTTON, 1, 0x1, 0,
			flag1, GRECT(mouse1),
			FALSE, 0,0,0,0,
			msg,
			0, 0,
			&mx, &my, &mb, &dummy, &dummy, &dummy);
    if (events & MU_BUTTON)
      quit = 1;
    if (events & MU_M1)
    {
      obj = objc_find(popuptree, ROOT, MAX_DEPTH, mx, my);
      wm_dropdown(obj);
    }
  }

  wm_restore();

  /*
  ** Warte, bis Button losgelassen
  */
  wind_update(END_MCTRL);
  if (eobj < 0)
    return -1;
  else
    return eobj - 1;
}


Aint popup(/*const*/ OBJECT *ptree, Aint pobj, /*const*/ char **str, Aint defval)
/****************************************************************************/
{
  static const bfobspec myobspec = {'\0', -1, 1, 0, 0, 0, 0};
  static const OBJECT tpl = {-1, -1, -1, G_STRING, SELECTABLE, NORMAL,
			     0, 0, 0, 0, 0};
  Aint width, height, i;

  height = ptree[pobj].ob_height;
  popuptree[ROOT].ob_height = 0;
  popuptree[ROOT].ob_width = width = ptree[pobj].ob_width;
  objc_offset(ptree, pobj, &popuptree[ROOT].ob_x, &popuptree[ROOT].ob_y);
  popuptree[ROOT].ob_y -= defval * height;
  /* SELECTED and CHECKED should not be inherited */
  popuptree[ROOT].ob_state = ptree[pobj].ob_state & ~SELECTED & ~CHECKED;
  popuptree[ROOT].ob_flags = ptree[pobj].ob_flags;
  popuptree[ROOT].ob_next  = -1;
  popuptree[ROOT].ob_head  = 1;
  popuptree[ROOT].ob_type  = G_BOX;
  popuptree[ROOT].ob_spec.obspec = myobspec;

  /* Build popup objects */
  i = 0;
  while (*str != NULL)
  {
    i++;
    popuptree[i] = tpl;
    popuptree[i].ob_next = i + 1;
    STRING(popuptree, i) = *str;
    popuptree[i].ob_x = 0;
    popuptree[i].ob_y = (i - 1) * height;
    popuptree[i].ob_width = width;
    popuptree[i].ob_height = height;
    str++;
  }
  
  /* Fix last obj and root */
  popuptree[i].ob_next = ROOT;
  popuptree[i].ob_flags |= LASTOB;
  popuptree[ROOT].ob_height = i * height;
  popuptree[ROOT].ob_tail = i;

  /* Assure that the popup is fully visible */
  if (popuptree[ROOT].ob_y <= GLOB desk.g_y)
    popuptree[ROOT].ob_y = GLOB desk.g_y + 1;
  /* 3: Rahmenbreite */
  if (popuptree[ROOT].ob_y + popuptree[ROOT].ob_height + 3
      > GLOB desk.g_y + GLOB desk.g_h)
  {
    popuptree[ROOT].ob_y = GLOB desk.g_y + GLOB desk.g_h
                           - popuptree[ROOT].ob_height - 3;
  }
  
  return do_menu();
}


