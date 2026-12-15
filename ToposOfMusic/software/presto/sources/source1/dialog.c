/*
 * dialog.c: Dialoghandling
 *
 * $Log:	dialog.c,v $
 * Revision 14.12  92/06/23  00:35:45  marcel
 * NeXTified, so that it can be compiled on a NeXT
 * 
 * Revision 14.11  92/06/09  03:21:57  marcel
 * First revision with RCS IDs
 * 
 */

#ifndef	NORCSID
static char rcsid[] = "$Id: dialog.c,v 14.12 92/06/23 00:35:45 marcel Exp $";
#endif

#include "system.h"

#include <stddef.h>
#include <aes.h>
#include <tos.h>

#include <tss_lib.h>
#include <treecomp.h>

#include "mdz71.h"
#include "global.h"
#include "proto.h"
#include "menukeys.h"


#ifndef ED_INIT
#define ED_START        EDSTART
#define ED_INIT         EDINIT
#define ED_CHAR         EDCHAR
#define ED_END          EDEND
#endif

#define FMD_FORWARD     4
#define FMD_BACKWARD    5
#define FMD_DEFLT       6



static Aint find_obj(OBJECT *tree, Aint start_obj, Aint which)
{
  Aint obj = 0, flag = EDITABLE, theflag, inc = 1;

  switch (which)
  {
  case FMD_BACKWARD:  inc = -1;
                      obj = start_obj - 1;
                      break;
/* So kann auch das letzte Objekt EDITABLE sein: */
  case FMD_FORWARD:   if (tree[start_obj].ob_flags & LASTOB)
                        obj = start_obj;
                      else
                        obj = start_obj + 1;
                      break;
  case FMD_DEFLT:     flag = DEFAULT;
                      break;
  }

  while (obj >= 0)
  {
    theflag = tree[obj].ob_flags;
    if (theflag & flag && !(theflag & HIDETREE))
      return obj;
    if (theflag & LASTOB)
      obj = -1;
    else
      obj += inc;
  }
  return start_obj;
}

static Aint fm_inifld(OBJECT *tree, Aint start_fld)
{                /* position cursor on */
                 /* the starting field */
  if (start_fld == 0)
    start_fld = find_obj(tree, 0, FMD_FORWARD);
  return start_fld;
}

Aint form_do(OBJECT *tree, Aint start_fld)
/**************************************/
{
  Aint edit_obj;
  Aint next_obj;
  Aint which, cont;
  Aint idx;
  Aint mx, my, mb, ks, kr, br;

  wind_update(BEG_UPDATE);
                 /* set starting field  */
                 /* to edit, if want    */
                 /* first editing field */
                 /* then walk tree      */
  next_obj = fm_inifld(tree, start_fld);
  edit_obj = 0;
                 /* interact with user  */
  cont = 1;
  while (cont)
  {
                 /* position cursor on  */
                 /*   the selected      */
                 /*   editting field    */
    if ((next_obj != 0) && (edit_obj != next_obj))
    {
      edit_obj = next_obj;
      next_obj = 0;
      objc_edit(tree, edit_obj, 0, &idx, ED_INIT);
    }
                 /* wait for mouse or key */
    which = evnt_multi(MU_KEYBD | MU_BUTTON, 
                       0x02, 0x01, 0x01, 
                       0, 0, 0, 0, 0,
                       0, 0, 0, 0, 0,
                       NULL,
                       0, 0,
                       &mx, &my, &mb, &ks, &kr, &br);
                 /* handle keyboard event*/
    if (which & MU_KEYBD)
    {
      switch (kr)
      {
      case UNDO << 8:	cont = FALSE;
			next_obj = 0;	/* Rootobjekt als Merkmal */
			break;
      default:		cont = form_keybd(tree, edit_obj, next_obj,
					  kr, &next_obj, &kr);
			if (kr)
			  objc_edit(tree, edit_obj, kr, &idx, ED_CHAR);
			break;
      }
    }
                 /* handle button event */
    if (which & MU_BUTTON)
    {
      next_obj = objc_find(tree, ROOT, MAX_DEPTH, mx, my);
      if (next_obj == -1)
      {
        Bconout(2, 7);  /* Pieps */
        next_obj = 0;
      }
      else
      {
        /* mwa: disabled TOUCHEXITs were active before! */
        if (tree[next_obj].ob_state & DISABLED)
          next_obj = 0;
        else
          cont = form_button(tree, next_obj, br, &next_obj);
      }
    }
                 /* handle end of field  */
                 /* clean up             */
    if ((!cont) || ((next_obj != 0) && (next_obj != edit_obj)))
    {
#ifndef JUNIOR
      /* Gehoerte nicht hierhin, aber einziger Hook, wo es einfach
       * geht! Neu: Via geeignete Tastenkombination kann die ProgrammID
       * geholt werden!
       */
      if (edit_obj > 0 && tree == GLOB drummap
          && (tree[edit_obj].ob_flags & 0x8000))
      {
        dm_editchange(edit_obj);
        /* 0x10=CAPSLOCK */
        if (ks == (K_RSHIFT | K_ALT | K_CTRL))
          show_protector_info();
      }
#endif
      objc_edit(tree, edit_obj, 0, &idx, ED_END);
    }
  }
  wind_update(END_UPDATE);
                 /* return exit object   */
                 /* hi bit may be set    */
                 /* if exit obj. was     */
                 /* double-clicked       */
  return next_obj;
}

void form_xcenter(OBJECT *tree, Aint *x, Aint *y, Aint *w, Aint *h)
/*************************************************************/
{
  Aint oldx = tree[0].ob_x, oldy = tree[0].ob_y;

  form_center(tree, x, y, w, h);

  /* War vorher schon positioniert, wieder dorthin setzen */
  if (oldx != 0 || oldy != 0)
  {
    /* W\"are es ausserhalb? Nein, dorthin positionieren */
    if (*x + *w + oldx - tree[0].ob_x <= desk.g_x + desk.g_w
     && *x + oldx - tree[0].ob_x >= desk.g_x)
    {
      *x += oldx - tree[0].ob_x;
      tree[0].ob_x = oldx;
    }
    if (*y + *h + oldy - tree[0].ob_y <= desk.g_y + desk.g_h
     && *y + oldy - tree[0].ob_y >= desk.g_y)
    {
      *y += oldy - tree[0].ob_y;
      tree[0].ob_y = oldy;
    }
  }
}


Aint do_xdialog(OBJECT *tree, Aint saveindex, Aint (*touchfunc)(Aint))
/****************************************************************/
{
  GRECT g;
  Aint button, edbut = 0;
  bool ende = FALSE;
#ifndef COMPILE_ONLY_ONCE
  void *buf;
#endif
#ifdef SYNTEX
  Aint oldform;
#endif

  wind_update(BEG_MCTRL);
#ifdef SYNTEX
  oldform = mouse_form(ARROW);
#else
  graf_mouse(ARROW, NULL);  
#endif

#ifdef SAVEINDEX
  tree[ROOT].ob_x = set.dial[saveindex].x;
  tree[ROOT].ob_y = set.dial[saveindex].y;
#endif
  form_xcenter(tree, GRECTVAR(g));

  form_xdial(FMD_START, GRECT(g));
#ifndef COMPILE_ONLY_ONCE
  InitUserBlocks();
  buf = CompileObjectTree(tree, FALSE);
#endif
  objc_draw(tree, ROOT, MAX_DEPTH, GRECT(g));
  while (!ende)
  {
    button = form_do(tree, edbut);
    switch ((unsigned)button)	/* FlugObjekt? */
    {
    case 1:
      /* Fuer editone2 */
      if (tree[1].ob_flags & TOUCHEXIT)
        FlyDial(tree, &g.g_x, &g.g_y, g.g_w, g.g_h);
      else
        ende = TRUE;
      break;
    case 0x8001U:
      ReCenter(tree, &g.g_x, &g.g_y, g.g_w, g.g_h);
      break;
    default:
      if (tree[button & 0x7fff].ob_flags & TOUCHEXIT)
      {
	if (touchfunc != NULL)
	  edbut = touchfunc(button);
	if (edbut < 0)
	  ende = TRUE;
      }
      else
	ende = TRUE;
      break;
    }
  }
  form_xdial(FMD_FINISH, GRECT(g));
#ifndef COMPILE_ONLY_ONCE
  UnCompileObjectTree(tree); /**/
  if (buf != NULL)
    Mfree(buf);
#endif
#ifdef USES_WINDMENU
  rc_union(&g, &dial_rect);	/* Redrawbereich (grob) bestimmen */
#endif
  button &= 0x7fff; /* Bit 15 (Doppelklickflag) ausmaskieren */
  tree[button].ob_state &= ~SELECTED;
#ifdef SYNTEX
  mouse_form(oldform);
#endif
  wind_update(END_MCTRL);

#ifdef SAVEINDEX
  set.dial[saveindex].x = tree[ROOT].ob_x;
  set.dial[saveindex].y = tree[ROOT].ob_y;
#else
  saveindex = saveindex; /*dummy*/
#endif
  return button;
}


Aint do_dialog(OBJECT *tree, Aint saveindex)
/****************************************/
{
  Aint ret;

  /* Wieso ist "(void *) 0" nicht zu (Aint (*)(Aint)) kompatibel??? */
  ret = do_xdialog(tree, saveindex, (Aint (*)(Aint))NULL);
  return ret;
}


#ifndef SAVEINDEX
Aint formular(OBJECT *form)
{
  Aint ret;
  
  ret = do_dialog(form, 0);
  return ret;
}
#endif

