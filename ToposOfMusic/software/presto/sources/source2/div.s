*
* $Log:	div.s,v $
* Revision 14.12  92/06/09  02:45:24  marcel
* *** empty log message ***
* 
* Revision 14.11  92/06/09  02:39:04  marcel
* First revision with RCS IDs 
*

* int umuldiv(int a, int b, int c);
* int umuldivn(int a, int b, int c);	/* Ohne Rundung */
* int smuldiv(int a, int b, int c);
* ret = a * b / c;	/* Mit erh\"ohter Genauigkeit gerechnet */
*

		.EXPORT	umuldiv
		.EXPORT	umuldivn

umuldiv:	add.w	D0,D0		;Doppelte Genauigkeit
		mulu	D1,D0		;Unsigned
		tst.w	D2
		beq	muldiv_err	;keine Division durch 0
		divu	D2,D0
		addq.w  #1,D0		;Aufrunden
		lsr.w	#1,D0		;und wieder halbieren
		rts

muldiv_err:	moveq	#0,D0
		rts


umuldivn:	mulu	D1,D0		;Unsigned
		tst.w	D2
		beq	muldiv_err	;keine Division durch 0
		divu	D2,D0
		rts



***************************************************************************
* long hz_200(void);
* Gibt den Wert des 200-Hz-Z\"ahlers zur\"uck
*

		.EXPORT hz_200

hz_200:		subq.l	#4,A7		;Platz auf dem Stack
		clr.l	-(a7)
		move.w	#$20,-(A7)	;D0 = Super(NULL)
		trap	#1

		move.l	$4ba.w,6(A7)	;Hole 200-Hz-Z\"ahler

		move.l	D0,2(A7)
		move.w	#$20,(A7)	;Super(D0)
		trap	#1
		addq.l	#6,A7		;Stack korrigieren

		move.l	(A7)+,D0	;Wert holen
		rts



***************************************************************************
* long sup_hz_200(void);
* Gibt den Wert des 200-Hz-Z\"ahlers zur\"uck
* Der Aufrufer muss bereits im Supervisormodus sein
*

		.EXPORT sup_hz_200

sup_hz_200:	move.l	$4ba.w,D0	;Hole 200-Hz-Z\"ahler
		rts



***************************************************************************
* long s_peek(void *adr, int count);
* Liest count Bytes ab der Adresse adr, count={1,2,4}
*

		.EXPORT s_peek

s_peek:		movem.l	D3/A2/A3,-(A7)
		move.w	D0,D3		;count
		move.l	A0,A3		;adr

		clr.l	-(A7)		;Supervisormodus betreten
		move.w	#$20,-(A7)	;Super()
		trap	#1
		move.l	D0,2(A7)	;Alten SSP sichern
		move.w	#$20,(A7)	;Stackframe neu aufbauen
		
		subq.w	#2,D3		;Aufteilung in <2, =2, >2
		bmi	s_peek_byte
		beq	s_peek_word
		move.l	(A3),D3		;Hole Langwort
		bra	s_peek_term

s_peek_byte:	moveq	#0,D3		;Unsigned Extend
		move.b	(A3),D3		;Hole Byte
		bra	s_peek_term

s_peek_word:	moveq	#0,D3		;Unsigned Extend
		move.w	(A3),D3		;Hole Wort

s_peek_term:	trap	#1		;Zur\"uckkehren: Zuerst in den Usermodus
		addq.l	#6,A7		;Stack korrigieren

		move.l	D3,D0		;Und Wert zur\"uckgeben

		movem.l	(A7)+,D3/A2/A3
		rts



***************************************************************************
* void setpid(void);
* void restorepid(void);
* Setzt die GEMDOS-PID (act_pd) f\"ur Datei-/Speicheroperationen.
*

		.EXPORT initpid, setpid, restorepid

_sysbase	= $4f2
_run		= 40			;Offsets innerhalb _sysbase
os_version	= 2			;   "
old_act_pd	= $602c			;act_pd  bei TOS 1.0

initpid:	pea	_initpid(PC)
		bra	pid_super
setpid:		pea	_setpid(PC)
		bra	pid_super
restorepid:	pea	_restorepid(PC)
pid_super:	move.w	#38,-(A7)	;Supexec()
		trap	#14
		addq.l	#6,A7		;Stackkorrektur
		rts

_initpid:	bsr	pid_get_pd
		move.l	(A0),our_pid	;Unsere aktuelle PID merken
		rts

_setpid:	bsr	pid_get_pd
		move.l	(A0),pid_save	;Alte PID sichern
		move.l	our_pid,(A0)	;und neue eintragen
		rts

_restorepid:	bsr	pid_get_pd
		move.l	pid_save,(A0)	;Alte PID zur\"ucksetzen
		rts

pid_get_pd:	move.l	_sysbase,A0
		cmp.w	#$102,os_version(A0)
		bhs	pid_newtos
		lea	old_act_pd,A0
		rts
pid_newtos:	move.l	_run(A0),A0
		rts


		BSS

pid_save:	ds.l	1			;Platz f\"ur alte PID
our_pid:	ds.l	1			;Mit dieser Malloc()en wir


#ifndef NORCSID
.IF !NORCSID
	.DATA
rcsid:	dc.w	"$Header: /home/mwa/Atari/Presto/RCS/div.s,v 14.12 92/06/09 02:45:24 marcel Exp $"
.ENDIF
#endif
