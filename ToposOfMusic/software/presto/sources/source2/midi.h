/*
** MIDI-Header
**
** $Id: /home/marcel/Atari/Presto/RPresto/RCS/midi.h,v 14.11 92/06/09 02:43:16 marcel Exp $
**
** $Log:	midi.h,v $
 * Revision 14.11  92/06/09  02:43:16  marcel
 * First revision with RCS IDs
 * 
*/

#ifndef MIDI_H
#define MIDI_H

/* ---------------------------------------------------------------------- */
/* Message-Typ:                                                           */
/* ---------------------------------------------------------------------- */

#define STATUSBYTE(x)    ((x) & 0x80)
#define DATENBYTE(x)   (!((x) & 0x80))

#define CHNMES 0        /* channel message */
#define SYSMES 1        /* system message  */

#define MESTYPE(x) ((((x) & 0xFF) < 0xF0) ? CHNMES : SYSMES)

#define CHNMOD(x)  (((x) & 0xFF) > 0x70) /* channel mode message */
#define CHANNEL(x) ((x) & 0x0F)

/* ---------------------------------------------------------------------- */
/* Message-Status:                                                        */
/*                                                                        */
/* Auswertung ist vom Message-Typ abhaengig und davon, ob das erste oder  */
/* zweite Status-Byte gepr\"uft wird (d.h.: wo n\"otig: channel number aus    */
/* dem Status-Byte ausblenden).                                           */
/* ---------------------------------------------------------------------- */

#define FIRSTBYTE 1
#define SECNDBYTE 2

#define MESSTAT(x,i) \
        (((i==SECNDBYTE) || ((x & 0xFF) >= 0xF0)) ? (x & 0xFF) : (x & 0xF0))

#define NOTEOFF_DEFAULT_VELOCITY(ptr)	(*(ptr)) = 0x40

/* channel voice messages */

#define NOTEOFF   0x80  /* note off */
#define NOTEON    0x90  /* note on */
#define POLYPRES  0xA0  /* poly-key pressure */
#define CNTRCHNG  0xB0  /* control change */
#define PROGCHNG  0xC0  /* program change */
#define CHANPRES  0xD0  /* channel pressure */
#define PITCCHNG  0xE0  /* pitch wheel change */

/* some special controllers */

#define DATAENTRY 0x06
#define REGLSB    0x64	/* Registered parameter number LSB */
#define REGMSB    0x65

/* channel mode messages */

#define LOCLCNTR  0x7A  /* local control */
#define ALLNOFF   0x7B  /* alll notes off */
#define OMNIOFF   0x7C  /* omni-mode off */
#define OMNION    0x7D  /* omni-mode on */
#define MONOON    0x7E  /* mono-mode on */
#define POLYON    0x7F  /* poly-key on */

/* system common messages */

#define SONGPOS   0xF2  /* song position pointer */
#define SONGSEL   0xF3  /* song select */
#define TUNEREQ   0xF6  /* tune request */
#define EOX       0xF7  /* end of system exclusive messages */

/* system real time messages */

#define TIMECLCK  0xF8  /* timing clock */
#define START     0xFA  /* start */
#define CONTSTRT  0xFB  /* continue start */
#define STOP      0xFC  /* stop */
#define ACTSEN    0xFE  /* active sensing */
#define SYSRES    0xFF  /* system reset */

/* system exclusiv messages */

#define SYSEXC    0xF0  /* system exclusive */


/* ---------------------------------------------------------------------- */
/* Masken zur Entscheidung, ob aktuelle MIDI-Message dekodiert wird       */
/* ---------------------------------------------------------------------- */

#define XNOTEOFF   0x000001L  /* note off */
#define XNOTEON    0x000002L  /* note on */
#define XPOLYPRES  0x000004L  /* poly-key pressure */
#define XCNTRCHNG  0x000008L  /* control change */
#define XPROGCHNG  0x000010L  /* program change */
#define XCHANPRES  0x000020L  /* channel pressure */
#define XPITCCHNG  0x000040L  /* pitch wheel change */

#define XLOCLCNTR  0x000080L  /* local control */
#define XALLNOFF   0x000100L  /* alll notes off */
#define XOMNIOFF   0x000200L  /* omni-mode off */
#define XOMNION    0x000400L  /* omni-mode on */
#define XMONOON    0x000800L  /* mono-mode on */
#define XPOLYON    0x001000L  /* poly-key on */

#define XSONGPOS   0x002000L  /* song position pointer */
#define XSONGSEL   0x004000L  /* song select */
#define XTUNEREQ   0x008000L  /* tune request */
#define XEOX       0x010000L  /* end of system exclusive messages */

#define XTIMECLCK  0x020000L  /* timing clock */
#define XSTART     0x040000L  /* start */
#define XCONTSTRT  0x080000L  /* continue start */
#define XSTOP      0x100000L  /* stop */
#define XACTSEN    0x200000L  /* active sensing */
#define XSYSRES    0x400000L  /* system reset */

#define XSYSEXC    0x800000L  /* system exclusive */

/* ---------------------------------------------------------------------- */
/* MIDIfile events */
/* Alle werden mit 0xFF eingeleitet */
/* ---------------------------------------------------------------------- */

#define INSTRUMENT    0x04 /* len strlen(), param name */
#define CHANNELPREFIX 0x20 /* len 1, param cc (channel) */
#define ENDOFTRACK    0x2f /* len 0 */
#define SETTEMPO      0x50 /* len 2, param tttt (tttt/128tel) */
#define TIMESIGNATURE 0x58 /* len 2, param nn dd (Z\"ahler/Nenner, */
                           /*        dd als Zweierpotenz         */

/* ---------------------------------------------------------------------- */

#endif MIDI_H

