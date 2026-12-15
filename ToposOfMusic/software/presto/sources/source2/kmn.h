/*
** Strukturdefinitionen fuer die Noten
** 
** Die Begriffe DOWN und UP sind jeweils unterschiedlich gewaehlt:
** - km_isupwards() sagt, ob der Kopf oben ist
** - D und U bei den Noten zeigt an, in welche Richtung der Hals zeigt
**
** (c) 1993 Marcel Waldvogel
*/

#ifndef KMN_H
#define KMN_H

#define PRINTER_DEVICE	21		/* Geraetenummer des Druckers */
#define PRINTER_SCALE	3		/* Ungerade (da auch Linienbreite!) */
#define SC_X0		(work_out[0]-PRINTER_SCALE*(1+DR))
#define SC_X1		((work_out[0]-PRINTER_SCALE*(5*71+1+DR+DR)))
#define SC_Y0		DR /*(work_out[1]-PRINTER_SCALE*DR)*/

#define X0	km_x0
#define Y0	km_y0
#define X1	km_x1
#define YV	(Y0 - 32 - 4 * H)	/* Violinsystem */
#define YB	(Y0 + 32)		/* Basssystem */
#define DY	148			/* Distanz von oben */
#define DH	260			/* Gesamthoehe der Notenzeile */
#define DR	10			/* Rechter Rand beim Drucken */
#define KP_Y0	(-16)			/* Oberer Rand beim Drucken */

#define W	8			
#define H	8			/* Abstand der Notenlinien */
#define H_2	(H/2)
#define DS	0			/* Abstand hinter dem System */
#define DT	2			/* Abstand hinter dem Taktmass */
#define DW	1			/* Abstand zwischen den Noten */
#define DP	8			/* Abstand zwischen den Pausen */
#define DD	2			/* Abstand zwischen den Dots */
#define DSW	1			/* Abstand zwischen den Vorzeichen */

#define AUXL	2			/* Breite der Auxlines */
#define AUXR	2
#define TAKTL	0			/* Abstand vor/nach dem Takt */
#define TAKTR	4

#define MERGE	9			/* Distanz, bis zu welcher Notendist */
					/* vertikal verschmolzen werden */
#define SPLIT	34			/* Splitpoint */

#define DBAX	11			/* Verschiedene Offsets fuer Boegen */
#define DBEX	(-11)
#define DBY	3

#define NOTEBASE	0
#define INVBASE		(NOTEBASE + 16)
#define SIGNBASE	(INVBASE + 6)
#define PAUSEBASE	(SIGNBASE + 3)
#define SYSTEMBASE	(PAUSEBASE + 8)
#define DOTBASE		(SYSTEMBASE + 1)
#define BOWBASE		(DOTBASE + 1)

typedef enum{
  N1U = NOTEBASE, N1D, N2U, N2D, N4U, N4D, N8U, N8D, N16U, N16D,
  	    N32U, N32D, N64U, N64D, N128U, N128D,
  I1U = INVBASE, I1D, I2U, I2D, I4U, I4D,
  SNULL = SIGNBASE, SBE, SHASH,
  P1 = PAUSEBASE, P2, P4, P8, P16, P32, P64, P128,
  SYS = SYSTEMBASE,
  D1 = DOTBASE,
  BAU = BOWBASE, BAD, BEU, BED,
} INDICES;

typedef struct{
  Aint x,y,w,h;
  Aint dh;
} NOTENPOS;

typedef struct{
  Aint time;
  Aint takt;
  Aint offset;
  Aint width;
#ifdef MUSIK_H
  TAKT_EVENT *tae;
#else
  void *tae;
#endif
} TAKTPOS;

extern const NOTENPOS np[];
extern bool km_overflow, km_printing;
extern Aint km_x0, km_y0, km_x1;

#endif
