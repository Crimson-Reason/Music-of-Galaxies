/*
** UPDATE.H header fuer globale Definitionen
**
** $Header: /home/marcel/Atari/Presto/RCS/update.h,v 14.11 92/06/09 02:43:24 marcel Exp $
**
** $Log:	update.h,v $
 * Revision 14.11  92/06/09  02:43:24  marcel
 * First revision with RCS IDs
 * 
*/

#ifndef UPDATE_H
#define UPDATE_H

/* ----------------------------------------------------------------------- */
/*                                                                         */
/* zur Visualisierung von Ton-Ereignissen auf dem Bildschirm               */
/* werden folgende Ausgabe-Bilder unterschieden                            */
/*                                                                         */
/* ----------------------------------------------------------------------- */

#define FORM_X		37    /* x-Koord. des Time_skale und des Score */
#define SCORE_Y		220   /* y-Koord. des Scorefeldes */
#define OPER_X		562
#define REG_A_X		5
#define REG_B_X		81
#define REG_C_X		157
#define REG_D_X		233
#define REG_E_X		309
#define REG_F_X		385
#define REG_Y		28
#define TIM_SC_Y	336
#define TIMEMAPK_X	37
#define TIMEMAPK_Y	130

/*****************************************************************/
/* Es folgen die Definitionen, die fuer die Sprites wichtig sind */
/*****************************************************************/

#define	SLIDER1_W	28
#define	SLIDER1_H	12
#define	SLIDER1_Y	56
#define	XMIN_SL1	38
#define	XMAX_SL1	578
#define	PFEIL1_W	31
#define	PFEIL1_H	8
#define PFEIL1_OFFSET	36

#define	SLIDER2_W	70
#define	SLIDER2_H	82
#define	SLIDER2_Y	100
#define	XMIN_SL2	38
#define	XMAX_SL2	535
#define	PFEIL2_W	77
#define	PFEIL2_H	11
#define PFEIL2_OFFSET	19

#define	OLDPF1		0
#define	PFEIL1		1
#define	OLDPF2		2
#define	PFEIL2		3
#define	MAPX		4
#define	MAPH		5
#define	OPEX		6
#define	OPEH		7
#define	FORMULAR	8
#define	OPSFORM		9

#endif

