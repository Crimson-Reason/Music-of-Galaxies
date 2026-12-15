/*
** MUSIK-Header
**
** $Header: /home/marcel/Atari/Presto/RCS/musik.h,v 14.11 92/06/09 02:43:17 marcel Exp $
**
** $Log:	musik.h,v $
 * Revision 14.11  92/06/09  02:43:17  marcel
 * First revision with RCS IDs
 * 
*/

#ifndef MUSIK_H
#define MUSIK_H

/* ----------------------------------------------------------------------- */
/* Definitionen f\"ur MAGIC                                                  */
/* ----------------------------------------------------------------------- */

#define M_PRESTO     "|\\presto/|" /* Backslash ist ein Metazeichen */
#define M_TRAFO	     "|\\presto-trafo/|"
#define M_ORNA_NO_LONGER_IN_USE "|\\presto-ornament/|"
#define M_ORNA       "|\\presto-ornamente/|"
#define M_SUBTEMPO   "TEMPOHIE"	/* V2 of the implementation, not downward compatible */
#define M_CONTROLLER "CONTDATA"
#define M_TEXT       "COMMENTS"
#define M_DRUMMAP    "DRUM MAP"
#define M_END        "ENDOFSTO"

/* ----------------------------------------------------------------------- */
/* Definitionen fuer Timer (200 Hz)                                        */
/* ----------------------------------------------------------------------- */

#define TIMEOUT 10000

#define VBCLOCK (*(const volatile unsigned long *)0x4ba)

/* ----------------------------------------------------------------------- */
/* Definitionen fuer Tempokurven                                           */
/* ----------------------------------------------------------------------- */

#define MT_NONE		0
#define MT_VERTICAL	1
#define MT_HORIZONTAL	2
#define MT_ALL		3

/* ----------------------------------------------------------------------- */
/* Datentypen zur Erfassung des Arbeitszustandes                           */
/* ----------------------------------------------------------------------- */


#define BOOL_DEFINED
typedef enum{FALSE, TRUE} bool;

typedef struct{
  unsigned char		ppp;
  unsigned char		fff;
  unsigned char		cue;
  unsigned char		rec;
  bool			ta_maus, ta_keybd;
  bool			ta_mask[71];
} KEYBOARD;

/* ----------------------------------------------------------------------- */
/* Datentypen zur Speicherung von Ereignissen auf Score-Ebene              */
/* ----------------------------------------------------------------------- */

/*
** die Pointer muessen wegen den Output- und Input-Funktionen in "mfile.c"
** immer am Ende eines structs stehen.
*/

typedef struct note_event{      /* fuer Ton-Ereignisse          */
  unsigned Aint		time;       /* Einsatz-Zeitpunkt            */
  unsigned Aint		dauer;      /* Ton-Dauer                    */

  unsigned char		hoehe;      /* Ton-Hoehe                    */
  unsigned char		laut;       /* Lautstaerke                  */
  unsigned char		sound;      /* Klangfarben-Index            */
  unsigned char		flag;       /* allgemeiner Markierungs-Flag */

  struct note_event	*next, *prev; /* Verweise                     */
} NOTE_EVENT;


typedef struct perf_event{        /* Orchestrierungs-Ereignisse */
  unsigned Aint		time;         /* Einsatz-Zeitpunkt          */

  unsigned char		chan[16];     /* Kanalzuordnung             */
  unsigned char		prog[16];     /* Programmnummer             */
  unsigned char		name[16][16]; /* Instrumentennamen          */

  struct perf_event	*next;        /* Verweis auf Nachfolger       */
  struct perf_event	*prev;        /* Verweis auf Vorgaenger       */
} PERF_EVENT;


typedef struct time_event{        /* fuer Tempowechsel-Ereignisse */
  unsigned Aint		time;        /* Einsatz-Zeitpunkt im Score   */

  unsigned long		realt;       /* Zeitpunkt auf MIDI-Ebene     */
  signed   Aint		tempo;       /* Geschwindigkeit !!!          */

  struct time_event	*next, *prev; /* Verweise                     */
} TIME_EVENT;


typedef struct takt_event{        /* f\"ur Taktereignisse          */
  unsigned Aint		time;        /* Zeitpunkt                   */
  unsigned Aint		zaehler;     /* 4/                          */
  unsigned Aint		nenner;      /*   4-Takt                    */
  unsigned Aint		aufloesung;  /* Anzahl Zeiten pro x-tel     */
  struct takt_event	*next, *prev; /* Verweise                    */
} TAKT_EVENT;

/* ----------------------------------------------------------------------- */
/* Datentypen zur Speicherung von Ereignissen auf MIDI-Ebene               */
/* ----------------------------------------------------------------------- */

typedef struct rec_event{            /* fuer MIDI-Input */
  signed long		time;
  unsigned char		anz;
  unsigned char		dat[3];
  struct rec_event	*next, *prev;
} REC_EVENT;


typedef struct play_event{           /* fuer MIDI-Output */
  signed long		time;
  unsigned char		anz;
  unsigned char		dat[3];
  struct play_event	*next, *prev;
} PLAY_EVENT;

typedef struct mc_event{		/* MIDI-Controllerdaten */
  signed long		time;
  unsigned char		anz;
  unsigned char		dat[9];		/* Regist. Param. MSB/LSB + Data Entry MSB/LSB, */
  					/* je 3 Bytes -> 12 Bytes, dank Running Status */
  					/* nur 9 Bytes */
  struct mc_event	*next, *prev;
} MC_EVENT;

typedef struct prog_event{
  signed long		time;
  unsigned char		anz;
  unsigned char		dat[32];         /* Je zwei Bytes pro Kanal */
  unsigned char		revanz;
  unsigned char		revdat[32];
  PERF_EVENT		*comes_from;
  struct prog_event	*next, *prev;
} PROG_EVENT;

typedef struct metr_event{
  signed long		time;
  unsigned Aint		dat[2];          /* 2 Soundregisterzuweisungen */
  signed   Aint		inc1, inc2, g;   /* Bresenham-Werte */
  struct metr_event	*next, *prev;
} METR_EVENT;



/* ----------------------------------------------------------------------- */
/* Datentypen Score, Opreating-Score usw.                                  */
/* ----------------------------------------------------------------------- */

typedef struct{
  char       magic[10];     /* Kennzeichen beim Laden, ob Datei gueltig */

  char       metronom;      /* Metronom aktiv/passiv                    */
  char       sound;         /* Aktives Instrument                       */
  char       enabled[16];   /* Status der Instrumente                   */

  NOTE_EVENT *noe_beg;      /* Pointer auf die Kette der Ton-Ereignisse */
  NOTE_EVENT *noe_pos;
  long       anz_note;

  PERF_EVENT *pee_beg;      /* Pointer auf die Kette der Performances   */
  PERF_EVENT *pee_pos;
  long       anz_perf;

  TIME_EVENT *tie_beg;      /* Pointer auf die Kette der Tempo-Wechsel  */
  TIME_EVENT *tie_pos;
  long       anz_time;

  TAKT_EVENT *tae_beg;
  TAKT_EVENT *tae_pos;
  long       anz_takt;
} SCORE;

typedef struct{
  unsigned Aint time;        /* Startzeit                                */

  NOTE_EVENT *noe_beg;      /* Pointer auf die Kette der Ton-Ereignisse */
  NOTE_EVENT *noe_pos;
} REG;

typedef struct midi{
  REC_EVENT  *ree_beg, *ree_pos; /* Pointer auf die Kette der MIDI-Inputs */
  PLAY_EVENT *ple_beg, *ple_pos; /* Pointer auf die Kette der MIDI-Outputs */
  PROG_EVENT *pro_beg, *pro_pos; /* Program-Change-Kette */
  METR_EVENT *met_beg, *met_pos; /* Metronom-Click-Kette */
  MC_EVENT   *mc_beg,  *mc_pos;	 /* MIDI-Controllerdaten-Kette */
} MIDI;

/*
** Hier wird die Anzahl der abzuspeichernden
** Bytes je Event-Struct bestimmt.
** Die zwei Pointer werden nicht gespeichert.
** Also jeweils 2 longs weniger = 8 bytes.
** Das funktioniert natuerlich nur, wenn die Pointer
** am Ende des struct definiert sind (siehe musik.h).
*/

#define NOE_SIZE (sizeof(NOTE_EVENT) - 2*sizeof(void *))
#define PEE_SIZE (sizeof(PERF_EVENT) - 2*sizeof(void *))
#define TIE_SIZE (sizeof(TIME_EVENT) - 2*sizeof(void *))
#define TAE_SIZE (sizeof(TAKT_EVENT) - 2*sizeof(void *))

/* Erweiterungen in V1.5 */

#define M_EXTENDED	"NeXTisit"
typedef struct{			/* Header fuer zusaetzliche Infos */
  unsigned char	type[8];	/* Name of this chunk type */
  unsigned long refnum;		/* additional info */
  unsigned long	size;		/* chunk size */
} CHUNK_HEADER;

typedef struct subtempo{	/* Struktur fuer die zusaetzlichen Tempokurven */
  unsigned Aint	from, to;	/* Gueltigkeitsbereich */
  bool		chan[16];	/*      "              */
  char		name[16];
  unsigned Aint	ftempo, ttempo;	/* Tempo bei "from" und "to" */
  long		sti_anz, cld_anz;	/* Info fuers File */
  long		realt;
  TIME_EVENT	*tie_beg;	/* Pointer auf die Kette der Tempowechsel  */
  struct subtempo *parent, *children;
  struct subtempo *next;	/* Diese Liste ist nicht sortiert */
} SUBT_EVENT;
#define SUB_SIZE (sizeof(SUBT_EVENT) - 4*sizeof(void *))

#define NCONTSTATE	16	/* Max. Anzahl Menupunkte im Major-Menu */
typedef struct{
  Aint major;
  Aint minor;
  Aint minor_arr[NCONTSTATE];
} CONTSTATE;

#define	CONTENTRIES 128	/* Anzahl Controller-Kanaele */
typedef struct cont_event{
  Aint time;
  Aint sound;
  Aint value;		/* 0..16383 */
#if 0
  Aint deltat;		/* Weiss noch nicht, ob die benutzt werden */
  Aint deltav;
#endif
  struct cont_event *next, *prev;
} CONT_EVENT;
#define COE_SIZE (sizeof(CONT_EVENT) - 2*sizeof(void *))

#define TEXT_LENGTH 60
typedef struct text_event{
  Aint time;
  Aint hoehe;	/* 0..6 */
  Aint length;
  char text[TEXT_LENGTH];
  struct text_event *next, *prev;
} TEXT_EVENT;
#define TEE_SIZE (sizeof(TEXT_EVENT) - 2*sizeof(void *))

#define DRUMNAMELENGTH 12
typedef struct drum_map{
  unsigned char chan;
  unsigned char prog;
  char name[71][DRUMNAMELENGTH];
  unsigned char outnote[71];
  struct drum_map *next;
} DRUM_MAP;
#define DRU_SIZE (sizeof(DRUM_MAP) - sizeof(void *))

typedef struct{ /* Wird nicht abgespeichert */
  SUBT_EVENT *sub_beg, *sub_pos;
  TEXT_EVENT *tee_beg;
  CONT_EVENT *coe_beg[CONTENTRIES];
  CONTSTATE  contstate;
  DRUM_MAP   *dru_beg;
} XSCORE;

/* ----------------------------------------------------------------------- */
/* Datentypen fuer Transformations-Matrizen                                */
/* ----------------------------------------------------------------------- */

typedef struct vektor{
  Aint t0, t1;
} VEKTOR;


typedef struct matrix{
  Aint a, b, c, d;
} MATRIX;


typedef struct{
  Aint x, y;
} POLYGON;


typedef struct{
  Aint x1, y1, x2, y2;
} TWOPOINTS;

typedef struct{
  VEKTOR v;
  MATRIX m;
  char name[20];
} TRAFO;

typedef struct{
  char formel[20], name[20];
} KOMBI;


#define NCURS 20


/* ----------------------------------------------------------------------- */
/* Datentypen fuer Ornament-Operationen                                    */
/* ----------------------------------------------------------------------- */

#define NNETZE 8
#define NMOTIVE 8

typedef struct{
  /* Eigentliches Netz */
  VEKTOR v1;
  VEKTOR v2;
  Aint    v1_min, v1_max;
  Aint    v2_min, v2_max;

  /* Folgendes wird nur zur Visualisierung ben\"otigt */
  VEKTOR start;
  int	 defined;
} NETZ;

typedef struct{
  NETZ	 netz[NNETZE];
  char   name[NNETZE][16];
} NETZE;

typedef struct{
  REG	reg[NMOTIVE];
  char	name[NMOTIVE][16];
} MOTIVE;

/* ----------------------------------------------------------------------- */

#endif

