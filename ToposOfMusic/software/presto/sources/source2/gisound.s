*
* GISOUND macht ein bisschen Musik auf dem GI-Chip
*
* Aufrufe aus Turbo-C (im Supervisormodus):
*
* void gi_init(void)             initialisiert den Soundchip
* void gi_play(int soundlist[2]) A0 zeigt auf zwei Worte,die in den Chip
*                                wandern sollen
*
* 10.04.90 mw Fehler in gi_play() gefunden (A2 kommt falsch zur\"uck,
*             wenn im wirklich bl\"odesten Moment ein Interrupt erfolgt)
*
* $Log:	gisound.s,v $
* Revision 14.12  92/06/09  02:45:27  marcel
* *** empty log message ***
* 
* Revision 14.11  92/06/09  02:39:04  marcel
* First revision with RCS IDs 
*

          .EXPORT gi_init, gi_play

gi_base = $ffff8800

gi_init:  move.l  #init,D0
          moveq   #22/2 - 1,D1		; Tja, PureAsm.... size=22
          move.l  D0,A0                 ; Nur zur Verwirrung
          neg.l   D0
          lea     0(A0,D0.l),A1         ; sub.l A1,A1
send:     move.w  (A0)+,D0
          movep.w D0,gi_base(A1)
          dbf     D1,send
          rts


gi_play:  suba.l  A1,A1
; Funktioniert auf Falcon nicht, da die Adresse GI jetzt vollstÑndig
; ausdekodiert wird und er nicht mehr mehrfach gespiegelt ist.
;          move.l  (A0),D0
;          movep.l D0,gi_base(A1)
; So, das folgende sollte auch fÅr den Falcon gehen:
	  move.w   (A0)+,D0
	  movep.w  D0,gi_base(A1)
	  move.w   (A0),D0
	  movep.w  D0,gi_base(A1)
          rts

          .DATA
init:     dc.w $000,$100,$200,$300,$400,$500,$600
          dc.w $7FE,$810,$B80,$C01
;size    = (*) - init ;Der neue PureAsm will das nicht...
size     = 22

#ifndef NORCSID
.IF !NORCSID
	.DATA
rcsid:	dc.w	"$Header: /home/mwa/Atari/Presto/RCS/gisound.s,v 14.12 92/06/09 02:45:27 marcel Exp $"
.ENDIF
#endif
