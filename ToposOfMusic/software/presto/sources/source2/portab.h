/*
** PORTAB.H f\"ur Turbo C
**
** $Header: /home/marcel/Atari/Presto/RCS/portab.h,v 14.12 92/06/23 00:36:15 marcel Exp $
**
** $Log:	portab.h,v $
 * Revision 14.12  92/06/23  00:36:15  marcel
 * NeXTified, so that it can be compiled on a NeXT
 * 
 * Revision 14.11  92/06/09  02:43:18  marcel
 * First revision with RCS IDs
 * 
*/

#ifdef Atari
#define NULL ( ( void * ) 0L )
#endif

#ifdef SLIDSPRI_C
Aint X1, Y1, X2, Y2;
#endif
#ifdef TIMEMAP_C
extern Aint X1, Y1, X2, Y2;
#endif

#define linea0() linea_init()
#define linea3() draw_line(X1, Y1, X2, Y2)
#define linea4() horizontal_line(X1, Y1, X2)
#define putpixel put_pixel /* Line-A-Funktion */

#define COLBIT0 Linea->fg_bp_1
#define COLBIT1 Linea->fg_bp_2
#define COLBIT2 Linea->fg_bp_3
#define COLBIT3 Linea->fg_bp_4
#define WMODE   Linea->wrt_mode
#define PATPTR  Linea->patptr
#define PATMSK  Linea->patmsk
#define LNMASK  Linea->ln_mask

