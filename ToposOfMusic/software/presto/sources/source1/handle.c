/*
 * handle.c: Der Eventdispatcher
 *
 * $Log:	handle.c,v $
 * Revision 14.11  92/06/09  03:22:01  marcel
 * First revision with RCS IDs
 * 
 */

#ifndef	NORCSID
static char rcsid[] = "$Header: /home/marcel/Atari/Presto/RCS/handle.c,v 14.11 92/06/09 03:22:01 marcel Exp $";
#endif

#include "system.h"

#include "stddef.h"
#include "aes.h"
#ifdef Atari
#include "menukeys.h"
#endif
#include "presto.h"
#include "global.h"
#include "proto.h"

static Aint *buf;

static bool menu;

void hndl_menu(Aint title, Aint entry)
/**********************************/
{
  if (buf == NULL)
    return;
  buf[0] = MN_SELECTED;
  buf[1] = gl_apid;
  buf[2] = 0;
  buf[3] = title;
  buf[4] = entry;
  buf[5] = buf[6] = buf[7] = 0;
  menu = TRUE;
}


Aint hndl_key(Aint event, Aint *key, Aint msg[8])
/*******************************************/
{
#ifdef Atari
  Aint altmsg[8];

  /* Nothing to do for us */
  if (!(event & MU_KEYBD))
    return event;
  
  /* Is the buffer free? */
  if (event & MU_MESAG)
  {
    /* Don't send another event (to prevent an overflo) */
    if (msg[0] == MN_SELECTED)
      buf = NULL;
    else
      buf = altmsg;
  }
  else
    buf = msg;
  menu = FALSE;

  key_init();
  *key = key_code(*key);	/* May call hndl_menu() */

  if (*key == (KEY_SCAN | UNDO))
    hndl_menu(KUNDO, KUNDO);

  /* Was it a menu key? */
  if (menu)
  {
    if (buf == msg)
    {
      event |= MU_MESAG;
      /* Do not respond while menu is down (waeh!) */
      wind_update(BEG_UPDATE);
      wind_update(END_UPDATE);
    }
    else
      if (buf == altmsg)
        appl_write(gl_apid, (Aint)sizeof(altmsg), altmsg);
  }
  buf = NULL;
#endif /* Atari */
  return event;
}
