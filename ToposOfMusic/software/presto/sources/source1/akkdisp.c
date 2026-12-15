/*
 * Routinen zur Darstellung der Akkorde
 *
 * (c) 1993 Marcel Waldvogel
 */

#ifndef JUNIOR

#include "system.h"

#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <aes.h>
#include <vdi.h>

#include <tss_lib.h>
#include <treecomp.h>

#include "akkorde.h"
#include "presto.h"
#include "musik.h"
#include "mdz71.h"
#include "global.h"
#include "proto.h"

void ad_show(POLYGON polygon[], Aint anz)
{
  NOTE_EVENT *noe_pos;
  char *ena = GLOB score.enabled;
  bool quit = FALSE;
  char *c, sym1[50], sym2[50], *space;
  bool notenmenge[12], drinnen, found = FALSE, visible = FALSE, redraw;
  Aint i, bass = 71, ref, tmpref;
  Aint ac, awhich, menge;
  size_t length;
  Aint button, edbut = 0;
  GRECT g;
  VEKTOR p;
  AKKORDDESC *ad[MAX_AKK_FOUND], *ak;	/* Sollte reichen */
  static char names[][3] = {
    "D ", "D#", "E ", "F ", "F#", "G ",
    "G#", "A ", "A#", "B ", "C ", "C#"};
  static char nonspacenames[][3] = {
    "D",  "D#", "E",  "F",  "F#", "G",
    "G#", "A",  "A#", "B",  "C",  "C#"};
  static char *refpopup[] = {
    " A ", " A#", " B ", " C ", " C#", " D ",
    " D#", " E ", " F ", " F#", " G ", " G#", NULL};

  /* Noten suchen */
  memset(notenmenge, FALSE, sizeof(notenmenge));
  noe_pos = GLOB oper.noe_beg;
  while (noe_pos != NULL)
  {
    if (ena[noe_pos->sound - 1])
    {
      /*
      ** Test, ob das aktuelle Ereignis angesprochen ist
      */
      o_getpunkt(achsenx, achseny, noe_pos, &p);
      
      /* Markiere alle gefundenen Noten */
      drinnen = inside(p.t0, p.t1, polygon, anz);
      if (drinnen != GLOB inverse)
      {
        notenmenge[(noe_pos->hoehe) % 12] = TRUE;
        /* Fundamentalbass bestimmen */
        if (noe_pos->hoehe < bass)
          bass = noe_pos->hoehe;
        found = TRUE;
      }
    }
    noe_pos = noe_pos->next;
  }

  /* Nichts selektiert */
  if (!found)
    return;
  
  bass = bass % 12;
  ref = bass;
  ac = 0;
  while (!quit)
  {
    /* Neue Menge zu bestimmen? (Referenzton geaendert) */
    if (ac == 0)
    {
#ifdef AKREF	/* Wenn undefiniert ist AKNOTE1 gleichzeitig das Popup */
      /* Referenzton einfuellen */
      PTEXT(GLOB akkorde, AKREF) = names[bass];
#endif
      /* Bestimme die Menge */
      menge = 0;
      for (i = 0; i < 12; i++)
      {
        /* +12, da moduli von negativen Zahlen auch negativ wuerden */
        if (notenmenge[i])
          menge |= 1 << ((i + 12 - ref) % 12);
      }
      
      /* Suche alle passenden */
      length = 0;
      ak = &ak_tw[0];
      while (length == 0 || length == strlen(ak->folge))
      {
        /* Ist ak->menge eine (evt. unechte) Obermenge von menge? */
        if ((ak->menge & menge) == menge)
        {
          ad[ac] = ak;
          /* Merke Laenge, damit abgebrochen wird, sobald die 
           * Kardinalitaet von ak->menge groesser wird
           */
          if (length == 0)
            length = strlen(ak->folge);
          ac++;
        }
        ak++;
      }
      awhich = ac - 1;
    } /* END neuberechnen der Tabelle */
    
    /* Neu anzeigen, zuerst die Notentabelle */
    ak = ad[awhich];
#if AKNOTE1 < AKNOTE12
#error Falsche Sortierreihenfolge in der Resource!
#endif
    /* Alle Buttons loeschen; Inkrement ist in Wirklichkeit eine Subtraktion! */
    for (i = AKNOTE1; i >= AKNOTE12; i += AKNOTE2 - AKNOTE1)
    {
      GLOB akkorde[i].ob_state &= ~SELECTED & ~CHECKED;
      GLOB akkorde[i].ob_spec.free_string = "";
    }
    /* Buttons fuellen */
    c = ak->noten;
    i = 0;
    GLOB akkorde[AKNOTE1].ob_spec.free_string = names[ref];
    /* Ist er in der Menge? */
    if (1 & menge)
      GLOB akkorde[AKNOTE1].ob_state |= SELECTED;
    if (ref == bass)
      GLOB akkorde[AKNOTE1].ob_state |= CHECKED;
    while (*c != '\0')
    {
      i++;
      GLOB akkorde[AKNOTE1 + i * (AKNOTE2 - AKNOTE1)].ob_spec.free_string =
          names[ref + *c];
      /* Ist er in der Menge? */
      if ((1 << *c) & menge)
        GLOB akkorde[AKNOTE1 + i * (AKNOTE2 - AKNOTE1)].ob_state |= SELECTED;
      if ((ref + *c) % 12 == bass)
        GLOB akkorde[AKNOTE1 + i * (AKNOTE2 - AKNOTE1)].ob_state |= CHECKED;
      c++;
    }
    
    /* Dann die Klasse */
    PTEXT(GLOB akkorde, AKKLASS) = ak->klasse;
    
    /* Dann die Symbole */
    if (strlen(ak->folge) != 1) /* Terz? */
      strcpy(sym1, nonspacenames[ref]);
    else
      sym1[0] = '\0';
    strcat(sym1, ak->symbol);
    sym2[0] = '\0';
    space = strchr(sym1, ' ');
    if (space != NULL)
    {
      /* In zwei Strings aufzuteilen? */
      if (strlen(ak->folge) != 1) /* Terz? */
        strcpy(sym2, nonspacenames[ref]);
      /* Kein else noetig, da bereits geloescht */
      strcat(sym2, space + 1);
      *space = '\0';
    }
    (char *)(GLOB akkorde[AKSYM1].ob_spec.userblk->ub_parm) = sym1;
    (char *)(GLOB akkorde[AKSYM2].ob_spec.userblk->ub_parm) = sym2;
    
    /* Dann die Variante */
    sprintf(PTEXT(GLOB akkorde, AKVARIA), "% 3d", awhich + 1);

    /* Dann den Dialog (neu) zeichnen */
    if (!visible)
    {
      /* Erstmalig zeichnen */
      wind_update(BEG_MCTRL);
      form_xcenter(GLOB akkorde, GRECTVAR(g));
      form_xdial(FMD_START, GRECT(g));
      objc_draw(GLOB akkorde, ROOT, MAX_DEPTH, GRECT(g));
      visible = TRUE;
    }
    else
    {
      /* Nur noch redrawen */
      objc_draw(GLOB akkorde, AKBAG,   MAX_DEPTH, GRECT(g));
      objc_draw(GLOB akkorde, AKSYM1,  MAX_DEPTH, GRECT(g));
      objc_draw(GLOB akkorde, AKSYM2,  MAX_DEPTH, GRECT(g));
      objc_draw(GLOB akkorde, AKVARIA, MAX_DEPTH, GRECT(g));
#ifdef AKREF
      objc_draw(GLOB akkorde, AKREF,   MAX_DEPTH, GRECT(g));
#endif
      objc_draw(GLOB akkorde, AKKLASS, MAX_DEPTH, GRECT(g));
    }

    /* Auf Event warten */
    redraw = FALSE;
    while (!quit && !redraw)
    {
      button = form_do(GLOB akkorde, edbut);
      switch ((unsigned)button)	/* FlugObjekt? */
      {
      case 1:
        FlyDial(GLOB akkorde, &g.g_x, &g.g_y, g.g_w, g.g_h);
        break;
      case 0x8001U:
        ReCenter(GLOB akkorde, &g.g_x, &g.g_y, g.g_w, g.g_h);
        break;
      case AKVARIA:
        awhich++;
        if (awhich >= ac)
          awhich = 0;
        redraw = TRUE;
        break;
#ifdef AKREF
      case AKREF:
#else
      case AKNOTE1:
#endif
        tmpref = popup(GLOB akkorde, button, refpopup, 11);
        if (tmpref >= 0)
        {
          ref = (tmpref + 7) % 12;
          redraw = TRUE;
          ac = 0;	/* Auch neu berechnen */
        }
        break;
#ifdef AKREF
      case AKREF | 0x8000U:
#else
      case AKNOTE1 | 0x8000U:
#endif
      case AKVARIA | 0x8000U:
	break;
      default:
        quit = TRUE;
        break;
      }
    } /* WHILE not redraw/quit */
    
  } /* END while !quit */

  form_xdial(FMD_FINISH, GRECT(g));
  button &= 0x7fff; /* Bit 15 (Doppelklickflag) ausmaskieren */
  GLOB akkorde[button].ob_state &= ~SELECTED;
  wind_update(END_MCTRL);
}

#else
/* FALSCHER PROTOTYP! Interessiert bei C allerdings nicht... */
void ad_show(void)
{
}
#endif /*JUNIOR*/
