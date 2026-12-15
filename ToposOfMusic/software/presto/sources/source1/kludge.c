/*
 * kludge.c: wind_update()-Vorsaetze
 *
 * $Log:	kludge.c,v $
 * Revision 14.11  92/06/09  03:22:03  marcel
 * First revision with RCS IDs
 * 
 */

#ifndef	NORCSID
static char rcsid[] = "$Header: /home/marcel/Atari/Presto/RCS/kludge.c,v 14.11 92/06/09 03:22:03 marcel Exp $";
#endif

#define KLUDGE_C

#include "system.h"

#include "ftools.h"	/* printf() f\"ur check*()	*/
#include <aes.h>	/* wind_update(), {BEG,END}_{MCTRL,UPDATE} */
#include "mdz71.h"	/* check*()	*/
#include <stdlib.h>
#include "global.h"	/* TRUE		*/
#include "proto.h"	/* my_wind_{update,reset}	*/

#define RESET (-1)

Aint my_wind_update(Aint mode)
{
  static Aint ucnt = 0, mcnt = 0;
  Aint oldu, oldm;

  switch (mode)
  {
  case RESET:		oldu = ucnt;
  			oldm = mcnt;
  			for (; ucnt > 0; ucnt--)
  			  wind_update(END_UPDATE);
  			for (; mcnt > 0; mcnt--)
  			  wind_update(END_MCTRL);
  			/* Erst jetzt check()en, da es returnen kann */
  			check2(oldu != 0 || oldm != 0, "(my_wind_update) RESET: Remaining UPDATE %d, MCTRL %d", oldu, oldm);
  			return 1;
  case BEG_UPDATE:	ucnt++;
  			break;
  case END_UPDATE:	check0(ucnt == 0, "(my_wind_update) END_UPDATE");
  			ucnt--;
  			break;
  case BEG_MCTRL:	mcnt++;
  			break;
  case END_MCTRL:	check0(mcnt == 0, "(my_wind_update) END_MCTRL");
  			mcnt--;
  			break;
  default:		check(TRUE, "(my_wind_update) Wrong mode %d", mode);
  }
  return wind_update(mode);
}

void my_wind_reset(void)
{
  my_wind_update(RESET);
}


#undef free
#undef malloc

typedef struct{
  size_t	size;
  Aint		freeCount;
  long		magic;
}MALLOCHEAD;

#define MAGIC 0x98532819L

/* Illegal Opcode */
#ifdef Atari
static void illegal(void) 0x4afc;
#endif

#ifdef FREE
void my_free(void *ptr)
{
  MALLOCHEAD *mh;
  
  mh = &((MALLOCHEAD *)ptr)[-1];

  /* Should have been allocated by us and not yet freed */
  if (mh->magic != MAGIC || mh->freeCount != 0)
    illegal();
  mh->freeCount++;
  free(mh);
}

void *my_malloc(size_t size)
{
  MALLOCHEAD *mh = malloc(size + sizeof(MALLOCHEAD));
  
  if (mh == NULL)
    return mh;
  /* Is it still in use? */
  if (mh->magic == MAGIC && mh->freeCount != 1)
    illegal();

  mh->magic = MAGIC;
  mh->freeCount = 0;
  mh->size = size;  
  return &mh[1];
}

void my_malloced(void *ptr)
{
  MALLOCHEAD *mh;
  
  if (ptr == NULL)
    return;
  
  mh = &((MALLOCHEAD *)ptr)[-1];
  /* Should have been allocated by us and not yet freed */
  if (mh->magic != MAGIC || mh->freeCount != 0)
    illegal();
}
#else
void *my_malloc(size_t size)
{
  return malloc(size);
}

void my_free(void *ptr)
{
  free(ptr);
}

#endif
