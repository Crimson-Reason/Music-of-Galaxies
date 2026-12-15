/*
 * mpopup.c: Die wichtigsten Shortcuts f\"ur die Popup-Menus
 *
 * $Log:	mpopup.c,v $
 * Revision 14.11  92/06/09  03:22:21  marcel
 * First revision with RCS IDs
 * 
 */

#ifndef	NORCSID
static char rcsid[] = "$Header: /home/marcel/Atari/Presto/RCS/mpopup.c,v 14.11 92/06/09 03:22:21 marcel Exp $";
#endif

#include "system.h"

#include <aes.h>
#include <stddef.h>

#include "musik.h"
#include "global.h"
#include "mdz71.h"
#include "presto.h"
#include "proto.h"


static /*const*/ char *achs6popstr[] =
#ifdef GERMAN
    { " E.zeit/H\224he",    " E.zeit/Dauer",    " E.zeit/Lautst\204rke",
      " Dauer/H\224he",     " Lautst\204rke/H\224he", " Lautst\204rke/Dauer",  NULL };
#else
    { " Onset/Pitch",    " Onset/Duration",  " Onset/Loudness",
      " Duration/Pitch", " Loudness/Pitch",  " Loudness/Duration", NULL };
#endif
static const struct {int x,y;} achs6popxy[6] =
    {{EINSATZZEIT,TONHOEHE}, {EINSATZZEIT,DAUER}, {EINSATZZEIT,LAUTSTAERKE},
     {DAUER,TONHOEHE}, {LAUTSTAERKE,TONHOEHE}, {LAUTSTAERKE,DAUER}};
static /*const*/ char *achs3popstr[] =
#ifdef GERMAN
    { " H\224he",  " Dauer",    " Lautst\204rke", NULL };
#else
    { " Pitch", " Duration", " Loudness",   NULL };
#endif
static const Aint achs3popval[] =
    { TONHOEHE, DAUER, LAUTSTAERKE };


char *o_get6popupstr(void)
/************************/
{
  Aint  idx;

  idx = 0;
  while (achs6popstr[idx] != NULL)
  {
    if (GLOB achsenx == achs6popxy[idx].x
     && GLOB achseny == achs6popxy[idx].y)
      return achs6popstr[idx] + 1;
    idx++;
  }
  return "???";
}


char *o_get3popupstr(void)
/************************/
{
  Aint  idx;

  idx = 0;
  while (achs3popstr[idx] != NULL)
  {
    if (GLOB grachse == achs3popval[idx])
      return achs3popstr[idx] + 1;
    idx++;
  }
  return "???";
}

bool o_6popup(OBJECT *tree, Aint obj, OBJECT *other_tree, Aint other_obj)
/*********************************************************************/
{
  Aint popret;

  popret = popup(tree, obj, achs6popstr, 0);
  if (popret >= 0 
   && (GLOB achsenx != achs6popxy[popret].x
       || GLOB achseny != achs6popxy[popret].y))
  {
    GLOB achsenx = achs6popxy[popret].x;
    GLOB achseny = achs6popxy[popret].y;
    other_tree[other_obj].ob_spec.free_string =
      tree[obj].ob_spec.free_string = achs6popstr[popret] + 1;
    objc_draw(tree, obj, MAX_DEPTH, GRECT(GLOB desk));
    o_update(GLOB achsenx, GLOB achseny);
    return TRUE;
  }
  else
    return FALSE;
}


bool o_3popup(OBJECT *tree, Aint obj, OBJECT *other_tree, Aint other_obj)
/*********************************************************************/
{
  Aint popret;

  popret = popup(tree, obj, achs3popstr, 0);
  if (popret >= 0 && GLOB grachse != achs3popval[popret])
  {
    o_3popup_nopopup(tree, obj, other_tree, other_obj, popret);
    return TRUE;
  }
  else
    return FALSE;
}

void o_3popup_nopopup(OBJECT *tree, Aint obj,
                      OBJECT *other_tree, Aint other_obj, Aint popret)
{
  GLOB grachse = achs3popval[popret];
  other_tree[other_obj].ob_spec.free_string =
    tree[obj].ob_spec.free_string = achs3popstr[popret] + 1;
  objc_draw(tree, obj, MAX_DEPTH, GRECT(GLOB desk));
}
