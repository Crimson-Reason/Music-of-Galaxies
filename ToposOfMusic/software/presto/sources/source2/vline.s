*
* Macht eine vertikale Linie
*
* Aufruf aus Turbo-C:
* void vline(int x);
*
* phy_base muss am Offset 0 in der Struktur stehen, auf die "g" zeigt
*
* $Log:	vline.s,v $
* Revision 14.12  92/06/09  02:45:36  marcel
* *** empty log message ***
* 
* Revision 14.11  92/06/09  02:39:04  marcel
* First revision with RCS IDs 
*

struct = 0 ; Innerhalb der GLOBAL struct?

 .IF struct
 
phy_base = 0                            ; Offset

        .IMPORT g

 .ELSE

        .IMPORT phy_base

 .ENDIF

        .EXPORT vline

x0      .EQU    38
y0      .EQU    108

vline:  move.w	D1,-(A7)
	cmp.w	#568,D0		;D0>=568?
	bcs	vok
	sub.w	#568,D0		;ja, verkleinern
vok:    add.w   #x0,D0
        move.w  D0,D1
        not.w   D0
        lsr.w   #3,D1

 .IF struct

        movea.l g,A0                   ; Hole den globalen Zeiger
        movea.l phy_base(A0),A0        ; Und nimm darin das Offset

 .ELSE

        movea.l phy_base,A0

 .ENDIF


ok:     move.w	(A7),D2
	mulu	#y0,D2
	adda.l	D2,A0                  ; ...von dieser das Offset im
        adda.w  D1,A0                  ; Bildspeicher
        move.w  (A7)+,D1

	REPT	71
        bchg    D0,(A0)
        adda.w  D1,A0
        ENDM

        rts

#ifndef NORCSID
.IF !NORCSID
	.DATA
rcsid:	dc.w	"$Header: /home/mwa/Atari/Presto/RCS/vline.s,v 14.12 92/06/09 02:45:36 marcel Exp $"
.ENDIF
#endif

