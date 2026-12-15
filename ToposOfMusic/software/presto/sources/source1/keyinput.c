/*
 * keyinput.c: Der Einspiel-Bildschirm
 *
 * $Log:	keyinput.c,v $
 * Revision 14.11  92/06/09  03:22:02  marcel
 * First revision with RCS IDs
 * 
 */

#ifndef	NORCSID
static char rcsid[] = "$Header: /home/marcel/Atari/Presto/RPresto/RCS/keyinput.c,v 14.11 92/06/09 03:22:02 marcel Exp $";
#endif

#include "system.h"

#include "portab.h"
#include "ftools.h"
#include <stdlib.h>
#include <string.h>
#include <tos.h>
#include <vdi.h>
#include <aes.h>
#include <linea.h>

#include "menukeys.h"
#include "presto.h"
#include "musik.h"
#include "timemap.h"
#include "mdz71.h"
#include "update.h"

#include "proto.h"
#include "global.h"

/* ------------------------------------------------------------------------ */

void dual_radio(OBJECT *tree, Aint yes, Aint no, Aint flag, Aint show)
{
  objc_change(tree, flag ? yes : no, 0, GRECT(GLOB desk), SELECTED, show);
  objc_change(tree, flag ? no : yes, 0, GRECT(GLOB desk), NORMAL, show);
}

void radio_select(OBJECT *tree, Aint obj, Aint flag, Aint show)
{
  Aint state;
  
  state = tree[obj].ob_state;
  if (flag)
    state |= SELECTED;
  else
    state &= ~SELECTED;
  objc_change(tree, obj, 0, GRECT(GLOB desk), state, show);
}

/* ------------------------------------------------------------------------ */
/* key_input()                                                              */
/* ------------------------------------------------------------------------ */

Aint key_input(void)
{
  Aint found, state;
  char  event;
  Aint maus_x, maus_y, maus_rzust;
  Aint tasta_zust, tasta_code, anz_ged;
  Aint rec, cue;
  bool ende = FALSE;
  

  /*
  * Daf\"ur sorgen, dass kein Men\"u heruntergeklappt ist
  */
  wind_update(BEG_UPDATE);
  wind_update(BEG_MCTRL);
  wind_update(END_UPDATE);
  if (GLOB aufgenommen == 2)
    GLOB aufgenommen = 0;

  /*
  * Die Standardwerte der Variablen "GLOB startbei", "GLOB tempo", "GLOB fff" und "GLOB ppp"
  * in die GEM-Strukturen uebertragen
  */
  GLOB startbei = score_time();
  GLOB tempo    = get_tempo(GLOB startbei);
  GLOB fff      = GLOB keyboard.fff;
  GLOB ppp      = GLOB keyboard.ppp;
  rec           = GLOB keyboard.rec;
  cue           = GLOB keyboard.cue;

  sprintf(PTEXT(GLOB keybinp, FFF), "%2d", GLOB fff);
  sprintf(PTEXT(GLOB keybinp, PPP), "%2d", GLOB ppp);

  /*
  * Aktuelle Orchestrierung kopieren
  */
  p_copy(score_time());

  /*
  * Popups richtig setzen
  */
  set_note_popup(GLOB keybinp, KNOTE);
  set_tonart_popup(GLOB keybinp, KTONART);
  set_scale(TRUE);

  /*
  * Performance-Bausteine auffuellen und alles zeichnen
  */
  perf_update(0);

  radio_select(GLOB keybinp, REC, rec, TRUE);
  radio_select(GLOB keybinp, CUE, cue, TRUE);

  /*
  * Baeume darstellen
  */
  graf_mouse(ARROW, NULL);

  /*
  * noch nicht uebernommenner Keyboard-Input von vorangegangenen
  * Dialogen uebernehmen
  */
/* key_take(); */

  /*
  * Objekte updaten
  */
  dyn_numslide();
  while (!ende)
  {
    /*
    * Solange auf ein Ereignis warten und auswerten
    * bis ABBRUCH-Ereignis eintritt.
    */
    event = evnt_multi(MU_BUTTON | MU_KEYBD, 2, 1, 1,
                       0, 0, 0, 0, 0,
                       0, 0, 0, 0, 0,
                       NULL, 0, 0,
                       &maus_x, &maus_y, &maus_rzust,
                       &tasta_zust, &tasta_code, &anz_ged);
    if (event & MU_BUTTON)
    {
      /*
      * 1. Baum
      */
      found = objc_find(GLOB keybinp, ROOT, 3, maus_x, maus_y);
      if (found > 0)
      {
        state = GLOB keybinp[found].ob_state;
        switch (found)
        {
        case FFF:
          GLOB fff = editone2(GLOB keybinp, FFF);
          if (GLOB fff < GLOB ppp)
          {
            GLOB fff = GLOB ppp;
            sprintf(PTEXT(GLOB keybinp, FFF), "%2d", GLOB fff);
            objc_draw(GLOB keybinp, FFF, 0, GRECT(GLOB desk));
          }
          if (GLOB fff > 71)
          {
            GLOB fff = 71;
            sprintf(PTEXT(GLOB keybinp, FFF), "%2d", GLOB fff);
            objc_draw(GLOB keybinp, FFF, 0, GRECT(GLOB desk));
          }
          GLOB keyboard.fff = GLOB fff;
          dyn_numslide();
          break;
        case PPP:
          GLOB ppp = editone2(GLOB keybinp, PPP);
          if (GLOB ppp < 1)
          {
            GLOB ppp = 1;
            sprintf(PTEXT(GLOB keybinp, PPP), "%2d", GLOB ppp);
            objc_draw(GLOB keybinp, PPP, 0, GRECT(GLOB desk));
          }
          if (GLOB ppp > GLOB fff)
          {
            GLOB ppp = GLOB fff;
            sprintf(PTEXT(GLOB keybinp, PPP), "%2d", GLOB ppp);
            objc_draw(GLOB keybinp, PPP, 0, GRECT(GLOB desk));
          }
          GLOB keyboard.ppp = GLOB ppp;
          dyn_numslide();
          break;
#if 0
        case GRABSCH:
          objc_xywh(GLOB keybinp, INSLIDE, &b);
          graf_rubberbox(b.g_x, b.g_y, 1, b.g_h, &end_br, &end_ho);
          maxsize = GLOB keybinp[DYNSLIDE].ob_width - GLOB keybinp[INSLIDE].ob_x;
          if (end_br < maxsize)
            GLOB keybinp[INSLIDE].ob_width = end_br;
          else
            GLOB keybinp[INSLIDE].ob_width = maxsize;
          objc_draw(GLOB keybinp, DYNSLIDE, 1, GRECT(GLOB desk));
          /* zeichne Rahmen und Slider neu      */
          dyn_slidenum();
          GLOB keyboard.fff = GLOB fff;
          GLOB keyboard.ppp = GLOB ppp;
          break;
        case INSLIDE:
          objc_xywh(GLOB keybinp, INSLIDE, &b);
          do_slider(GLOB keybinp, INSLIDE, DYNSLIDE);
          dyn_slidenum();
          GLOB keyboard.fff = GLOB fff;
          GLOB keyboard.ppp = GLOB ppp;
          break;
#endif
	case KMETRO:
	  GLOB score.metronom = !GLOB score.metronom;
	  metro_menu();
	  objc_draw(GLOB keybinp, KMETRO, MAX_DEPTH, GRECT(GLOB desk));
	  break;
        case REC:
          rec = !rec;
          radio_select(GLOB keybinp, REC, rec, TRUE);
          GLOB keyboard.rec = rec;
          break;
        case CUE:
          cue = !cue;
          radio_select(GLOB keybinp, CUE, cue, TRUE);
          GLOB keyboard.cue = cue;
          break;
        case KTAMAUS:
          GLOB keyboard.ta_maus = !GLOB keyboard.ta_maus;
          radio_select(GLOB keybinp, KTAMAUS, GLOB keyboard.ta_maus, TRUE);
          break;
        case KTAKEYBD:
          GLOB keyboard.ta_keybd = !GLOB keyboard.ta_keybd;
          radio_select(GLOB keybinp, KTAKEYBD, GLOB keyboard.ta_keybd, TRUE);
          break;
        case KNOTE:
	  get_note_popup(GLOB keybinp, KNOTE, 2);
	  key_mask();
	  break;
        case KTONART:
	  get_tonart_popup(GLOB keybinp, KTONART, 0);
	  key_mask();
	  break;
        case KSTART:
          /*
          * Start-Button SELECTED
          */
          objc_change(GLOB keybinp, KSTOP,  0, GRECT(GLOB desk), state & ~SELECTED, 1);
          objc_change(GLOB keybinp, KSTART, 0, GRECT(GLOB desk), state | SELECTED, 1);

          /*
          * Aufnahme-Schleife
          */
          if (GLOB aufgenommen && rec)
          {
            if (form_alert(2,
#ifdef GERMAN
              "[2][|Soll die letzte Aufnahme|\201bernommen werden?][\232bernehmen|L\224schen]") == 1)
#else
              "[2][|Take over the |last recording?][Take over|Reject]") == 1)
#endif
            {
              key_take();
              GLOB aufgenommen = FALSE;
            }
            else
            {
              key_delete();
              GLOB aufgenommen = FALSE;
            }
          }
          b_record(cue, rec, GLOB startbei, GLOB tempo);
          if (rec)
            GLOB aufgenommen = TRUE;
          /*
          * Annahme: obige Routine b_record endete durch
          *          Klick auf die Stop-Taste
          **
          * Stop-Button aufblinken lassen und Start-Taste ruecksetzen
          */
          objc_change(GLOB keybinp, KSTOP,  0, GRECT(GLOB desk), state | SELECTED, 1);
          objc_change(GLOB keybinp, KSTART, 0, GRECT(GLOB desk), state & ~SELECTED, 1);
          break;
        case KSTOP:
          objc_change(GLOB keybinp, KSTOP,  0, GRECT(GLOB desk), state | SELECTED, 1);
          objc_change(GLOB keybinp, KSTART, 0, GRECT(GLOB desk), state & ~SELECTED, 1);
          break;
        case UENEHMEN:
          blink(GLOB keybinp, found);
          key_take();
          GLOB aufgenommen = FALSE;
          break;
        case KILL:
          blink(GLOB keybinp, found);
          key_delete();
          GLOB aufgenommen = FALSE;
          break;
        case KSTR1:
        case KSTR2:
        case KSTR3:
        case KSTR4:
        case KSTR5:
        case KSTR6:
        case KSTR7:
        case KSTR8:
        case KSTR9:
        case KSTR10:
        case KSTR11:
        case KSTR12:
        case KSTR13:
        case KSTR14:
        case KSTR15:
        case KSTR16:
          o_instdial(0, found, state);
          break;
#ifndef JUNIOR
	case KDR9:
	case KDR10:
	case KDR11:
	case KDR12:
	case KDR13:
	case KDR14:
	case KDR15:
	case KDR16:
	  /* Wandle in "konforme" Nummer fuer naechste Operation */
	  found = found - KDR9 + KDR1 + 8 * (KDR2 - KDR1);
	  /* FALL THROUGH */
	case KDR1:
	case KDR2:
	case KDR3:
	case KDR4:
	case KDR5:
	case KDR6:
	case KDR7:
	case KDR8:
	  /* KDR1 -> 0, KDR2 -> 1, ..., KDR16 -> 15 */
	  found = (found - KDR1) / (KDR2 - KDR1);
	  dm_edit(GLOB e_perform.chan[found], GLOB e_perform.prog[found]);
	  perf_update(0);
	  break;
#endif /* JUNIOR */
        case KOK:
          ende = TRUE;
          break;
        }
        left_release();
      }
    }
    if (event & MU_KEYBD)
    {
      /* Nicht key_code() aufrufen, da dieses Men\"us beachtet... */
      if (tasta_code == (UNDO << 8)
       || tasta_code == (RETURN << 8) + '\r'
       || tasta_code == (ENTER << 8) + '\r')
        ende = TRUE;
    }
    /*
    * Ende der "event-multi"-Schleife
    */
  }
  wind_update(END_MCTRL);
  /*
  * Miditime-Cache wird erst hier gel\"oscht, da er zwischen
  * den einzelnen Einspielaufrufen nicht ge\"andert werden kann
  */
  clear_mt(1, 11360);
  left_release();
  return 2; /* Zur\"uck zur Score */
}


/* ------------------------------------------------------------------------ */
/* key_ende(): Test, ob Stop button gedrueckt wurde(kein Warten darauf!)  */
/* ------------------------------------------------------------------------ */

Aint key_ende(Aint init)
{
  static Aint x1, y1, x2, y2;
  Aint        fertig = 0;
  Aint x, y;

  if (init)
  {
     /*
     * berechne die Koordinaten des Stop-Buttons
     */
     objc_offset(GLOB keybinp, KSTOP, &x1, &y1);  /* stehen in der Resc relativ  */
     x2 = GLOB keybinp[KSTOP].ob_width  + x1;      /* zum Vaterobj, die Bildschirmkord */
     y2 = GLOB keybinp[KSTOP].ob_height + y1;      /* muss man so ermitteln.      */
  }                                       /*    Sorry, hat's vergessen!  */
  else
  {
     /*
     * bestimme, ob Stop-Button gedrueckt wurde
     */
     if (maus_status() & 0x01)
     {
        /*
        * linke Taste ist gedrueckt worden -> berechne Position
        */
        x = Vdiesc->gcurx;
        y = Vdiesc->gcury;

        /*
        * bestimme, ob x in [x1..x2] und y in [y1..y2] liegt
        */
        fertig = x1 <= x && x <= x2 && y1 <= y && y <= y2;
     }
  }
  return fertig;
}

/* ------------------------------------------------------------------------ */
/* blink()                                                                  */
/* ------------------------------------------------------------------------ */

void blink(OBJECT *tree, Aint obj)
{
   Aint state;
   
   state = tree[obj].ob_state;
   objc_change(tree, obj, 0, GRECT(GLOB desk), state | SELECTED, 1);
   evnt_timer(100, 0);
   objc_change(tree, obj, 0, GRECT(GLOB desk), state & ~SELECTED, 1);
}

/* --------------------------------------------------------------- */
/*       Slider-Verwaltung                                         */
/* --------------------------------------------------------------- */

void do_slider(OBJECT *tree, Aint child, Aint parent)
{
  GRECT ch, pa;
  Aint x, y;

  objc_xywh(tree, child, &ch);
  objc_xywh(tree, parent, &pa);
  graf_dragbox(ch.g_w, ch.g_h, ch.g_x, ch.g_y,
               GRECT(pa), &x, &y);
  tree[child].ob_x = x - pa.g_x;
  objc_draw(tree, parent, 1, GRECT(GLOB desk));
                 /* zeichne Rahmen und Slider neu      */
}

/* ----------------------------------------------------------- */
/* objc_xywh : Gibt Pointer auf x,y-Koordinate sowie Breite    */
/*             und H\"ohe des spezifizierten Objekts zur\"uck.     */
/* ----------------------------------------------------------- */

void objc_xywh(OBJECT *tree, Aint obj, GRECT *extents)
{
  objc_offset(tree, obj, &extents->g_x, &extents->g_y);
  extents->g_w = tree[obj].ob_width;
  extents->g_h = tree[obj].ob_height;
}


/* ----------------------------------------------------------- */
/* dyn_numslide : Aktualisiert Slider aufgrund von Zahlenfeld- */
/*                eingabe.                                     */
/* ----------------------------------------------------------- */

void dyn_numslide(void)
{
  Aint links, rechts, breite;
  Aint xy[4];

  breite = GLOB keybinp[DYNSLIDE].ob_width;
  links  = umuldiv(GLOB ppp - 1, breite, 71);  /* Wieviele Pixel links  */
  rechts = umuldiv(71 - GLOB fff, breite, 71); /* und rechts vom Slider */
  GLOB keybinp[INSLIDE].ob_width = breite - rechts - links;
  GLOB keybinp[INSLIDE].ob_x = links;
  objc_draw(GLOB keybinp, DYNSLIDE, 1, GRECT(GLOB desk));
              /* zeichne Rahmen und Slider neu      */

  /* Gestrichelte Linien unten zeichnen */
  o_delete();	/* Zeichenbereich l\"oschen */
  xy[1] = O_YMIN;
  xy[3] = O_YMAX;
  vsl_type(vdi_hand, 3); /* Gestrichelt */
  vswr_mode(vdi_hand, MD_TRANS);

  xy[0] = xy[2] = O_XMIN + links;
  v_pline(vdi_hand, 2, xy);

  xy[0] = xy[2] = O_XMAX - rechts;
  v_pline(vdi_hand, 2, xy);

  vsl_type(vdi_hand, 1); /* Durchgezogen */
  vswr_mode(vdi_hand, MD_REPLACE);
}

/**** Rechts und links sind hier unten vertauscht! ****/
/* ----------------------------------------------------------- */
/* dyn_slidenum : Aktualisiert Zahlenfeld GLOB fff u. GLOB ppp aufgrund  */
/*                von Sliderbewegung.                          */
/* ----------------------------------------------------------- */

void dyn_slidenum(void)
{
  Aint breite, links, rechts;

  breite = GLOB keybinp[DYNSLIDE].ob_width;
  rechts = GLOB keybinp[INSLIDE].ob_x;
  links  = breite - rechts - GLOB keybinp[INSLIDE].ob_width;
  GLOB ppp   = rechts * 71 / breite;
  GLOB fff   = (breite - links) * 71 / breite;
  if (GLOB fff < GLOB ppp)
    GLOB fff++;
  if (GLOB fff > 71)
    GLOB fff = 71;
  if (GLOB fff < GLOB ppp)
    GLOB ppp--;
  if (GLOB ppp <= 0)
    GLOB ppp = 1;
  if (GLOB fff == 0)
    GLOB fff++;
  sprintf(PTEXT(GLOB keybinp, FFF), "%2d", GLOB fff);
  sprintf(PTEXT(GLOB keybinp, PPP), "%2d", GLOB ppp);
  objc_draw(GLOB keybinp, FFF, 0, GRECT(GLOB desk));
  objc_draw(GLOB keybinp, PPP, 0, GRECT(GLOB desk));
}

