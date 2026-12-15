/*
** $Header: /home/marcel/Atari/Presto/RCS/global.h,v 14.11 92/06/09 02:43:13 marcel Exp $
**
** $Log:	global.h,v $
 * Revision 14.11  92/06/09  02:43:13  marcel
 * First revision with RCS IDs
 * 
*/

#ifndef BOOL_DEFINED
#define BOOL_DEFINED
typedef enum {FALSE, TRUE} bool;
#endif

#ifndef EXTERN /* Ist in MGLOB.C leer definiert */
#define EXTERN extern
#endif EXTERN
#define GLOB   /**/    /* Leer definieren */

  /* Diverse aus Assembler ben\"otigte Variablen */
  /* Diese m\"ussen am Anfang stehen, falls in der struct! */
#ifdef Atari
  EXTERN char *phy_base;              /* Offset  0 */
#endif /* Atari */
  EXTERN unsigned long playuntil;     /* Offset  4 */
  EXTERN unsigned char playing[3];    /* Offset  8 */
  EXTERN void *save_ssp;              /* Offset 12 */
  EXTERN long reserved[10];           /* Offset 16 */

  /* CONTDATA.C */
#ifdef MUSIK_H
  EXTERN XSCORE xscore;
#endif

  /* KEYINPUT.C */
  EXTERN Aint  startbei, tempo, fff, ppp;

  /* MGLOB.C */
  EXTERN unsigned long time_0;   /* Timer-A-Startwert fuer Zeitintervall-Messungen  */
#ifdef MUSIK_H
  EXTERN KEYBOARD      keyboard;           /* zur Transformation von Keyboard-Input */
  EXTERN TIME_EVENT    *key_timemap;       /* spezielles Tempo fuer Keyboard-Input  */
  EXTERN NOTE_EVENT    ton_default;        /* default-Werte beim editieren im op.s. */
  EXTERN MIDI  midi;
  EXTERN SCORE score;
  EXTERN REG   key,
               oper,
               reg_a,
               reg_b,
               reg_c,
               reg_d,
               reg_e,
               reg_f;
  EXTERN PERF_EVENT e_perform;
  EXTERN MATRIX	matrix;       /* globale Matrix zur Erfassung der Benutzer-Auswahl */
  EXTERN VEKTOR	vektor;       /* globaler Vektor " "                               */
  EXTERN REG	motiv;
  EXTERN NETZ	netz;
  EXTERN MOTIVE motive;
  EXTERN NETZE	netze;
  EXTERN TRAFO	trafos[9];
  EXTERN KOMBI	kombi[4];
  EXTERN bool	pianola;
#endif
#ifdef __VDI__
  extern const MFDB screen;	/* Wird in MGLOB.C initialisiert */
#endif

  /* MAIN.C */
#ifdef __AES__
  EXTERN GRECT desk, desk640;
  EXTERN OBJECT *graphinp, *copytree, *btimmapg, *orna;
  EXTERN OBJECT *oneedit, *skala, *quant, *copyrite, *klavier;
  EXTERN OBJECT *opscore, *keybinp, *trafo, *alterat;
  EXTERN OBJECT *menutree, *orchest, *metronom, *transpo, *tempot;
  EXTERN OBJECT *tempod, *ketten, *selectdial, *tmapclr, *smpte;
  EXTERN OBJECT *multit, *hierarchy, *akkorde, *drummap, *names;
  EXTERN OBJECT *oneedit2, *logindial, *loopdial, *notes, *print;
  EXTERN OBJECT *identifydial;
  EXTERN BITBLK *mbutton, *buttons, *pbuttons, *hbuttons;
#endif
  EXTERN Aint *rsc;

  EXTERN char ppath[128], mpath[128], dpath[128], tpath[128], opath[128];
  EXTERN char pname[14], mname[14], dname[14], tname[14], oname[14];
  EXTERN Aint gl_apid, vdi_hand, fontw, fonth;
  EXTERN Aint sprit1_x, sprit2_x, oper_obj;
  EXTERN Aint inverse, reverse;
  EXTERN Aint spiegel, drehung, scherung, streck, strachs;
  EXTERN Aint anfang, ende, old_anf, old_end;
  EXTERN char aufgenommen;
  EXTERN char autoplay;
  EXTERN Aint scrn_w, scrn_h;
  EXTERN Aint the_takt;
#ifdef MUSIK_H
  EXTERN TAKT_EVENT *the_other_takt;
#endif

  /* GRAPHINP.C */
  EXTERN bool zeigen;	/* Netzsichtbarkeit */
  EXTERN bool redraw_graphinp;

  /* OPERSCO.C */
  EXTERN Aint *icon[16];
  EXTERN Aint faerben;
  EXTERN Aint achsenx, achseny, grachse;
  EXTERN Aint is_orna;
  
  /* TRAFO.C */
  EXTERN Aint t0, t1;
#ifdef MUSIK_H
  EXTERN MATRIX m;
#endif

  /* MKEYB.C */
  EXTERN char inprogress[16][128]; /* Playing in progress */
#ifdef MUSIK_H
  EXTERN signed long curstime[NCURS*568+2];
#endif
  EXTERN Aint cursstart;
  EXTERN unsigned char status; /* static to scan_tri(); =0 beim Start */
  EXTERN unsigned long delta; /* Zeit zwischen zwei PROGCHNGes */

  /* MIDIFILE.C */
#if defined(__STDIO) || defined(FTOOLS_H)
  EXTERN FILE *infile;
#endif
  EXTERN Aint  outfile; /* Filehandle */
  EXTERN Aint  division;
  EXTERN unsigned char msoundtable[16];
  EXTERN long chunksize;
  EXTERN Aint  fileerror;

  /* TIMEMAP.C */
  EXTERN char *sh_addr, *sv_addr;
  EXTERN Aint  sh_w, sv_h;
  EXTERN char sv_mask;
  EXTERN char sh_buffer[640/8];
  EXTERN char sv_buffer[400];
  
  /* SLIDSPRI.C */
  EXTERN Aint  formu1[16000];
  EXTERN Aint  formu2[16000];
  
  /* MTIME.C */
  EXTERN unsigned long miditime[11360]; /* Vorberechnete MIDI-Zeiten */
  EXTERN double scale;

  /* MVISU.C */
#ifdef NCURS
  EXTERN Aint hiddenbuf[((NCURS-1)*(568+8)+2+15)/16 * (71+2L)];
#endif
#ifdef __VDI__
  extern MFDB hidden;
#endif

  /* OMULTI.C */
  EXTERN Aint om_note, om_tonart, om_prozent, om_nenner, om_zaehler;

  /* UNDO.C */
#ifdef MUSIK_H
  EXTERN REG	undo;
#endif

  /* KMN.C */
  EXTERN Aint km_state;

  /* DRUMMAP.C */
#ifdef __AES__
  extern bfobspec dm_white, dm_grey;
#endif

#ifdef __VDI__
extern const MFDB scr_mfdb;
#endif

#ifdef MUSIK_H
extern const TIME_EVENT s_beg_time, s_end_time;
extern const PERF_EVENT s_perform;
extern const TAKT_EVENT s_takt;
extern const MATRIX dreh_matrix[], sche_matrix[], spie_matrix[];
#endif
extern const Aint inv_71[];
extern const Aint rsc_datei[];
extern const Aint skal_bel[16][10];

extern unsigned Aint time_offset;
extern unsigned long realt_offset;
extern Aint cd_scale[];

/* SERIAL.C */
extern long serial;

/* PROTECT3.C */
extern char file_storage[], icn0[], icn1[], icn2[], icn3[];

