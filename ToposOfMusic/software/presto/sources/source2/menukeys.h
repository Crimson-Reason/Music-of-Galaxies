/*
** Headerdatei f\"ur MENUKEYS.C
**
** $Header: /home/mwa/Atari/Presto/RCS/menukeys.h,v 14.11 92/06/09 02:43:15 marcel Exp $
**
** $Log:	menukeys.h,v $
 * Revision 14.11  92/06/09  02:43:15  marcel
 * First revision with RCS IDs
 * 
*/


/*
** Das nachfolgende Flag entscheidet, ob ^2, ^6 und ^- speziell
** behandelt werden sollen. Sie werden (zumindest vom deutschen TOS)
** mit den v\"ollig unverst\"andlichen und unsystematischen ASCII-Codes
** 0, 30, 31 (respektive) versehen. (Auch im Zehnerblock)
*/
#define KOMISCH		1

/*
** Das nachfolgende Flag entscheidet, ob CTRLLINKS, CTRLRECHTS und
** CTRLHOME so bleiben sollen (0) oder in z.B. LINKS | KEY_CONTROL
** gewandelt werden sollen (1).
*/
#define WANDLECONTROL	1

/*
** Einige wichtige Scancodes
**
** Nettes Detail: Bei INSERT und AUF (nicht jedoch bei AB) gibt es
** zus\"atzlich zu SHIFT auch noch SHIFT-CONTROL, nicht jedoch CONTROL.
*/
#define ESC		0x01
#define BACKSPACE	0x0e
#define TAB		0x0f
#define RETURN		0x1c	/* ASCII != 13	-> mit CTRL	*/
#define CLRHOME		0x47	/* ASCII != 0	-> CLR		*/
#define AUF		0x48	/* ASCII != 0	-> mit SHIFT	*/
				/* ASCII < ' '	-> auch mit CTRL*/
#define LINKS		0x4b	/* ASCII != 0	-> mit SHIFT	*/
#define RECHTS		0x4d	/* ASCII != 0	-> mit SHIFT	*/
#define AB		0x50	/* ASCII != 0	-> mit SHIFT	*/
#define INSERT		0x52	/* ASCII != 0	-> mit SHIFT	*/
				/* ASCII < ' '	-> auch mit CTRL*/
#define DELETE		0x53	/* ASCII != 127	-> mit CTRL	*/
#define UNDO		0x61
#define HELP		0x62
#define ENTER		0x72	/* ASCII != 13	-> mit CTRL	*/
#define CTRLLINKS	0x73
#define CTRLRECHTS	0x74
#define CTRLHOME	0x77	/* ASCII != 0	-> mit SHIFT	*/

#define F1		0x3b
#define F2		0x3c
#define F3		0x3d
#define F4		0x3e
#define F5		0x3f
#define F6		0x40
#define F7		0x41
#define F8		0x42
#define F9		0x43
#define F10		0x44

/*
** Einige hinzugeoderte Bits
*/
#define KEY_SCAN	0x100
#define KEY_SHIFT	0x200
#define KEY_CONTROL	0x400
#define KEY_ALTERNATE	0x800

/*
** Die intern ben\"otigten Scancodes
*/
#define SF1		0x54
#define SF10		0x5d
#define ALT1		0x78	/* Spezialbehandlung f\"ur diese */
#define ALTAPOSTROPH	0x83	/* Tastenreihe */

#define ALTCHAR		'\007'	/* Alternate-Symbol als char */
#define ALTSTR		"\007"	/* Alternate-Symbol als String */
#define SHIFTCHAR	'\001'	/* Shift-Symbol */
#define SHIFTSTR	"\001"
#define CTRLCHAR	'^'	/* Ctrl-Symbol */
#define CTRLSTR		"^"

#define CR		13
#define DEL		127

