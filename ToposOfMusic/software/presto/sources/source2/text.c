/*
 * Routinen zur Bearbeitung von Kommentaren
 *
 * (c) 1993 Marcel Waldvogel
 */

#include "system.h"

#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <aes.h>
#include <vdi.h>

#include "presto.h"
#include "musik.h"
#include "mdz71.h"
#include "global.h"
#include "proto.h"
#include "timemap.h"
#include "update.h"


Aint tx_vertpos(Aint bild, Aint index)
{
  if (bild == BTIMMAPK)
    return 399 - TIMEMAPK_Y - 46 + 6 + 6*index;
  else
    return T_YMIN + 22 + 18*index;
}

Aint tx_index(Aint y)
{
  Aint index;

  index = (y - T_YMIN - 22) / 17;
  if (index < 0)
    index = 0;
  else if (index > 6)
    index = 6;
  return index;
}

void tx_update(Aint bild, Aint time)
{
  TEXT_EVENT *tee;
  Aint w,h,bw,bh;
  Aint pxy[4];

  /* Waehle Font */  
  if (bild == BTIMMAPK)
  {
    vst_height(GLOB vdi_hand, 4, &w, &h, &bw, &bh);
    pxy[0] = TIMEMAPK_X;
    pxy[1] = 399 - TIMEMAPK_Y - 46;
    pxy[2] = TIMEMAPK_X + 567;
    pxy[3] = 399 - TIMEMAPK_Y;
  }
  else
  {
    pxy[0] = T_XMIN;
    pxy[1] = T_YMIN;
    pxy[2] = T_XMAX - 1;
    pxy[3] = T_YMAX;
  }
  vs_clip(GLOB vdi_hand, 1, pxy);
  

  tee = GLOB xscore.tee_beg;
  while (tee != NULL)
  {
    if (tee->time >= time && tee->time < time + 568)
      v_gtext(GLOB vdi_hand, tee->time - time + T_XMIN - 1,
              tx_vertpos(bild, tee->hoehe), tee->text);
    tee = tee->next;
  }

  if (bild == BTIMMAPK)
    vst_height(GLOB vdi_hand, 13, &w, &h, &bw, &bh);
  vs_clip(GLOB vdi_hand, 0, pxy);
}

bool tx_click(Aint x, Aint y, Aint but)
{
  Aint time, index;
  TEXT_EVENT *tee, *tee_neu;
  GRECT g;
  
  index = tx_index(y);
  time = x - T_XMIN + 1 + scale_time();
  
  /* Suche den Event */
  tee = GLOB xscore.tee_beg;
  while (tee != NULL && !(tee->time <= time && time < tee->time + 8 * tee->length
      && tee->hoehe == index))
    tee = tee->next;
  
  if (but & 0x01)
  {
    if (tee == NULL)
    {
      /* Neuen erzeugen */
      tee_neu = malloc(sizeof(TEXT_EVENT));
      if (tee_neu == NULL)
      {
        nomem();
        return FALSE;
      }
      /* Struct fuellen */
      tee_neu->time = time;
      tee_neu->hoehe = index;
      memset(tee_neu->text, '\0', TEXT_LENGTH);
      tee_neu->length = 0;
      tee_neu->prev = tee_neu->next = NULL;

      /* Korrekte Position finden (previous) */
      tee = GLOB xscore.tee_beg;
      while (tee != NULL && tee->next != NULL && tee->next->time <= time)
        tee = tee->next;
      /* Einfuegen */
      if (tee == NULL)
      {
        /* zuvorderst einfuegen */
        GLOB xscore.tee_beg = tee_neu;
      }
      else
      {
        /* Inmitten all' der anderen */
        tee_neu->next = tee->next;
        tee_neu->prev = tee;
        if (tee->next != NULL)
          tee->next->prev = tee_neu;
        tee->next = tee_neu;
      }
      tee = tee_neu;
    }
    /* Dessen Text aendern */
    strcpy(PTEXT(GLOB btimmapg, BCOMMENT), tee->text);

    /* Objekt sichtbar machen und editieren */
    objc_xywh(GLOB btimmapg, BCOMMENT, &g);
    GLOB btimmapg[BCOMMENT].ob_flags &=~HIDETREE;
    objc_draw(GLOB btimmapg, ROOT, MAX_DEPTH, GRECT(g));
    editone(GLOB btimmapg, BCOMMENT);

    /* Objekt unsichtbar machen */
    GLOB btimmapg[BCOMMENT].ob_flags |= HIDETREE;
    objc_draw(GLOB btimmapg, ROOT, MAX_DEPTH, GRECT(g));

    /* Text zurueckholen und dafuer sorgen, dass er nicht leer ist */
    memset(tee->text, '\0', TEXT_LENGTH); /* Zuerst Muell loswerden */
    if (PTEXT(GLOB btimmapg, BCOMMENT)[0] == '\0')
      strcpy(tee->text, "^");
    else
      strcpy(tee->text, PTEXT(GLOB btimmapg, BCOMMENT));
    tee->length = (Aint)strlen(tee->text);
  }
  else
  {
    /* Loeschen */
    if (tee != NULL)
    {
      /* Aushaengen */
      if (tee->prev != NULL)
        tee->prev->next = tee->next;
      else
        GLOB xscore.tee_beg = tee->next;
      if (tee->next != NULL)
        tee->next->prev = tee->prev;
      free(tee);
    }
    else
      return FALSE;
  }
  return TRUE;
}


void tx_rsc_init(void)
{
  GLOB btimmapg[BCOMMENT].ob_flags |= HIDETREE;
}

void tx_init(void)
{
  TEXT_EVENT *tee, *tee_pre;

  tee = GLOB xscore.tee_beg;
  while (tee != NULL)
  {
    tee_pre = tee;
    tee = tee->next;
    free(tee_pre);
  }
  GLOB xscore.tee_beg = NULL;
}

void tx_erase(Aint a, Aint e)
{
  TEXT_EVENT *tee_pos, *tee_pre, *tee_next;
  
  /*
  ** Zuerst die Noten l\"oschen
  */
  tee_pos = GLOB xscore.tee_beg;
  while (tee_pos != NULL && tee_pos->time < a)
    tee_pos = tee_pos->next;

  if (tee_pos != NULL)
  {
    tee_pre = tee_pos->prev;

    /*
    ** L\"oschen (alle Noten!)
    */
    while (tee_pos != NULL && tee_pos->time < e)
    {
      tee_next = tee_pos->next;
      free(tee_pos);
      tee_pos = tee_next;
    }

    /*
    ** Wieder zusammenh\"angen
    */
    if (tee_pre != NULL)
      tee_pre->next = tee_pos;
    else
      GLOB xscore.tee_beg = tee_pos;
    if (tee_pos != NULL)
      tee_pos->prev = tee_pre;
  }
}

bool tx_load(FILE *fp_in, long count, long refnum, Aint offset, Aint endtime)
{
  TEXT_EVENT *tee_pre, *tee, *tee_neu;
  
  /* Unknown type? */
  if (refnum != 0)
    return FALSE;

  /* Alle unnoetigen Eintraege loeschen */
  tx_erase(offset + 1, endtime);

  count /= TEE_SIZE;
  tee_pre = NULL;
  tee = GLOB xscore.tee_beg;
  while (tee != NULL && tee->time <= offset) /* First at offset+1 */
  {
    tee_pre = tee;
    tee = tee->next;
  }

  /* Read events */
  while (count--)
  {
    tee_neu = malloc(sizeof(TEXT_EVENT));
    if (tee_neu == NULL)
    {
      nomem();
      return FALSE;
    }
    if (fread(tee_neu, TEE_SIZE, 1, fp_in) != 1)
      return FALSE;
    tee_neu->time += offset;
    /* Shall it be inserted? */
    if (tee_neu->time < endtime)
    {
      tee_neu->prev = tee_pre;
      tee_neu->next = tee;
      if (tee_pre != NULL)
        tee_pre->next = tee_neu;
      else
        GLOB xscore.tee_beg = tee_neu;
      if (tee != NULL)
        tee->prev = tee_neu;
      tee_pre = tee_neu;
    }
    else
      free(tee_neu);
  }
  return TRUE;
}

static long tx_count_within(Aint a, Aint e)
{
  long count = 0;
  TEXT_EVENT *tee;
  
  tee = GLOB xscore.tee_beg;
  while (tee != NULL)
  {
    if (a <= tee->time && tee->time < e)
      count++;
    tee = tee->next;
  }
  return count;
}


#ifndef DEMO
bool tx_store(FILE *fp_out, Aint a, Aint e)
{
  Aint offset;
  long count;
  CHUNK_HEADER chunk;
  TEXT_EVENT *tee, tee_write;
  
  if (a == 0)
  {
    offset = 0;
    e = 11360;
  }
  else
    offset = a - 1;
  count = tx_count_within(a, e);
  if (count > 0)
  {
    /* Save this one */
    strncpy(chunk.type, M_TEXT, sizeof(chunk.type));
    chunk.refnum = 0;
    chunk.size = count * TEE_SIZE;
    if (fwrite(&chunk, sizeof(chunk), 1, fp_out) != 1)
      return FALSE;
    
    tee = GLOB xscore.tee_beg;
    while (tee != NULL)
    {
      if (a <= tee->time && tee->time < e)
      {
        tee_write = *tee;
        tee_write.time -= offset;
        if (fwrite(&tee_write, TEE_SIZE, 1, fp_out) != 1)
          return FALSE;
      }
      tee = tee->next;
    }
  }
  return TRUE;
}

#endif /*DEMO*/
