*
* INTER.S - Interruptroutinen f\"ur presto
*
* Aufruf aus Turbo-C:
* void init_interrupt(void);
* void term_interrupt(void);
*
* Ben\"otigt werden:
* long playuntil;     200Hz-Timer, bei dem gestoppt werden soll
*                     (0 bedeutet inaktiv)
* char playing[3];    Sequenz, um die aktuelle Note auszuschalten
*
* Diese m\"ussen sich an Offset 4 (playuntil) und 8 (playing) in der
* Struktur befinden, auf die "g" zeigt!
*
* $Log:	inter.s,v $
* Revision 14.12  92/06/09  02:45:28  marcel
* *** empty log message ***
* 
* Revision 14.11  92/06/09  02:39:04  marcel
* First revision with RCS IDs 
*

struct    = 0 ; Not in the GLOBAL structure

 .IF struct

playuntil = 4                          ; Offset
playing   = 8

        .IMPORT g

 .ELSE

        .IMPORT playuntil,playing
 .ENDIF

        .EXPORT init_interrupt, term_interrupt

vecnum  .EQU    69                      ; Nummer des 200-Hz-Ints
_hz_200 .EQU    $4ba
status  .EQU    $fffffc04
data    .EQU    $fffffc06

        .TEXT

init_interrupt:
        pea     interrupt(PC)
setexc: move.w  #vecnum,-(A7)
        move.w  #5,-(A7)            ; Setexc()
        trap    #13
        addq.l  #8,A7
        move.l  D0,oldvec
        rts

term_interrupt:
        move.l  oldvec(PC),-(A7)
        bra     setexc


        dc.l    'XBRA'
        dc.l    '|\pr'
oldvec: dc.l    0
interrupt:
        move.l  D0,-(A7)
        move.l  A0,-(A7)

 .IF struct

        movea.l g,A0
        move.l  playuntil(A0),D0    ; \"Uberhaupt etwas zu spielen?

 .ELSE

        move.l  playuntil,D0

 .ENDIF

        beq     cont
        cmp.l   _hz_200,D0          ; Note schon beenden?
        bcc     cont

 .IF struct

        move.b  playing(A0),D0
        bsr     midiout
        move.b  playing+1(A0),D0
        bsr     midiout
        move.b  playing+2(A0),D0
        bsr     midiout
        clr.l   playuntil(A0)

 .ELSE

        lea     playing,A0
        move.b  (A0)+,D0
        bsr     midiout
        move.b  (A0)+,D0
        bsr     midiout
        move.b  (A0),D0
        bsr     midiout
        clr.l   playuntil

 .ENDIF

cont:   move.l  (A7)+,A0
        move.l  (A7)+,D0
        move.l  oldvec(PC),-(A7)    ; Alten Vektor auf den Stack
        beq     iret                ; <> 0?
        rts                         ; Ja, anspringen
iret:   addq.l  #4,A7               ; Nein, letzter (Interrupt beenden)
        rte

midiout:btst.b  #1,status           ; Transmitter register empty?
        beq     midiout
        move.b  D0,data
        rts


#ifndef NORCSID
.IF !NORCSID
	.DATA
rcsid:	dc.w	"$Header: /home/mwa/Atari/Presto/RCS/inter.s,v 14.12 92/06/09 02:45:28 marcel Exp $"
.ENDIF
#endif
