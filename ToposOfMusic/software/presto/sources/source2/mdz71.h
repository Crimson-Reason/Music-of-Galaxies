/*
** MDZ71.H  header fuer globale Definitionen
**
** $Header: /home/marcel/Atari/Presto/RCS/mdz71.h,v 14.11 92/06/09 02:43:14 marcel Exp $
**
** $Log:	mdz71.h,v $
 * Revision 14.11  92/06/09  02:43:14  marcel
 * First revision with RCS IDs
 * 
*/

#ifndef MDZ71_H
#define MDZ71_H

#define MAX_POLY_PKT 100 /* Anzahl Polygonpunkte */


/* ----------------------------------------------------------------------- */
/* zur Visualisierung von Ton-Ereignissen auf dem Bildschirm               */
/* werden folgende Ausgabe-Bilder unterschieden                            */
/* ----------------------------------------------------------------------- */

#define BKEY         9    /* Keyboard-Input-Score */
#define BUNDO	    10	  /* UNDO-Register */
#define BVSCORE (BSCORE+1)/* Virtuelle Score */

/* ----------------------------------------------------------------------- */
/* Definitionen zur Einfaerbung von Gebieten im Operating-Score            */
/* ----------------------------------------------------------------------- */

#define EINSATZZEIT      0	/* Indizes */
#define DAUER            1
#define TONHOEHE         2
#define LAUTSTAERKE      3

#define FAERB_LOESCHEN   4
#define FAERB_SOUND      5
#define FAERB_PLAY       6
#define FAERB_MOVE	 7


/* ----------------------------------------------------------------------- */
/* Definitionen zur Auswahl von Standard-Transformationen                  */
/* ----------------------------------------------------------------------- */

#define NON_STANDARD 0
#define STRECK_X     1
#define STRECK_Y     2

/* ----------------------------------------------------------------------- */
/* Einige nette Resourcefunktionen                                         */
/* ----------------------------------------------------------------------- */

#define TEDINFO(t,o)   (t[o].ob_spec.tedinfo)
#define PTEXT(t,o)     (t[o].ob_spec.tedinfo->te_ptext)
#define PTMPLT(t,o)    (t[o].ob_spec.tedinfo->te_ptmplt)
#define STRING(t,o)    (t[o].ob_spec.free_string)

/* \"Ubergibt ein GRECT als einzelne Parameter */
#define GRECT(g)   	 (g).g_x,  (g).g_y,  (g).g_w,  (g).g_h
#define GRECTVAR(g)	&(g).g_x, &(g).g_y, &(g).g_w, &(g).g_h

/* ----------------------------------------------------------------------- */
/* Etwas aehnliches wie ASSERT                                             */
/* ----------------------------------------------------------------------- */

#ifndef NDEBUG

#define check0(expr, msg)\
  if (expr)\
  {\
    printf("\033H\033p" msg "\033q");\
    graf_mouse(ARROW, NULL);\
    return 0;\
  }
#define check(expr, msg, a)\
  if (expr)\
  {\
    printf("\033H\033p" msg "\033q", a);\
    graf_mouse(ARROW, NULL);\
    return 0;\
  }
#define check_(expr, msg, a)\
  if (expr)\
  {\
    printf("\033H\033p" msg "\033q", a);\
    graf_mouse(ARROW, NULL);\
    return;\
  }
#define check2(expr, msg, a, b)\
  if (expr)\
  {\
    printf("\033H\033p" msg "\033q", a, b);\
    graf_mouse(ARROW, NULL);\
    return 0;\
  }
#define check3(expr, msg, a, b, c)\
  if (expr)\
  {\
    printf("\033H\033p" msg "\033q", a, b, c);\
    graf_mouse(ARROW, NULL);\
    return 0;\
  }

#else

#define check0(expr, msg)
#define check_(expr, msg, a)
#define check(expr, msg, a)
#define check2(expr, msg, a, b)
#define check3(expr, msg, a, b, c)

#endif

/* ----------------------------------------------------------------------- */

#endif MDZ71_H

