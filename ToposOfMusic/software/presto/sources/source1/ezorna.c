/*
 * Easy ornament functions
 *
 * (c) 1993 Marcel Waldvogel
 */

#include "system.h"

#include "presto.h"
#include "musik.h"
#include "mdz71.h"

#include <aes.h>
#include <string.h>
#include <stdlib.h>
#include <stddef.h>

#include "global.h"
#include "proto.h"

void clear_oper(void)
{
  Aint pxyarray[10];
  
  pxyarray[0] =  1;
  pxyarray[1] =  1;
  pxyarray[2] =  1;
  pxyarray[3] = 71;
  pxyarray[4] = 71;
  pxyarray[5] = 71;
  pxyarray[6] = 71;
  pxyarray[7] =  1;
  pxyarray[8] =  1;
  pxyarray[9] =  1;
  o_faerb(EINSATZZEIT, GLOB grachse, 5, (POLYGON *)pxyarray, 0, FAERB_LOESCHEN, 0);
}

/* Dieses Register darf nicht ueberschrieben (da nicht mit malloc
 * alloziert), sondern nur als Quellregister verwendet werden!
 */
static NOTE_EVENT einzelnote = {1, 1, 1, 1, 1, FALSE, NULL, NULL};
static REG qr = {1, &einzelnote, &einzelnote};

bool easy_ornament(Aint obj)
{
  Aint oldgrachse, sound;
  Aint offset, count, a, e;
  TAKT_EVENT *tae;
  
  if (GLOB anfang == 0 && obj != LOOP)
  {
    form_alert(1, "[1][|No block defined! ][Cancel]");
    return FALSE;
  }
  
  for (sound = 0; sound < 16; sound++)
    if (GLOB score.enabled[sound])
      break;
  
  if (sound == 16)
  {
    form_alert(1, "[1][|No icons enabled! ][Cancel]");
    return FALSE;
  }
  
  GLOB graphinp[obj].ob_state |= SELECTED;
  objc_draw(GLOB graphinp, obj, MAX_DEPTH, GRECT(desk));

  switch (obj)
  {
  case QUANTL:
  case QUANTR:
    if (GLOB om_nenner <= 0 || GLOB om_zaehler <= 0)
    {
      form_alert(1, "[1][|Invalid ratio! ][Cancel]");
      return FALSE;
    }
    oldgrachse = GLOB grachse;
    GLOB grachse = DAUER;

    /* Berechne Offset */
    tae = get_takt(GLOB anfang);
    offset = (int)(((long)tae->nenner * tae->aufloesung * GLOB om_zaehler)
                   / GLOB om_nenner);
    if (offset > 1)
    {
      /* Nur mit einem offset > 1 bringt's etwas! */
      /* Setze Motiv und Netz */
      einzelnote.time = 1;
      einzelnote.dauer = offset;
      einzelnote.sound = sound + 1;
      if (GLOB anfang != 0)
        qr.time = GLOB anfang;
      else
        qr.time = score_time();
      copy_motiv(&qr, &GLOB motiv);
      GLOB netz.v1.t0 = offset;
      GLOB netz.v1.t1 = 0;
      GLOB netz.v2.t0 = 0;
      GLOB netz.v2.t1 = offset;
      GLOB netz.v1_min = 0;
      GLOB netz.v1_max = (GLOB ende - GLOB anfang) / offset;
      GLOB netz.v2_min = 0;
      GLOB netz.v2_max = 71 / offset;
      
      promille_ornament(obj == QUANTL ? ALTERL : ALTERR,
                        GLOB anfang, GLOB ende, ASBEL, /* EZ und Dauer! */
                        GLOB om_prozent * 10, GLOB om_prozent * 10);
    }
    GLOB grachse = oldgrachse;
    break;
  case QUANTU:	/* up */
  case QUANTD:	/* down */
    swap_motiv(&GLOB oper, &GLOB motiv);
    set_scale(FALSE);	/* Zeichnet immer in GLOB oper (setzt auch GLOB oper.time) */
    swap_motiv(&GLOB oper, &GLOB motiv);
                            /* oben   unten */
    ornament(obj == QUANTU ? ALTERO : ALTERU, GLOB anfang, GLOB ende, ASVER);
    /* kein Unterschied zu ASBEL in diesem Fall */
    break;
  case LOOP:
    if (formular(GLOB loopdial) == LOOK)
    {
      count = atoi(PTEXT(GLOB loopdial, LOCOUNT));
      offset = atoi(PTEXT(GLOB loopdial, LOWIDTH));
      if (count > 0 && offset > 0 && count * offset + score_time() < 11360)
      {
        copy_motiv(&GLOB oper, &GLOB motiv);
        GLOB motiv.time = score_time();

        /* Erstelle Netz */
        GLOB netz.v1.t0 = offset;
        GLOB netz.v1.t1 = 0;
        GLOB netz.v2.t0 = 0;
        GLOB netz.v2.t1 = 0;
        GLOB netz.v1_min = 0;
        GLOB netz.v1_max = count - 1;
        GLOB netz.v2_min = 0;
        GLOB netz.v2_max = 0;

        /* Definiere neue Blockgroesse */
        a = score_time();
        e = a + offset * (count - 1) + 71;
        if (e > 11360)
          e = 11360;
        blk2_draw(scale_time(), a, e);
        
        /* Schiene wird nicht benutzt */
        ornament(OVEREIN, GLOB anfang, GLOB ende, ASBEL);
      }
    }
    break;
  }

  GLOB graphinp[obj].ob_state &= ~SELECTED;
  objc_draw(GLOB graphinp, obj, MAX_DEPTH, GRECT(desk));
  return TRUE;
}

