/*			TOS.H

			Tos Definition Includes

			Copyright (c) Borland International 1988
			All Rights Reserved.


			********************************

			Modified for faster OS access by

			Thomas Schallar    Feb. 13, 1990

			********************************
*/


#if !defined(__TOS)
#define __TOS

typedef struct          /* used by Cconrs */
{
        unsigned char maxlen;
        unsigned char actuallen;
        char    buffer[255];
} LINE;


typedef struct          /* used by Fsetdta, Fgetdta */
{
    char            d_reserved[21];
    unsigned char   d_attrib;
    unsigned Aint    d_time;
    unsigned Aint    d_date;
    unsigned long   d_length;
    char            d_fname[14];
} DTA;


typedef struct          /* used by Dfree */
{
    unsigned long   b_free;
    unsigned long   b_total;
    unsigned long   b_secsiz;
    unsigned long   b_clsiz;
} DISKINFO;


typedef struct baspag   /* used by Pexec */
{
        void    *p_lowtpa;
        void    *p_hitpa;
        void    *p_tbase;
        long    p_tlen;
        void    *p_dbase;
        long    p_dlen;
        void    *p_bbase;
        long    p_blen;
        DTA     *p_dta;
        struct baspag *p_parent;
        long    p_resrvd0;
        char    *p_env;
        char    p_stdfh[6];
        char    p_resrvd1;
        char    p_curdrv;
        long    p_resrvd2[18];
        char    p_cmdlin[128];
} BASPAG;


typedef struct          /* used by Getbpb */
{
        Aint     recsiz;
        Aint     clsiz;
        Aint     clsizb;
        Aint     rdlen;
        Aint     fsiz;
        Aint     fatrec;
        Aint     datrec;
        Aint     numcl;
        Aint     bflags;
} BPB;


typedef struct
{
        Aint     time;
        Aint     date;
} DOSTIME;


typedef struct          /* used by Iorec */
{
        void    *ibuf;
        Aint     ibufsiz;
        Aint     ibufhd;
        Aint     ibuftl;
        Aint     ibuflow;
        Aint     ibufhi;
} IOREC;


typedef struct          /* used by Kbdvbase */
{
        void    (*kb_midivec)();
        void    (*kb_vkbderr)();
        void    (*kb_vmiderr)();
        void    (*kb_statvec)();
        void    (*kb_mousevec)();
        void    (*kb_clockvec)();
        void    (*kb_joyvec)();
        void    (*kb_midisys)();
        void    (*kb_kbdsys)();
} KBDVBASE;


typedef struct          /* used by Pexec */
{
        unsigned char   length;
        char            command_tail[128];
} COMMAND;


typedef struct          /* used by Initmouse */
{
        char    topmode;
        char    buttons;
        char    x_scale;
        char    y_scale;
        Aint     x_max;
        Aint     y_max;
        Aint     x_start;
        Aint     y_start;
} MOUSE;


typedef struct          /* used by Prtblk */
{
        void    *pb_scrptr;
        Aint     pb_offset;
        Aint     pb_width;
        Aint     pb_height;
        Aint     pb_left;
        Aint     pb_right;
        Aint     pb_screz;
        Aint     pb_prrez;
        void    *pb_colptr;
        long    pb_prtype;
        Aint     pb_prport;
        void    *pb_mask;
} PBDEF;


typedef struct          /* used by Keytbl */
{
        char *unshift;
        char *shift;
        char *capslock;
} KEYTAB;


typedef struct __md
{
        struct __md *m_link;
        void        *m_start;
        long        m_length;
        BASPAG      *m_own;
} MD;


typedef struct          /* used by Getmpb */
{
        MD *mp_mfl;
        MD *mp_mal;
        MD *mp_rover;
} MPB;


typedef struct
{
        Aint  os_entry;
        Aint  os_version;
        void *os_start;
        void *os_base;
        void *os_membot;
        Aint  (*os_shell)(void);
        long *os_magic;
        long os_gendat;
        Aint  os_palmode;
        Aint  os_gendatg;
        void *_root;
        long *kbshift;
        BASPAG **_run;
} SYSHDR;

extern BASPAG *_BasPag;

long    gemdos(void, ...);
long    bios(void, ...);
long    xbios(void, ...);


/****** Tos **********************************************************/

void				cdecl GEMDOS00 (Aint function)																			0x4E41;
long				cdecl GEMDOS01 (Aint function)																			0x4E41;
void				cdecl GEMDOS02 (Aint function, Aint c)																0x4E41;
Aint				cdecl GEMDOS03 (Aint function)																			0x4E41;
void				cdecl GEMDOS04 (Aint function, Aint c)																0x4E41;
Aint				cdecl GEMDOS05 (Aint function, Aint c)																0x4E41;
long				cdecl GEMDOS06 (Aint function, Aint w)																0x4E41;
long				cdecl GEMDOS07 (Aint function)																			0x4E41;
long				cdecl GEMDOS08 (Aint function)																			0x4E41;
Aint				cdecl GEMDOS09 (Aint function, const char *buf)													0x4E41;
void				cdecl GEMDOS10 (Aint function, LINE *buf)															0x4E41;
Aint				cdecl GEMDOS11 (Aint function)																			0x4E41;
Aint				cdecl GEMDOS14 (Aint function, Aint drv)																0x4E41;
Aint				cdecl GEMDOS16 (Aint function)																			0x4E41;
Aint				cdecl GEMDOS17 (Aint function)																			0x4E41;
Aint				cdecl GEMDOS18 (Aint function)																			0x4E41;
Aint				cdecl GEMDOS19 (Aint function)																			0x4E41;
Aint				cdecl GEMDOS25 (Aint function)																			0x4E41;
void				cdecl GEMDOS26 (Aint function, DTA *buf)															0x4E41;
long				cdecl GEMDOS32 (Aint function, void *stack)														0x4E41;
unsigned int	cdecl GEMDOS42 (Aint function)																			0x4E41;
Aint				cdecl GEMDOS43 (Aint function, unsigned Aint date)												0x4E41;
unsigned int	cdecl GEMDOS44 (Aint function)																			0x4E41;
Aint				cdecl GEMDOS45 (Aint function, unsigned Aint time)												0x4E41;
DTA			*	cdecl GEMDOS47 (Aint function)																			0x4E41;
Aint				cdecl GEMDOS48 (Aint function)																			0x4E41;
void				cdecl GEMDOS49 (Aint function, long keepcnt, Aint retcode)										0x4E41;
Aint				cdecl GEMDOS54 (Aint function, DISKINFO *buf, Aint driveno)									0x4E41;
Aint				cdecl GEMDOS57 (Aint function, const char *path)													0x4E41;
Aint				cdecl GEMDOS58 (Aint function, const char *path)													0x4E41;
Aint				cdecl GEMDOS59 (Aint function, const char *path)													0x4E41;
Aint				cdecl GEMDOS60 (Aint function, const char *filename, Aint attr)								0x4E41;
Aint				cdecl GEMDOS61 (Aint function, const char *filename, Aint mode)								0x4E41;
Aint				cdecl GEMDOS62 (Aint function, Aint handle)															0x4E41;
long				cdecl GEMDOS63 (Aint function, Aint handle, long count,void *buf)							0x4E41;
long				cdecl GEMDOS64 (Aint function, Aint handle, long count, void *buf)							0x4E41;
Aint				cdecl GEMDOS65 (Aint function, const char *filename)											0x4E41;
long				cdecl GEMDOS66 (Aint function, long offset, Aint handle, Aint seekmode)						0x4E41;
Aint				cdecl GEMDOS67 (Aint function, const char *filename, Aint wflag, Aint attrib)				0x4E41;
Aint				cdecl GEMDOS69 (Aint function, Aint handle)															0x4E41;
Aint				cdecl GEMDOS70 (Aint function, Aint stch, Aint nonstdh)											0x4E41;
Aint				cdecl GEMDOS71 (Aint function, char *path, Aint driveno)										0x4E41;
void			*	cdecl GEMDOS72 (Aint function, long number)														0x4E41;
Aint				cdecl GEMDOS73 (Aint function, void *block)														0x4E41;
Aint				cdecl GEMDOS74 (Aint function, Aint zero, void *block, long newsiz)							0x4E41;
long				cdecl GEMDOS75 (Aint function, Aint mode, char *ptr1, COMMAND *ptr2, void *ptr3)		0x4E41;
void				cdecl GEMDOS76 (Aint function, Aint retcode)														0x4E41;
Aint				cdecl GEMDOS78 (Aint function, const char *filename, Aint attr)								0x4E41;
Aint				cdecl GEMDOS79 (Aint function)																			0x4E41;
Aint				cdecl GEMDOS86 (Aint function, Aint zero, const char *oldname, const char *newname)	0x4E41;
Aint				cdecl GEMDOS87 (Aint function, DOSTIME *timeptr, Aint handle, Aint wflag)					0x4E41;

#define Pterm0()				GEMDOS00( 0)
#define Cconin()				GEMDOS01( 1)
#define Cconout(c)			GEMDOS02( 2,c)
#define Cauxin()				GEMDOS03( 3)
#define Cauxout(c)			GEMDOS04( 4,c)
#define Cprnout(c)			GEMDOS05( 5,c)
#define Crawio(w)				GEMDOS06( 6,w)
#define Crawcin()				GEMDOS07( 7)
#define Cnecin()				GEMDOS08( 8)
#define Cconws(b)				GEMDOS09( 9,b)
#define Cconrs(b)				GEMDOS10(10,b)
#define Cconis()				GEMDOS11(11)
#define Dsetdrv(d)			GEMDOS14(14,d)
#define Cconos()				GEMDOS16(16)
#define Cprnos()				GEMDOS17(17)
#define Cauxis()				GEMDOS18(18)
#define Cauxos()				GEMDOS19(19)
#define Dgetdrv()				GEMDOS25(25)
#define Fsetdta(b)			GEMDOS26(26,b)
#define Super(s)				GEMDOS32(32,s)
#define Tgetdate()			GEMDOS42(42)
#define Tsetdate(d)			GEMDOS43(43,d)
#define Tgettime()			GEMDOS44(44)
#define Tsettime(t)			GEMDOS45(45,t)
#define Fgetdta()				GEMDOS47(47)
#define Sversion()			GEMDOS48(48)
#define Ptermres(k,r)		GEMDOS49(49,k,r)
#define Dfree(b,d)			GEMDOS54(54,b,d)
#define Dcreate(p)			GEMDOS57(57,p)
#define Ddelete(p)			GEMDOS58(58,p)
#define Dsetpath(p)			GEMDOS59(59,p)
#define Fcreate(f,a)			GEMDOS60(60,f,a)
#define Fopen(f,m)			GEMDOS61(61,f,m)
#define Fclose(h)				GEMDOS62(62,h)
#define Fread(h,c,b)			GEMDOS63(63,h,c,b)
#define Fwrite(h,c,b)		GEMDOS64(64,h,c,b)
#define Fdelete(f)			GEMDOS65(65,f)
#define Fseek(o,h,s)			GEMDOS66(66,o,h,s)
#define Fattrib(f,w,a)		GEMDOS67(67,f,w,a)
#define Fdup(h)				GEMDOS69(69,h)
#define Fforce(s,n)			GEMDOS70(70,s,n)
#define Dgetpath(p,d)		GEMDOS71(71,p,d)
#define Malloc(n)				GEMDOS72(72,n)
#define Mfree(b)				GEMDOS73(73,b)
#define Mshrink(z,b,n)		GEMDOS74(74,z,b,n)
#define Pexec(m,p1,p2,p3)	GEMDOS75(75,m,p1,p2,p3)
#define Pterm(r)				GEMDOS76(76,r)
#define Fsfirst(f,a)			GEMDOS78(78,f,a)
#define Fsnext()				GEMDOS79(79)
#define Frename(z,o,n)		GEMDOS86(86,z,o,n)
#define Fdatime(t,h,w)		GEMDOS87(87,t,h,w)


/****** Bios ************************************************************/

void		cdecl BIOS00 (Aint function, MPB *ptr)															0x4E4D;
Aint		cdecl BIOS01 (Aint function, Aint dev)															0x4E4D;
long		cdecl BIOS02 (Aint function, Aint dev)															0x4E4D;
Aint		cdecl BIOS03 (Aint function, Aint dev, Aint c)													0x4E4D;
long		cdecl BIOS04 (Aint function, Aint rwflag, void *buf, Aint cnt, Aint recnr, Aint dev)	0x4E4D;
void	(*	cdecl BIOS05 (Aint function, Aint number, void (*exchdlr) ())) ()						0x4E4D;
long		cdecl BIOS06 (Aint function)																		0x4E4D;
BPB	*	cdecl BIOS07 (Aint function, Aint dev)															0x4E4D;
long		cdecl BIOS08 (Aint function, Aint dev)															0x4E4D;
long		cdecl BIOS09 (Aint function, Aint dev)															0x4E4D;
long		cdecl BIOS10 (Aint function)																		0x4E4D;
long		cdecl BIOS11 (Aint function, Aint mode)															0x4E4D;

#define Getmpb(p)				BIOS00( 0,p)
#define Bconstat(d)			BIOS01( 1,d)
#define Bconin(d)				BIOS02( 2,d)
#define Bconout(d,c)			BIOS03( 3,d,c)
#define Rwabs(f,b,c,r,d)	BIOS04( 4,f,b,c,r,d)
#define Setexc(n,e)			BIOS05( 5,n,e)
#define Tickcal()				BIOS06( 6)
#define Getbpb(d)				BIOS07( 7,d)
#define Bcostat(d)			BIOS08( 8,d)
#define Mediach(d)			BIOS09( 9,d)
#define Drvmap()				BIOS10(10)
#define Kbshift(m)			BIOS11(11,m)


/****** XBios ***********************************************************/

void				cdecl XBIOS00 (Aint function, Aint type, MOUSE *par, void (*mousevec) ())																						0x4E4E;
void			*	cdecl XBIOS01 (Aint function, Aint count)																																0x4E4E;
void			*	cdecl XBIOS02 (Aint function)																																				0x4E4E;
void			*	cdecl XBIOS03 (Aint function)																																				0x4E4E;
Aint				cdecl XBIOS04 (Aint function)																																				0x4E4E;
void				cdecl XBIOS05 (Aint function, void *laddr, void *paddr, Aint rez)																								0x4E4E;
void				cdecl XBIOS06 (Aint function, void *pallptr)																															0x4E4E;
Aint				cdecl XBIOS07 (Aint function, Aint colornum, Aint color)																												0x4E4E;
Aint				cdecl XBIOS08 (Aint function, void *buf, long filler, Aint devno, Aint sectno, Aint trackno, Aint sideno, Aint count)								0x4E4E;
Aint				cdecl XBIOS09 (Aint function, void *buf, long filler, Aint devno, Aint sectno, Aint trackno, Aint sideno, Aint count)								0x4E4E;
Aint				cdecl XBIOS10 (Aint function, void *buf, long filler, Aint devno, Aint spt, Aint trackno, Aint sideno, Aint interlv, long magic, Aint virgin)	0x4E4E;
void				cdecl XBIOS12 (Aint function, Aint cnt, void *ptr)																													0x4E4E;
void				cdecl XBIOS13 (Aint function, Aint erno, void (*vector) ())																										0x4E4E;
IOREC			*	cdecl XBIOS14 (Aint function, Aint dev)																																	0x4E4E;
long				cdecl XBIOS15 (Aint function, Aint baud, Aint ctr, Aint ucr, Aint rsr, Aint tsr, Aint scr)																		0x4E4E;
KEYTAB		*	cdecl XBIOS16 (Aint function, void *unshift, void *shift, void *capslock)																					0x4E4E;
long				cdecl XBIOS17 (Aint function)																																				0x4E4E;
void				cdecl XBIOS18 (Aint function, void *buf, long serialno, Aint disktype, Aint execflag)																		0x4E4E;
Aint				cdecl XBIOS19 (Aint function, void *buf, long filler, Aint devno, Aint sectno, Aint trackno, Aint sideno, Aint count)								0x4E4E;
void				cdecl XBIOS20 (Aint function)																																				0x4E4E;
Aint				cdecl XBIOS21 (Aint function, Aint func, Aint rate)																													0x4E4E;
void				cdecl XBIOS22 (Aint function, unsigned long time)																													0x4E4E;
unsigned long	cdecl XBIOS23 (Aint function)																																				0x4E4E;
void				cdecl XBIOS24 (Aint function)																																				0x4E4E;
void				cdecl XBIOS25 (Aint function, Aint count, void *ptr)																													0x4E4E;
void				cdecl XBIOS26 (Aint function, Aint number)																																0x4E4E;
void				cdecl XBIOS27 (Aint function, Aint number)																																0x4E4E;
char				cdecl XBIOS28 (Aint function, char data, Aint regno)																													0x4E4E;
void				cdecl XBIOS29 (Aint function, Aint bitno)																																0x4E4E;
void				cdecl XBIOS30 (Aint function, Aint bitno)																																0x4E4E;
void				cdecl XBIOS31 (Aint function, Aint timer, Aint control, Aint data, void (*vector) ())																		0x4E4E;
void				cdecl XBIOS32 (Aint function, void *buf)																																0x4E4E;
Aint				cdecl XBIOS33 (Aint function, Aint config)																																0x4E4E;
KBDVBASE		*	cdecl XBIOS34 (Aint function)																																				0x4E4E;
Aint				cdecl XBIOS35 (Aint function, Aint initial, Aint repeat)																												0x4E4E;
void				cdecl XBIOS36 (Aint function, PBDEF *par)																																0x4E4E;
void				cdecl XBIOS37 (Aint function)																																				0x4E4E;
long				cdecl XBIOS38 (Aint function, long (*addr) ())																														0x4E4E;
void				cdecl XBIOS39 (Aint function)																																				0x4E4E;
Aint				cdecl XBIOS64 (Aint function, Aint mode)																																	0x4E4E;

#define Initmouse(t,p,m)				XBIOS00( 0,t,p,m)
#define Ssbrk(c)							XBIOS01( 1,c)
#define Physbase()						XBIOS02( 2)
#define Logbase()							XBIOS03( 3)
#define Getrez()							XBIOS04( 4)
#define Setscreen(l,p,r)				XBIOS05( 5,l,p,r)
#define Setpalette(p)					XBIOS06( 6,p)
#define Setcolor(n,c)					XBIOS07( 7,n,c)
#define Floprd(b,f,d,s,t,p,c)			XBIOS08( 8,b,f,d,s,t,p,c)
#define Flopwr(b,f,d,s,t,p,c)			XBIOS09( 9,b,f,d,s,t,p,c)
#define Flopfmt(b,f,d,s,t,p,i,m,v)	XBIOS10(10,b,f,d,s,t,p,i,m,v)
#define Midiws(c,p)						XBIOS12(12,c,p)
#define Mfpint(e,v)						XBIOS13(13,e,v)
#define Iorec(d)							XBIOS14(14,d)
#define Rsconf(b,c,u,r,t,s)			XBIOS15(15,b,c,u,r,t,s)
#define Keytbl(u,s,c)					XBIOS16(16,u,s,c)
#define Random()							XBIOS17(17)
#define Protobt(b,s,d,e)				XBIOS18(18,b,s,d,e)
#define Flopver(b,f,d,s,t,p,c)		XBIOS19(19,b,f,d,s,t,p,c)
#define Scrdmp()							XBIOS20(20)
#define Cursconf(f,r)					XBIOS21(21,f,r)
#define Settime(t)						XBIOS22(22,t)
#define Gettime()							XBIOS23(23)
#define Bioskeys()						XBIOS24(24)
#define Ikbdws(c,p)						XBIOS25(25,c,p)
#define Jdisint(n)						XBIOS26(26,n)
#define Jenabint(n)						XBIOS27(27,n)
#define Giaccess(d,r)					XBIOS28(28,d,r)
#define Offgibit(b)						XBIOS29(29,b)
#define Ongibit(b)						XBIOS30(30,b)
#define Xbtimer(t,c,d,v)				XBIOS31(31,t,c,d,v)
#define Dosound(b)						XBIOS32(32,b)
#define Setprt(c)							XBIOS33(33,c)
#define Kbdvbase()						XBIOS34(34)
#define Kbrate(i,r)						XBIOS35(35,i,r)
#define Prtblk(p)							XBIOS36(36,p)
#define Vsync()							XBIOS37(37)
#define Supexec(a)						XBIOS38(38,a)
#define Puntaes()							XBIOS39(39)
#define Blitmode(m)						XBIOS64(64,m)


/**********************************************************************/

#endif
