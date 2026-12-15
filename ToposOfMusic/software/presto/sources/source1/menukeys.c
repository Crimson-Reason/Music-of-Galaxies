/********************************************************************\
* MENUKEYS.C - Tastenverarbeitung und Men\"usimulation               *
*                                                                    *
* (c) 1990 Marcel Waldvogel, H\"agetstalstr. 37, CH-8610 Uster       *
* Durchsuchen des Men\"ubaumes mit freundlicher Hilfe von Urs M\"uller.*
\********************************************************************/

/*
** - key_init() muss vor Verwendung der weiteren Funktionen aufgerufen
**   werden. Die ap_id wird f\"ur das Versenden der Message ben\"otigt.
**   key_init() darf beliebig oft aufgerufen werden.
** - key_upper() verwandelt das \"ubergeben Zeichen unter Beachtung der
**   Umlaute in einen Grossbuchstaben.
** - key_search() durchsucht den Men\"ubaum nach einem bestimmten String
**   und versendet eine entsprechende MN_SELECTED-Message.
**   Falls der Eintrag gefunden wurde, wird 0 zur\"uckgeliefert, sonst
**   der \"ubergebene retval.
** - key_code() wird mit dem von evnt_multi()/evnt_keybd() erhaltenen
**   Tastencode gef\"uttert.
**   - Falls der Tastencode direkt ein g\"ultiges ASCII-Zeichen
**     (z.B. f\"ur einen Editor) ist, wird dieser zur\"uckgeliefert.
**   - Falls der Tastencode eine Taste des Cursorblocks, ESC, TAB,
**     DELETE, BACKSPACE, ENTER oder RETURN ist, wird deren Scancode,
**     verODERt mit KEY_SCAN und allf\"alligerweise KEY_CONTROL
**     und/oder KEY_SHIFT zur\"uckgeliefert.
**   - Sonst (bei Funktionstasten, [Alt]-, [Ctrl]- und [Ctrl-Shift]-
**     Kombinationen mit den \"ubrigen Tasten) wird key_search() mit
**     dem gebildeten String aufgerufen. Diese Suche kann wird nur
**     durchgef\"uhrt, wenn der Parameter menutree != NULL ist.
**
**  Wie ich leider feststellen musste, kann der Messagebuffer
**  durch den Autorepeat der Tasten \"uberlaufen, falls sonst
**  noch Messages (z.B. Redraws) versendet werden. Ein solcher
**  \"Uberlauf hat den Programmabsturz zufolge. Deshalb werden
**  die Messages nicht mehr mit appl_write() verschickt, obwohl
**  diese Methode \"ausserst elegant war.
**
** key_search() und key_code() sollten nur bei aktivem wind_update()
** (Zustand BEG_UPDATE) aufgerufen werden.
*/

/*
 * $Log:	menukeys.c,v $
 * Revision 14.13  92/07/19  00:24:08  marcel
 * *** empty log message ***
 * 
 * Revision 14.11  92/06/09  03:22:07  marcel
 * First revision with RCS IDs
 * 
 */

#ifndef	NORCSID
static char rcsid[] = "$Header: /home/mwa/Atari/Presto/RCS/menukeys.c,v 14.13 92/07/19 00:24:08 marcel Exp $";
#endif

#include "system.h"

#include <stddef.h>		/* NULL */
#include <tos.h>		/* KEYTAB, Keytbl() */
#include <aes.h>		/* OBJECT, menu_tnormal(), appl_write() */

#include "menukeys.h"
#include "global.h"
#include "proto.h"


/****** Typen und Variablen *****************************************/

#define AVAIL(obj) !(obj->ob_state & DISABLED || obj->ob_flags & HIDETREE)

static const char *unshift, *shift, *capslock;

/********************************************************************\
* Initialisiert einige globale Variablen			     *
\********************************************************************/
void key_init(void)
{
  void *minus1 = (void *) -1;
  KEYTAB *keytab;

  keytab   = Keytbl(minus1, minus1, minus1);
  unshift  = keytab->unshift;	/* Tastaturtabellen merken */
  shift    = keytab->shift;
  capslock = keytab->capslock;
}


/********************************************************************\
* Wandelt nach Grossbuchstaben (beachtet Umlaute)		     *
\********************************************************************/
char key_upper(char c)
{
  static const char uppertab[] =
  {
    '€', '\232', '', 'ƒ', '\216', '¶', '', '€',	/* 0200..0207 */
    'ˆ', '‰', 'Š', '‹', 'Œ', '', '\216', '',	/* 0210..0217 */
    '', '‘', '’', '“', '\231', '•', '–', '—',	/* 0220..0227 */
    '˜', '\231', '\232', '›', 'œ', '', 'ž', 'Ÿ',	/* 0230..0237 */
    ' ', '¡', '¢', '£', '¥', '¥', '¦', '§',	/* 0240..0247 */
    '¨', '©', 'ª', '«', '¬', '­', '®', '¯',	/* 0250..0257 */
    '·', '¸', '²', '²', 'µ', 'µ', '¶', '·',	/* 0260..0267 */
    '¸', '¹', 'º', '»', '¼', '½', '¾', '¿',	/* 0270..0271 */
    'Á', 'Á'
  };

  if (c >= 'a' && c <= 'z')
    return c - 'a' + 'A';
  if (c >= '\200' && c <= '\271')
    return uppertab[c - '\200'];
  else
    return c;
}


/********************************************************************\
* Testet, ob der String key ganz hinten in menutree vorkommt (Leer-      *
* zeichen d\"urfen noch dahinter stehen). Direkt davor muss noch ein   *
* Leerzeichen stehen. Lokale Funktion.				     *
\********************************************************************/
static bool key_right(const char *entry, const char *key)
{
  const char *entryptr = entry,
             *keyptr   = key;

  while (*entryptr != '\0')
    entryptr++;			/* entryptr an den Schluss des Strings */
  while (*(--entryptr) == ' ');	/* von rechts erstes Zeichen suchen */

  while (*keyptr != '\0')		/* Stringende suchen */
    keyptr++;
  keyptr--;			/* Wieder aufs letzte Zeichen */

  /*
  ** - Sind noch Zeichen zu vergleichen (keyptr >= key)?
  ** - Ist nachher noch mindestens ein Zeichen im Men\"utext,
  **   da davor ein Leerzeichen stehen muss (entryptr > entry)?
  ** - Sind die beiden Zeichen gleich (*keyptr == *entryptr--)?
  **
  ** entryptr wird immer zur\"uckgez\"ahlt, da es nach Vergleichsende auf
  ** dem Leerzeichen vor dem Tastenstring stehen sollte.
  ** keyptr wird nur zur\"uckgez\"ahlt, wenn der Vergleich erfolgreich war,
  ** daran ist das erfolgreiche Ende zu erkennen.
  */
  while (keyptr >= key && entryptr > entry && *keyptr == *entryptr--)
    keyptr--;

  /*
  ** Alles \"uberpr\"uft, und steht vor dem Tastentext im Men\"u noch ein Space?
  */
  if (keyptr < key && *entryptr == ' ')
    return TRUE;
  else
    return FALSE;
}


/********************************************************************\
* Durchsucht den Men\"ubaum tree nach dem String key. key muss in      *
* einem Dropdown-Eintrag ganz rechts stehen (siehe key_right).       *
* Als Men\"ubaum ist auch NULL erlaubt. Dann passiert einfach nichts.  *
* Kann auch vom Hauptprogramm her aufgerufen werden, falls weitere   *
* Tasten behandelt werden sollen (z.B. key_search(tree, "HELP");)    *
* Sollte nur bei aktivem wind_update(BEG_UPDATE) aufgerufen werden.  *
\********************************************************************/
Aint key_search(char *key, Aint retval)
{
  bool desk = TRUE;
  Aint  menubar, menutitle, dropdown, entry;
  OBJECT *obj;

  if (key == NULL)			/* Was soll denn das? */
    return retval;

  menubar   = menutree[menutree->ob_head].ob_head; /* Obj: Men\"uzeile */
  menutitle = menutree[menubar].ob_head;       /* Obj: Titel in Men\"uzeile */
  dropdown  = menutree[menutree->ob_tail].ob_head; /* Obj: Ein Dropdown */
  entry     = menutree[dropdown].ob_head;      /* Obj: Eintrag im Dropdown */

  do{					/* F\"ur alle Titeln */
    obj = &menutree[menutitle];
    if (AVAIL(obj) && entry != -1)	/* Titel ok? Hat es Eintr\"age? */
    {
      do{
        obj = &menutree[entry];
        if (AVAIL(obj)
            && (obj->ob_type == G_STRING || obj->ob_type == G_BUTTON)
            && key_right(obj->ob_spec.free_string, key))
        {
          /* send_selected(menutitle, entry); */
#ifdef NOTPRESTO
          menu_tnormal(obj, menutitle, FALSE);
#endif
          hndl_menu(menutitle, entry);
          return 0;		/* Aufgabe erf\"ullt */
        }
        entry = obj->ob_next;		/* Zum n\"achsten Eintrag */
        /*
        ** Bis alle Eintr\"age durch sind, aber im ersten Men\"u ("DESK")
        ** nur den ersten Eintrag \"uberpr\"ufen, also ohne ACCs.
        */
      }while (entry != dropdown && !desk);
      desk = FALSE;
      menutitle = menutree[menutitle].ob_next;	/* Zum n\"achsten Titel */
      dropdown  = menutree[dropdown].ob_next;
      entry     = menutree[dropdown].ob_head;
    }
  }while (menutitle != menubar);	/* Alle Men\"utitel getestet? */
  return retval;
}


/********************************************************************\
* Parameter: Keycode (Highbyte: Scan, Lowbyte: ASCII)		     *
*	     Men\"ubaum (kann auch NULL sein, wenn kein Men\"u durch-    *
*	     sucht werden soll.					     *
*								     *
* R\"uckgabe:							     *
* -1:	  "Unvorhergesehener Fall", sollte nicht passieren, ausser   *
*	  es wurde eine v\"ollig neuartige Tastenkombination gedr\"uckt. *
* 0:	  Nichts zu verarbeiten. Entweder wurde der Tastencode       *
*	  als Men\"upunkt interpretiert, oder eine normale Taste mit   *
*	  ASCII-Code 0 wurde gedr\"uckt. (Aufrufer muss nichts tun)    *
* 1..255: ASCII-Code						     *
* >=256:  Falls KEY_SCAN gesetzt ist, steht im Lowbyte der Scancode  *
*         der Taste, zus\"atzlich sind noch (wenn n\"otig) die Werte von *
*	  KEY_CONTROL, KEY_ALTERNATE und/oder KEY_SHIFT hineinge-    *
*	  ODERt.						     *
*	  Falls KEY_SCAN nicht gesetzt ist, ist mindestens eines von *
*	  KEY_CONTROL, KEY_ALTERNATE oder KEY_SHIFT gesetzt, und im  *
*	  Lowbyte befindet sich der ASCII-Code.			     *
\********************************************************************/
Aint key_code(unsigned Aint keycode)
{
  unsigned char buf[5], c;
  unsigned char *text = buf;
  unsigned Aint  scan1;
  unsigned Aint  scan  = keycode >> 8;
  unsigned char ascii = keycode & 0xff;

  scan1 = scan;	/* Sichern */
  /*
  ** Falls Scancode == 0 (z.B. durch Makrorekorder oder
  ** Alt-Zehnerblock), dann ASCII-Code zur\"uckgeben (der in diesem
  ** Fall mit dem keycode identisch ist).
  */
  if (scan == 0)
    return ascii;

  /*
  ** Einige weiteren \"ublichen Tasten
  */
  switch (scan)
  {
#if WANDLECONTROL
  case CTRLHOME:
  		if (ascii == 0)
  		  return CLRHOME | KEY_SCAN | KEY_CONTROL;
  		else
  		  return CLRHOME | KEY_SCAN | KEY_CONTROL | KEY_SHIFT;
  case CTRLLINKS:
  		if (ascii == 0)
  		  return LINKS | KEY_SCAN | KEY_CONTROL;
  		else
  		  return LINKS | KEY_SCAN | KEY_CONTROL | KEY_SHIFT;
  case CTRLRECHTS:
  		if (ascii == 0)
  		  return RECHTS | KEY_SCAN | KEY_CONTROL;
  		else
  		  return RECHTS | KEY_SCAN | KEY_CONTROL | KEY_SHIFT;
#else /* !WANDLECONTROL */
  case CTRLHOME:
  case CTRLLINKS:
  case CTRLRECHTS:
#endif
  case HELP:
  case UNDO:
  case INSERT:
  case CLRHOME:
  case AUF:
  case LINKS:
  case RECHTS:
  case AB:	if (ascii == 0)
		  return scan | KEY_SCAN;
		if (ascii > ' ')
		  return scan | KEY_SCAN | KEY_SHIFT;
		else
		  return scan | KEY_SCAN | KEY_SHIFT | KEY_CONTROL;
  case BACKSPACE:
  case ESC:
  case TAB:
  		return scan | KEY_SCAN;
  case DELETE:	if (ascii == DEL)
  		  return scan | KEY_SCAN;
  		else
  		  return scan | KEY_SCAN | KEY_CONTROL;
  case RETURN:
  case ENTER:	if (ascii == CR)
  		  return scan | KEY_SCAN;
  		else
  		  return scan | KEY_SCAN | KEY_CONTROL;
  }

  /*
  ** Funktionstasten und Shift-Funktionstasten.
  ** Falls SF-Taste, zuerst Shift-Symbol eintragen und dann
  ** Scancode in den F-Tastenbereich bringen.
  */
  if (scan >= SF1 && scan <= SF10)
  {
    *text++ = SHIFTCHAR;
    scan = scan - SF1 + F1;
  }
  if (scan >= F1 && scan <= F10)
  {
    *text++ = 'F';
    if (scan == F10)
    {
      *text++ = '1';			/* "10" anh\"angen */
      *text++ = '0';
    }
    else
      *text++ = scan - F1 + '1';	/* F-Tastennummer eintragen */
    *text++ = '\0';			/* String abschliessen */
    return key_search(buf, scan1 | KEY_SCAN);
  }

  /*
  ** Oberste Reihe des Alphablockes mit Alternate:
  ** [Alt-1] bis [Alt-9], [Alt-0], [Alt-ž], [Alt-']
  ** (Die Tasten k\"onnen auf anderen Tastaturen anders benannt sein)
  ** Der Scancode von ALTAPOSTROPH ist gr\"osser als 128!
  */
  if (scan >= ALT1 && scan <= ALTAPOSTROPH)
  {
    *text++ = '\007';			/* Alternate-Symbol */
    *text++ = capslock[scan - ALT1 + 2];
    *text++ = '\0';
    return key_search(buf, buf[1] | KEY_ALTERNATE);
  }

  /*
  ** Sonstige Taste/Tastenkombination:
  ** - mit Alt
  ** - mit Ctrl
  ** - mit Ctrl-Shift (nicht bei A-Z)
  ** - ganz normal (auch Tasten mit Spezialzeichen < ' ', wie LED-Ziffern)
  */
  if (ascii >= ' ')			/* Trivialer Fall */
    return ascii;			/* Zeichen \"ubernehmen */
  if (scan >= 128)			/* Index out of Range */
    return -1;				/* Keine Ahnung... */

#if KOMISCH
  if (ascii == 0 && (unshift[scan] == '2'
      || shift[scan] == '2' || capslock[scan] == '2'))
    return key_search("^2", '2' | KEY_CONTROL);
  if (ascii == 0x1e && (unshift[scan] == '6'
      || shift[scan] == '6' || capslock[scan] == '6'))
    return key_search("^6", '6' | KEY_CONTROL);
  if (ascii == 0x1f && (unshift[scan] == '-'
      || shift[scan] == '-' || capslock[scan] == '-'))
    return key_search("^-", '-' | KEY_CONTROL);
#endif

  if (ascii != '\0' && (unshift[scan] == ascii
      || shift[scan] == ascii || capslock[scan] == ascii))
    return ascii;			/* Spezialzeichen auf Tastatur */
  buf[0] = SHIFTCHAR;			/* Shift, Ctrl, Char, '\0' */
  buf[1] = CTRLCHAR;
  buf[2] = key_upper(unshift[scan]);
  buf[3] = '\0';
  if (buf[2] == 0)			/* Irgendwas komisches */
    return -1;
  if (ascii == (unshift[scan] & 0x1f))	/* ^unshift? */
    return key_search(&buf[1], buf[2] | KEY_CONTROL);
  if (ascii == (shift[scan] & 0x1f))	/* ^shift? */
  {
    c = key_upper(shift[scan]);
    if (((c ^ buf[2]) & 0x1f) != 0)	/* c&0x1f == buf[2]&0x1f? */
    {
      buf[2] = c;
      return key_search(&buf[1], buf[2] | KEY_CONTROL);
    }
    else
      return key_search(buf, buf[2] | KEY_SHIFT | KEY_CONTROL);
  }
  if (ascii == (capslock[scan] & 0x1f))	/* ^capslock? */
    return key_search(&buf[1], buf[2] | KEY_CONTROL);
  if (ascii == 0)
  {
    buf[1] = ALTCHAR;
    return key_search(&buf[1], buf[2] | KEY_ALTERNATE);
  }
  else
  {
    buf[2] = ascii | '@';
    return key_search(&buf[1], buf[2] | KEY_CONTROL);
  }
}

