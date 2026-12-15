/*
 * TSS.H - private header file
 *
 * $Id: tss.h,v 14.12 92/07/18 21:38:58 marcel Exp $
 *
 * $Log:	tss.h,v $
 * Revision 14.12  92/07/18  21:38:58  marcel
 * Eigener
 * 
 * Revision 14.11  92/06/28  14:37:31  marcel
 * NeXTified
 * 
 */


#if !defined (__TSS__)
#define __TSS__


/* DEFINITIONS */

#define E_NOT_FOUND     3              /* message codes of AES form_error() */
#define E_NO_HANDLER    4
#define E_DUP_NAME      5
#define E_FEW_MEMORY    8
#define E_DEV_UNKNOWN   15

#define READ_ONLY       0x01           /* GEMDOS file attributes */
#define HIDDEN_FILE     0x02
#define SYSTEM_FILE     0x04
#define VOLUME_LABEL    0x08
#define SUBDIRECTORY    0x10
#define ARCHIVED        0x20

#define SET             1           /* some constants */
#define UNSET           0
#define ALL             0

#define INVERTED        0x0100      /* inverted mouse button request */

#define DOUBLE_CLICKED  0x8000      /* touchexit object doubly clicked */

#define PRT             0           /* BIOS device codes */
#define AUX             1
#define CON             2
#define MIDI            3
#define IKBD            4
#define SPEC            5

#define WA_DOWN         1           /* WM_ARROWED ev_mgpbuff[4] bits */
#define WA_PAGE         2
#define WA_HORIZONTAL   4

#define MIN_BLITTER_SPEED 2500

/*** MACROS ***/


#define loop            for(;;)
#define ring_bell()     Bconout(2,7)

#define max(a,b)        (((a)>(b))?(a):(b))
#define min(a,b)        (((a)<(b))?(a):(b))


void exit (Aint return_code);

#ifdef Atari
void Tempel_Monitor (void)          0x4AFC;
#endif



/*** TYPE DEFINITIONS ***/

typedef enum {
   TRUE= -1,
   FALSE= 0
} boolean;

typedef struct {
   Aint   x;
   Aint   y;
} POINT;

typedef struct {
   POINT top;
   POINT bot;
} VDIBOX;


#endif


/* END */
