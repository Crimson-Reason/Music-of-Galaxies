/*
 * Verwaltung der Drum Map
 *
 * (c) 1993 Marcel Waldvogel
 */

#include "system.h"

#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <aes.h>

#include "presto.h"
#include "musik.h"
#include "mdz71.h"
#include "global.h"
#include "proto.h"

void dm_init(void)
{
  DRUM_MAP *dru, *pre;
  
  dru = GLOB xscore.dru_beg;
  while (dru != NULL)
  {
    pre = dru;
    dru = dru->next;
    free(pre);
  }
  GLOB xscore.dru_beg = NULL;
}

#ifndef JUNIOR

bfobspec dm_white = {'\0', -1, BLACK, BLACK, 0, 0, WHITE},
         dm_grey  = {'\0', -1, BLACK, BLACK, 0, 4, BLACK};

bool dm_dm(unsigned char chan, unsigned char prog)
{
  DRUM_MAP *dru = GLOB xscore.dru_beg;
  
  while (dru != NULL)
  {
    if (dru->chan == chan && dru->prog == prog)
      return TRUE;
    dru = dru->next;
  }
  return FALSE;
}

unsigned char dm_stom_hoehe(unsigned char chan, unsigned char prog,
                            unsigned char hoehe)
{
  DRUM_MAP *dru = GLOB xscore.dru_beg;
  
  while (dru != NULL)
  {
    if (dru->chan == chan && dru->prog == prog)
      return dru->outnote[hoehe - 1];
    dru = dru->next;
  }
  return stom_hoehe(hoehe);
}

char *dm_inst(unsigned char chan, unsigned char prog,
              unsigned char hoehe)
{
  DRUM_MAP *dru = GLOB xscore.dru_beg;
  
  while (dru != NULL)
  {
    if (dru->chan == chan && dru->prog == prog)
      return dru->name[hoehe - 1];
    dru = dru->next;
  }
  return "Pitch";
}

void dm_name(Aint midinum, char *s)
{
  static char names[12][3] = {
    "A",  "A#", "B",  "C",  "C#", "D",
    "D#", "E",  "F",  "F#", "G",  "G#"
  };
  static char oktaven[11][3] = {
    "-2", "-1", "0", "1", "2", "3", "4", "5", "6", "7", "8"
  };
  
  if (midinum < 0 || midinum > 127)
    *s = '\0';
  else
  {
    /* In der ersten Oktave fehlen 3 Toene */
    midinum += 3;
    strcpy(s, names[midinum % 12]);
    strcat(s, oktaven[midinum / 12]);
  }
}

bool dm_delete(unsigned char chan, unsigned char prog)
{
  /* Loesche den ersten gefundenen; TRUE falls gefunden, FALSE sonst */
  DRUM_MAP *pre, *dru;
  
  pre = NULL;
  dru = GLOB xscore.dru_beg;
  while (dru != NULL)
  {
    if (dru->chan == chan && dru->prog == prog)
    {
      /* Aushaengen */
      if (pre == NULL)
        GLOB xscore.dru_beg = dru->next;
      else
        pre->next = dru->next;
      free(dru);
      return TRUE;
    }
    pre = dru;
    dru = dru->next;
  }
  return FALSE;
}

void dm_insert(DRUM_MAP *new)
{
  /* Fgt ohne Rcksicht auf Duplikate ein */
  new->next = GLOB xscore.dru_beg;
  GLOB xscore.dru_beg = new;
}

#ifndef DEMO
bool dm_store(FILE *fp_out, Aint a, Aint e)
{
  DRUM_MAP *dru;
  CHUNK_HEADER chunk;

  /* First get rid of unused variable warnings */
  a = a; e = e;

  dru = GLOB xscore.dru_beg;
  while (dru != NULL)
  {
    /* Write header */
    strncpy(chunk.type, M_DRUMMAP, sizeof(chunk.type));
    chunk.refnum = 0;
    chunk.size = DRU_SIZE;
    if (fwrite(&chunk, sizeof(chunk), 1, fp_out) != 1)
      return FALSE;

    /* Write data (a header for each, simplifies it and is little
     * overhead because of the huge chunks
     */
    if (fwrite(dru, DRU_SIZE, 1, fp_out) != 1)
      return FALSE;
    
    dru = dru->next;
  }
  return TRUE;
}
#endif

bool dm_load(FILE *fp_in, long count, long refnum, Aint offset, Aint endtime)
{
  DRUM_MAP *dru_neu;
  
  /* First get rid of unused variable warnings */
  count = count; offset = offset; endtime = endtime;
  
  /* Unknown type? */
  if (refnum != 0)
    return FALSE;
  
  dru_neu = malloc(sizeof(DRUM_MAP));
  if (dru_neu == NULL)
  {
    nomem();
    return FALSE;
  }
  if (fread(dru_neu, DRU_SIZE, 1, fp_in) != 1)
    return FALSE;

  /* First delete the old version of this, if any */
  dm_delete(dru_neu->chan, dru_neu->prog);

  /* And then insert the new one */
  dm_insert(dru_neu);

  return TRUE;
}

static Aint dm_offset;
static DRUM_MAP dm;

static void dm_fill(Aint offset, Aint obj0)
{
  Aint i, index;
  
  index = offset + 17;
  /* Fuelle einen einzelnen Block */
  for (i = obj0; i < obj0 + 18 * (DMINNO2 - DMINNO1); i += (DMINNO2 - DMINNO1))
  {
    sprintf(GLOB drummap[i].ob_spec.free_string, "%2d", index + 1);
    dm_name(stom_hoehe(index + 1),
            GLOB drummap[i + DMINT1 - DMINNO1].ob_spec.free_string);
    strcpy(PTEXT(GLOB drummap, i + DMNAME1 - DMINNO1), dm.name[index]);
    if (dm.outnote[index] <= 127)
      sprintf(PTEXT(GLOB drummap, i + DMOUNO1 - DMINNO1),
              "%3d", dm.outnote[index] + 1);
    else
      PTEXT(GLOB drummap, i + DMOUNO1 - DMINNO1)[0] = '\0';
    dm_name(dm.outnote[index],
            GLOB drummap[i + DMOUT1 - DMINNO1].ob_spec.free_string);
    index--;
  }
}

static void dm_unfill(Aint offset, Aint obj0)
{
  Aint i, index;
  
  index = offset + 17;
  /* Lese einen einzelnen Block */
  for (i = obj0; i < obj0 + 18 * (DMINNO2 - DMINNO1); i += (DMINNO2 - DMINNO1))
  {
    strcpy(dm.name[index], PTEXT(GLOB drummap, i + DMNAME1 - DMINNO1));
    dm.outnote[index] = atoi(PTEXT(GLOB drummap, i + DMOUNO1 - DMINNO1)) - 1;
    index--;
  }
}

Aint dm_touchexit(Aint button)
{
  Aint oldoffset;
  
  oldoffset = dm_offset;
  switch (button)
  {
  case DMLEFT:
    if (dm_offset == 71 - 2*18)
      dm_offset = 18;
    else
    {
      dm_offset -= 18;
      if (dm_offset < 0)
        dm_offset = 0;
    }
    break;
  case DMRIGHT:
    dm_offset += 18;
    if (dm_offset > 71 - 2*18)
      dm_offset = 71 - 2*18;
    break;
  case DMLEFT | 0x8000:
    dm_offset = 0;
    break;
  case DMRIGHT | 0x8000:
    dm_offset = 71 - 2*18;
    break;
  }
  if (dm_offset != oldoffset)
  {
    dm_unfill(oldoffset,      DMINNO1);
    dm_unfill(oldoffset + 18, DMINNO19);
    dm_fill(dm_offset,        DMINNO1);
    dm_fill(dm_offset + 18,   DMINNO19);
    objc_draw(GLOB drummap, DMBOX1, MAX_DEPTH, GRECT(GLOB desk));
    objc_draw(GLOB drummap, DMBOX2, MAX_DEPTH, GRECT(GLOB desk));
  }
  return 0;
}

void dm_editchange(Aint button)
{
  GRECT g;
  char buf[5];
  
  dm_name(atoi(PTEXT(GLOB drummap, button)) - 1, buf);
  if (0 != strcmp(buf, GLOB drummap[button + DMOUT1 - DMOUNO1].ob_spec.free_string))
  {
    strcpy(GLOB drummap[button + DMOUT1 - DMOUNO1].ob_spec.free_string, buf);
    objc_xywh(GLOB drummap, button + DMOUT1 - DMOUNO1, &g);
    objc_draw(GLOB drummap, ROOT, MAX_DEPTH, GRECT(g));
  }
}

void dm_edit(unsigned char chan, unsigned char prog)
{
  DRUM_MAP *dru;
  Aint i;
  
  /* Suche passenden */
  dru = GLOB xscore.dru_beg;
  while (dru != NULL && (dru->chan != chan || dru->prog != prog))
    dru = dru->next;

  if (dru == NULL)
  {
    /* Alle Strings loeschen */
    memset(&dm, 0, sizeof(dm));
    dm.chan = chan;
    dm.prog = prog;
    /* Nicht gefunden, neuen kreieren */
    for (i = 0; i < 71; i++)
      dm.outnote[i] = stom_hoehe(i + 1);
  }
  else
    dm = *dru;
  dm_offset = 0;
  
  /* Dialog fuellen */
  sprintf(PTEXT(GLOB drummap, DMCHAN), "%2d", chan);
  sprintf(PTEXT(GLOB drummap, DMPROG), "%2d", prog);
  dm_fill(dm_offset,      DMINNO1);
  dm_fill(dm_offset + 18, DMINNO19);
  
  switch (do_xdialog(GLOB drummap, 0, dm_touchexit))
  {
  case DMOK:
    chan = atoi(PTEXT(GLOB drummap, DMCHAN));
    prog = atoi(PTEXT(GLOB drummap, DMPROG));
    dm_delete(chan, prog);
    dru = malloc(sizeof(DRUM_MAP));
    if (dru != NULL)
    {
      dm_unfill(dm_offset,      DMINNO1);
      dm_unfill(dm_offset + 18, DMINNO19);
      *dru = dm;
      dru->chan = chan;
      dru->prog = prog;
      dm_insert(dru);
    }
    else
      nomem();
    break;
  case DMDELETE:
    chan = atoi(PTEXT(GLOB drummap, DMCHAN));
    prog = atoi(PTEXT(GLOB drummap, DMPROG));
    dm_delete(chan, prog);
    break;
  }
}

#endif /* JUNIOR */
