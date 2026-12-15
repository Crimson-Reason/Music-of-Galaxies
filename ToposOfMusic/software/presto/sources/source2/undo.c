/*
 * undo.c: Verwaltung des UNDO-Puffers
 *
 * $Log:	undo.c,v $
 * Revision 14.11  92/06/09  03:22:41  marcel
 * First revision with RCS IDs
 * 
 */

#ifndef	NORCSID
static char rcsid[] = "$Header: /home/marcel/Atari/Presto/RCS/undo.c,v 14.11 92/06/09 03:22:41 marcel Exp $";
#endif

#include "system.h"

#include "presto.h"
#include "musik.h"
#include "mdz71.h"

#include "ftools.h"
#include <stdlib.h>
#include <stddef.h>
#include <tos.h>
#include <aes.h>

#include "global.h"
#include "proto.h"


static int	undo_reg = -1;


void kill_undo(void)
{
  undo_reg = -1;
  menu_ienable(GLOB menutree, KUNDO, 0);
}

void save4undo(Aint reg)
{
  undo_reg = reg;
  if (reg == BSCORE)
    b_move(reg, BUNDO, IDEN, score_time());
  else
    b_move(reg, BUNDO, IDEN, reg_time(reg));
  menu_ienable(GLOB menutree, KUNDO, 1);
}

bool oper_undo(void)
{
  if (undo_reg == BOPER)
    b_move(BUNDO, BOPER, IDEN, GLOB undo.time);
  else
  {
    Bconout(2, 7);
    return FALSE;
  }
  /* kill_undo(); */
  return TRUE;
}

bool glob_undo(void)
{
  if (undo_reg != -1)
    b_move(BUNDO, undo_reg, IDEN, GLOB undo.time);
  else
  {
    Bconout(2, 7);
    return FALSE;
  }
  kill_undo();
  return TRUE;
}

