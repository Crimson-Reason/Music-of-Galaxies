/*
 * midifile.c: MIDIfile I/O
 *
 * $Log:	midifile.c,v $
 * Revision 14.11  92/06/09  03:22:11  marcel
 * First revision with RCS IDs
 * 
 */

#ifndef	NORCSID
static char rcsid[] = "$Header: /home/marcel/Atari/Presto/RCS/midifile.c,v 14.11 92/06/09 03:22:11 marcel Exp $";
#endif

#include "system.h"

#include <string.h>
#include <stddef.h>
#include <stdlib.h>
#include "ftools.h"
#include <aes.h>
#include <vdi.h>
#include <tos.h>

#include "presto.h"
#include "portab.h"
#include "mdz71.h"
#include "update.h"
#include "midi.h"
#include "musik.h"
#include "global.h"
#include "proto.h"

#ifndef Atari
#include <libc.h>
#endif

/* BIG-ENDIAN! */
#ifndef __LITTLE_ENDIAN__
#define C4(a,b,c,d) ((((long)a)<<24L) | (((long)b)<<16L) | ((c)<<8) | d)
#endif

static void FPUTC(char byte)
{
  if (!GLOB fileerror)
  {
    if (Fwrite(GLOB outfile, 1L, &byte) == 1)
      GLOB chunksize++;
    else
      GLOB fileerror = TRUE;
  }
}


static void FWrite(long size, const void *ptr)
{
  if (!GLOB fileerror)
  {
    if (Fwrite(GLOB outfile, size, ptr) == size)
      GLOB chunksize += size;
    else
      GLOB fileerror = TRUE;
  }
}

void writevarlen(unsigned long value)
{
  char c;
  char buf[5];
  Aint count = 0;

  if ((signed long) value < 0)
  {
    FPUTC(0);
  }
  else
  {
    do{
      c = value & 0x7f;
      value >>= 7;
      buf[count++] = c;
    }while (value);
    while (count > 1)
      FPUTC(buf[--count] | 0x80);
    FPUTC(buf[0]);
  }
}


unsigned long readvarlen(void)
{
  unsigned long value;
  unsigned char c;

  if ((value = getc(GLOB infile)) & 0x80)
  {
    value &= 0x7f;
    do{
      value <<= 7;
      c = getc(GLOB infile);
      value += c & 0x7f;
    }while (c & 0x80);
  }
  return value;
}


unsigned Aint get2(FILE *file)
{
  unsigned Aint value;

  value  = getc(file) << 8;
  value += getc(file);
  return value;
}


unsigned long get3(FILE *file)
{
  unsigned long value;

  value  = (long) getc(file) << 16;
  value += (long) getc(file) << 8;
  value += (long) getc(file);
  return value;
}


unsigned long get4(FILE *file)
{
  unsigned long value;

  value  = (long) getc(file) << 24;
  value += (long) getc(file) << 16;
  value += (long) getc(file) << 8;
  value += (long) getc(file);
  return value;
}


Aint readnotes(double timebase, long offset)
{
  /* Offset wird im Programm eigentlich nicht verwendet */
  long filetime, len;
  Aint trackend, i;
  unsigned char nextbyte, type, channel, sound;
  REC_EVENT *ree_pre;
  PERF_EVENT *pee_beg, *pee_pos;

  filetime = offset; /* 0 */
  trackend = FALSE;
  channel = nextbyte = type = 0;
  while (! trackend && !feof(GLOB infile) && !ferror(GLOB infile))
  {
    /*
    ** Ready for delta-time now
    */
    filetime += readvarlen();
    /*
    ** tracktime ist die aktuelle Zeit
    */

    /*
    ** Ready for event itself
    */
    /*
    ** Running status or new status?
    */
    if ((nextbyte = getc(GLOB infile)) & 0x80)
    {
      if (nextbyte == 0xff) /* Meta-Event? */
        type = getc(GLOB infile); /* Status is next one */
      else
      {
        type = nextbyte; /* Status is the one just read in */
        if (type != 0xf0 && type != 0xf7) /* Not SYSEX? */
          nextbyte = getc(GLOB infile); /* Read another byte */
      }
    }
    if (type < 0x80 || type == 0xf0 || type == 0xf7)
    {
      len = readvarlen();
      switch (type)
      {
      case CHANNELPREFIX:
        if (len)
        {
          channel = getc(GLOB infile);
          len--;
        }
        break;
      case ENDOFTRACK:
        GLOB ende = mtos_time((unsigned long) (timebase * (double) filetime), TRUE);
        trackend = TRUE;
        break;
      case INSTRUMENT:
        sound = mtos_sound(channel);
        if (sound != 0)
        {
          sound--;
          pee_pos = p_duplicate(mtos_time(
               (unsigned long) (timebase * (double) filetime), TRUE));
          /*
          ** Passe alle Orchestrierungen zwischen dieser und dem
          ** dem Trackende an.
          */
          if (pee_pos != NULL)
          {
            if (len > 12)
            {
              for (i = 0; i < 12; i++)
                pee_pos->name[sound][i] = getc(infile);
              pee_pos->name[sound][12] = '\0';
              len -= 12;
            }
            else
            {
              for (i = 0; i < len; i++)
                pee_pos->name[sound][i] = getc(infile);
              pee_pos->name[sound][len] = '\0';
              len = 0;
            }
            pee_beg = pee_pos;
            pee_pos = pee_pos->next;
          }
          /*
          ** Alle Nachfolger updaten
          */
          while (pee_pos != NULL && pee_pos->time < GLOB ende)
          {
            strcpy(pee_pos->name[i], pee_beg->name[i]);
            pee_pos = pee_pos->next;
          }
        }
        break;
      }
      /*
      ** Skip unread bytes
      */
      if (len != 0)
        fseek(GLOB infile, len, SEEK_CUR);
    }
    else
    {
      if (type < 0xf0)
        channel = type & 0x0f;
      switch (type & 0xf0)
      {
      case NOTEON:
      case NOTEOFF:
        if (midi.ree_beg == NULL)
        {
          midi.ree_beg = midi.ree_pos = malloc(sizeof(REC_EVENT));
          if (midi.ree_beg == NULL)
          {
            nomem();
            return 0;
          }
          midi.ree_pos->prev = NULL;
        }
        else
        {
          ree_pre = midi.ree_pos;
          midi.ree_pos = malloc(sizeof(REC_EVENT));
          if (midi.ree_pos == NULL)
          {
            nomem();
            return 0;
          }
          midi.ree_pos->prev = ree_pre;
          ree_pre->next = midi.ree_pos;
        }
        midi.ree_pos->next   = NULL;
        midi.ree_pos->time   = (unsigned long)
                               (timebase * (double) filetime);
        midi.ree_pos->anz    = 3;
        midi.ree_pos->dat[0] = type;
        midi.ree_pos->dat[1] = nextbyte;
        midi.ree_pos->dat[2] = getc(infile);
        break;
      case PROGCHNG:
        sound = mtos_sound(channel);
        pee_pos = p_duplicate(mtos_time(
             (unsigned long) (timebase * (double) filetime), TRUE));
        if (sound != 0 && pee_pos != NULL)
        {
          do{
            /*
            ** Kanal und Programm setzen
            */
            pee_pos->chan[sound - 1] = channel + 1;

            /*
            ** Alle Ikonen desselben Kanales entsprechend ab\"andern
            */
            for (i = 0; i < 16; i++)
            {
              if (pee_pos->chan[i] == channel + 1)
                pee_pos->prog[i] = (nextbyte & 0x7f) + 1;
            }
            pee_pos = pee_pos->next;
          }while (pee_pos != NULL && pee_pos->time < GLOB ende);
        }
        break;
      case CHANPRES:
        /*
        ** Unsupported; skip parameter byte
        ** (has already been read in as "nextbyte")
        */
        break;
      case POLYPRES:
      case CNTRCHNG:
      case PITCCHNG:
        /*
        ** Unsupported; skip parameter bytes
        ** (one has already been read in as "nextbyte")
        */
        getc(infile);
        break;
      }
    }
  } /* end while */
  return 1;
}


long findchunk(long name, long *size, long fsize, long next)
/*
** size is passed as the minimum size and returned as the actual
** size available.
** The return value is either -1 or the start of the next chunk
*/
{
  union{
    unsigned long txt;
    char ch[4];
  }actname;
  long actsize;
  unsigned long fpos;

  fpos = next;
  if (fpos == fsize)
    return -1;
  fseek(GLOB infile, next, SEEK_SET);
  while (!feof(GLOB infile) && !ferror(GLOB infile) && fpos < fsize)
  {
    actname.txt = get4(GLOB infile);
    actsize = get4(GLOB infile);
    /*
    ** G\"ultiger Headerchunk gefunden?
    */
    if (actsize > 0x00ffffffL
       || actname.ch[0] < ' ' || actname.ch[0] >= 0x7f
       || actname.ch[1] < ' ' || actname.ch[1] >= 0x7f
       || actname.ch[2] < ' ' || actname.ch[2] >= 0x7f
       || actname.ch[3] < ' ' || actname.ch[3] >= 0x7f)
      return -1L;

    if (actname.txt == name && actsize >= *size && !feof(GLOB infile))
    {
      *size = actsize;
      fpos += 8;
      return fpos + actsize;
    }
    fpos += actsize + 8;
    fseek(GLOB infile, fpos, SEEK_SET);
  }
  return -1L;
}


Aint load_midi(char fname[], char msg[], Aint pos)
{
  Aint format, ntrks, i;
  long nextpos, size, fsize;
  char alert[100];
  double timebase;
  TAKT_EVENT *tae_pos;
  PERF_EVENT *pee_pos;

  graf_mouse(HOURGLASS, NULL);
  clear_mt(1, 11360);

  GLOB anfang = pos;
  GLOB ende = pos + 1; /* Minimum, wird noch erh\"oht! */
#ifdef TEMP_AWAY
  blk_graphinp(TRUE);
#endif
  /*
  ** Tonwandlungstabelle l\"oschen
  */
  for (i = 0; i < 16; i++)
    GLOB msoundtable[i] = 0;

  if (!set_timemap(TRUE, pos))
    return 0;

  tae_pos = get_takt(pos);

  if (!tae_pos->nenner || !tae_pos->zaehler || !tae_pos->aufloesung)
  {
    graf_mouse(ARROW, NULL);
#ifdef GERMAN
    form_alert(1, "[3][|Das aktuelle Metronom|ist ung\201ltig!][Abbruch]");
#else
    form_alert(1, "[3][|The current metronome |is invalid!][Cancel]");
#endif
    return 0;
  }
  
  GLOB infile = fopen(fname, "rb");
  if (infile == NULL)
  {
    graf_mouse(ARROW, NULL);
#ifdef GERMAN
    sprintf(alert, "[3][|Datei %s|nicht gefunden!][Abbruch]", msg);
#else
    sprintf(alert, "[3][|File %s |not found!][Cancel]", msg);
#endif
    form_alert(1, alert);
    return 0;
  }

  fsize = lseek(fileno(GLOB infile), 0L, SEEK_END);
  rewind(GLOB infile);

  size = 6;
  nextpos = findchunk(C4('M','T','h','d'), &size, fsize, 0);
  if (nextpos >= 0)
  {
    format = get2(GLOB infile);
    ntrks = get2(GLOB infile);
    GLOB division = get2(GLOB infile);
    if (feof(GLOB infile) || ferror(GLOB infile)
        || format < 0 || format > 1 || ntrks <= 0 || division <= 0)
    {
      graf_mouse(ARROW, NULL);
#ifdef GERMAN
      form_alert(1, "[3][|Falsches Dateiformat!|(Fehler im Header)][Abbruch]");
#else
      form_alert(1, "[3][|Bad file format!][Cancel]");
#endif
      fclose(infile);
      return 0;
    }
  }
  else
  {
    graf_mouse(ARROW, NULL);
#ifdef GERMAN
    form_alert(1, "[3][|Falsches Dateiformat!|(Kein Header)][Abbruch]");
#else
    form_alert(1, "[3][|Bad file format!][Cancel]");
#endif
    fclose(infile);
    return 0;
  }

  timebase = (double) tae_pos->aufloesung * (double) tae_pos->nenner
             / (double) get_tempo(pos) / (double) division
             / 4.0 /*viertel*/ * 60.0 * 200.0;

  size = 0;
  while (ntrks-- && !feof(infile)
         && (nextpos = findchunk(C4('M','T','r','k'), &size, fsize, nextpos)) >= 0)
  {
    term_record();

    pee_pos = p_duplicate(pos);

    /*
    ** mtos_sound() holt sich Infos aus pee_pos!!!!!!!!!
    */
    GLOB score.pee_pos = pee_pos;

    if (pee_pos == NULL)
    {
      fclose(infile);
      return 0;
    }

    if (readnotes(timebase, 0))
    {
      if (mtos_key(TRUE, FALSE)) /* Timemap Ja, Keyboard Nein */
        merge_score(&GLOB key);
    }
    else
      break;
    
    if (nextpos >= fsize)
      break;
    size = 0;

    /*
    ** Kanalnummern weitervererben
    */
    while (pee_pos != NULL && pee_pos->time < GLOB ende)
    {
      for (i = 0; i < 16; i++)
      {
        if (GLOB msoundtable[i] >= 1 && GLOB msoundtable[i] <= 16)
          pee_pos->chan[i] = GLOB msoundtable[i];
      }
      pee_pos = pee_pos->next;
    }
    
    /*
    ** Alle hier benutzten Kan\"ale als besetzt kennzeichnen
    */
    for (i = 0; i < 16; i++)
    {
      if (GLOB msoundtable[i] != 0)
        GLOB msoundtable[i] = 0xff;
    }
  }
  fclose(infile);

#if 0 /* Tja, ist recht eklig und hat auch schon einmal zu einem Absturz
      ** gefuehrt, wobei nicht klar ist, ob der von da kommt...
      */

  /*
  ** Evt. noch Tempokurve anpassen
  */
  if (timebase < 0.99 || timebase > 1.01)
  {
#ifdef GERMAN
    if (form_alert(1, "[2][|Soll die Tempokurve dem MIDI- |File angepasst werden?][Ja|  Nein  ]") == 1)
#else
    if (form_alert(1, "[2][|Do you want to adapt |the tempo to the |MIDI file?][Yes|   No   ]") == 1)
#endif
      blk2_ttmap(0, timebase);
  }
#endif
  
  set_nullpunkt(TRUE, 1);

  graf_mouse(ARROW, NULL);
  return 1;
}


Aint loadmidi(Aint pos)
{
  Aint button, i;
  char ch_name[128];

  if (_GemParBlk.global[0] >= 0x140)
#ifdef GERMAN
    fsel_exinput(GLOB mpath, GLOB mname, &button, "MIDI ZULADEN");
#else
    fsel_exinput(GLOB mpath, GLOB mname, &button, "MERGE MIDI");
#endif
  else
    fsel_input(GLOB mpath, GLOB mname, &button);
  if (button && GLOB mname[0] != '\0')
  {
    force_ext(GLOB mpath, ".MID");
    force_ext(GLOB mname, ".MID");
    strcpy(ch_name, GLOB mpath);
    i = 0;
    while (ch_name[i] != '\0')
      i++;
    while (ch_name[i] != '\\')
      i--;
    ch_name[++i] = '\0';
    load_midi(strcat(ch_name, GLOB mname), GLOB mname, pos);
    return 1;
  }
  else
    return 0;
}

/********************************************************************/

static const char endoftrack[3] = {0xff, ENDOFTRACK, 0x00};
static const char instrument[3] = {0x00, 0xff, INSTRUMENT}; /* Deltatime am Anfang */
static const char settempo[4] = {0x00, 0xff, 0x51, 0x03}; /* Mit Deltatime */
static const char timesig[4] = {0x00, 0xff, 0x58, 0x04}; /* Mit Deltatime */

Aint store_midi(char fname[], char msg[], Aint ask, Aint a, Aint e)
{
  Aint i, ntrks, error, length, tempo, retval;
  char enabled[16], exist[16];
  char alert[110];
  long filepos;
  long endtime, time, mendtime;
  Aint nbits;
  NOTE_EVENT *noe_pos, *noe_beg;
  TAKT_EVENT *tae_pos;
  PLAY_EVENT *ple_pos;
  PROG_EVENT *pro_pos;
  struct MThd{
    long name;
    long size;
    Aint format;
    Aint ntrks;
    Aint division;
  } header;
  struct Mtrk{
    long name;
    long size;
  } track;
  union{
    char c[4];
    long l;
  } tttttt;
  double division;

  graf_mouse(HOURGLASS, NULL);

  /*
  ** Aktuellen "enabled"-Status speichern
  */
  for (i = 0; i < 16; i++)
  {
    enabled[i] = GLOB score.enabled[i];
    GLOB score.enabled[i] = FALSE;
    exist[i] = FALSE;
  }

  /*
  ** Tempocache l\"oschen (noetig wegen unterschiedlicher Skalierung)
  */
  clear_mt(1, 11360);

  /*
  ** Bereich durchsuchen
  */
  noe_pos = GLOB score.noe_beg;
  while (noe_pos != NULL && noe_pos->time < a)
    noe_pos = noe_pos->next;
  
  while (noe_pos != NULL && noe_pos->time < e)
  {
    if (noe_pos->time + noe_pos->dauer < e)
      exist[noe_pos->sound - 1] = TRUE;
    noe_pos = noe_pos->next;
  }
  
  ntrks = 0;
  for (i = 0; i < 16; i++)
  {
    if (exist[i] && enabled[i])
      ntrks++;
  }

  if (ntrks == 0)
  {
#ifdef GERMAN
    form_alert(1, "[3][|Keine abzuspeichernden Noten|im gew\204hlten Bereich!][Abbruch]");
#else
    form_alert(1, "[3][|No notes need to be |saved in the |selected block!][Cancel]");
#endif
    retval = -1;
    goto end;
  }

  tempo = get_tempo(a);
  tae_pos = get_takt(a);
  if (tae_pos->aufloesung == 0 || tae_pos->nenner == 0)
  {
#ifdef GERMAN
    form_alert(1, "[3][|Das MIDI-File ben\224tigt |einen definierten Takt! ][Abbruch]");
#else
    form_alert(1, "[3][|MIDI files need valid |bar information! ][Cancel]");
#endif
    retval = -1;
    goto end;
  }

  /*
  ** Test, ob Datei mit diesem Namen schon existiert
  */
  if (ask && (Fsfirst(fname, 0x01) == 0))
  {
    graf_mouse(ARROW, NULL);
    sprintf(alert,
#ifdef GERMAN
         "[1][|Die Datei %s|ist schon vorhanden!|\232berschreiben?][OK|Abbruch]", msg);
#else
         "[1][|File %s |already exists! |Overwrite?][OK|Cancel]", msg);
#endif
    if (form_alert(1, alert) == 2)
    {
      retval = -1; /* 0 heisst, dass die Datei gel\"oscht werden soll... */
      goto end;
    }

    graf_mouse(HOURGLASS, NULL);
  }

  if ((outfile = (int)Fcreate(fname, 0x00)) < 0)
  {
    graf_mouse(ARROW, NULL);
#ifdef GERMAN
    form_alert(1, "[2][|Fehler beim Anlegen|der Datei!|(Schreibschutz?)][Abbruch]");
#else
    form_alert(1, "[2][|Error creating|the file!|(Write protect?)][Cancel]");
#endif
    retval = -1;
    goto end;
  }
  else
    GLOB fileerror = FALSE;

  /*
  ** Header schreiben
  */
  header.name = C4('M','T','h','d');
  header.size = 6;
  header.format = 1;
  header.ntrks = ntrks;
  division = (double) (tae_pos->aufloesung * tae_pos->nenner)
             / (double) (tempo * 4 /* viertel */)
             * 60.0 * 200.0;
  header.division = (Aint) division;
  GLOB scale = 60.0 * 200.0 * (double) header.division / division;
  recalc_timemap(TRUE);

  FWrite(sizeof(header), &header);
  filepos = sizeof(header);

  /*
  ** Globale Daten vorberechnen
  */
  error = !set_timemap(TRUE, a);
  endtime = mt_stom_time(e, TRUE, -1) - GLOB realt_offset;
  for (i = 0; i < 16; i++)
  {
    if (exist[i] && enabled[i])
    {
      mendtime = mt_stom_time(e, TRUE, i) - GLOB realt_offset;
      if (mendtime > endtime)
        endtime = mendtime;
    }
  }

  /*
  ** Alle Ikonen durchgehen
  */
  for (i = 0; i < 16 && !error && !GLOB fileerror; i++)
  {
    /* Haesslicher kleiner Zeittrick */
    time = GLOB realt_offset;
    if (exist[i] && enabled[i])
    {
      track.name = C4('M','T','r','k');
      track.size = 0;
      FWrite(sizeof(track), &track);

      /*
      ** Chunkgr\"osse wird erst ab hier gemessen
      */
      chunksize = 0;

      for (nbits = 0; nbits < 16; nbits++)
        if ((1 << nbits) == tae_pos->nenner)
          break;
      if (nbits == 16)
        nbits = -1;

      if (tae_pos->zaehler > 0 && tae_pos->zaehler < 256 && nbits >= 0
       && tae_pos->aufloesung > 0)
      {
        tttttt.c[0] = tae_pos->zaehler; /* 4/		*/
        tttttt.c[1] = nbits;		/*   4-Takt	*/
        tttttt.c[2] = 96 >> nbits;	/* MIDI clocks pro Metronomclick */
        tttttt.c[3] = 8;		/* Anzahl 32tel-Noten pro viertel */
        FWrite(4, GLOB timesig);
        FWrite(4, tttttt.c);
      }

      /*
      ** Suche nach dem ersten Ereignis mit t >= a,
      ** an dem die Transformation in MIDI-Daten erfolgt
      */
      noe_beg = GLOB score.noe_beg;
      while (noe_beg != NULL)
      {
        if (noe_beg->time >= a)
          break;
        else
          noe_beg = noe_beg->next;
      }

      GLOB score.enabled[i] = TRUE;
      if (!error) error = !stom_perf(BSCORE, a, TRUE);
      if (!error) error = !stom_noe_queue(GLOB score.pee_beg,
                                    noe_beg, e, 0, TRUE);
      if (!error) error = !cd_stom_contdata(a, e, 0);

      tttttt.l = 60 * 1000000L /* Mikrosekunden pro Minute */
                / tempo * tae_pos->aufloesung * tae_pos->nenner / 4L;
      FWrite(4, GLOB settempo);
      FWrite(3, &tttttt.c[1]); /* Die untersten 3 Bytes schreiben */

      ple_pos = GLOB midi.ple_beg;
      pro_pos = GLOB midi.pro_beg;

      /* Noch ein paar Tricks mit der Zeit */
      /* Diese kann irgendwo vor der aktuellen 0-Zeit stehen; dorthin
      ** verschieben, damit es keine negativen Daten gibt
      */
      pro_pos->time = GLOB realt_offset;
      time = GLOB realt_offset;

      while (ple_pos != NULL && pro_pos != NULL
             && !error && !GLOB fileerror)
      {
        /*
        ** abwechselnd in Ton-Ereignis-Kette und in Performance-Kette
        ** nachsehen, ob die Zeit zum Ausgeben gekommen ist
        */
        while (pro_pos != NULL && (ple_pos == NULL ||
               (ple_pos != NULL && pro_pos->time <= ple_pos->time)))
        {
          /*
          ** Program Change
          */
          if (pro_pos->anz > 0)
          {
            writevarlen(pro_pos->time - time);
            FWrite(2, pro_pos->dat);
            time = pro_pos->time;
            length = (Aint) strlen(pro_pos->comes_from->name[i]);
            if (length > 0)
            {
              FWrite(3, GLOB instrument);
              writevarlen(length);
              FWrite(length, pro_pos->comes_from->name[i]);
            }
          }
          pro_pos = pro_pos->next;
        }
        while (ple_pos != NULL && (pro_pos == NULL ||
               (pro_pos != NULL && ple_pos->time < pro_pos->time)))
        {
          /*
          ** Ton-Ereignis ausgeben
          */
          writevarlen(ple_pos->time - time);
          FWrite(3, ple_pos->dat);
          time = ple_pos->time;

          ple_pos = ple_pos->next;
        }
      }

      /*
      ** End-of-track schreiben
      */
      writevarlen(endtime - time); /* deltatime */
      FWrite(3, endoftrack);

      /*
      ** Update Chunksize
      */
      track.size = chunksize;
      Fseek(filepos, outfile, SEEK_SET);
      FWrite(sizeof(track), &track);

      filepos += chunksize; /* Durch das obere FWrite wird die Chunksize noch erh\"oht!!! */
      Fseek(filepos, outfile, SEEK_SET);

      GLOB score.enabled[i] = FALSE;
    }
  }

  Fclose(outfile);

  retval = !GLOB fileerror;

end:
  /*
  ** Alten "enabled"-Status zur\"uckholen
  */
  for (i = 0; i < 16; i++)
    GLOB score.enabled[i] = enabled[i];
  GLOB scale = 12000.0;
  /*
  ** Tempocache l\"oschen (noetig wegen unterschiedlicher Skalierung)
  */
  clear_mt(1, 11360);
  recalc_timemap(TRUE);

  graf_mouse(ARROW, NULL);

  if (GLOB fileerror)
#ifdef GERMAN
    form_alert(1, "[1][|Diskette voll!][Abbruch]");
#else
    form_alert(1, "[1][|Disk full!][Cancel]");
#endif

  set_nullpunkt(TRUE, 1);

  return retval;
}


void storemidi(Aint a, Aint e)
{
  char oldname[14], ch_name[128];
  Aint ok, i, button;

  strcpy(oldname, GLOB mname);
  /*
  ** Falls FSEL einen Fehler meldet (bei TOS 1.4 "Speicher voll"),
  ** dann automatisch abspeichern.
  */
  if (_GemParBlk.global[0] >= 0x140)
    ok = fsel_exinput(GLOB mpath, GLOB mname, &button,
#ifdef GERMAN
                      "MIDI SPEICHERN");
#else
                      "STORE MIDI");
#endif
  else
    ok = fsel_input(GLOB mpath, GLOB mname, &button);
  if (!ok)
  {
    button = TRUE;
    strcpy(GLOB mname, "__SAVE__.MID");
  }
  if (button && GLOB mname[0] != '\0')
  {
    force_ext(GLOB mpath, ".MID");
    force_ext(GLOB mname, ".MID");
    strcpy(ch_name, GLOB mpath);
    i = 0;
    while (ch_name[i] != '\0')
      i++;
    while (ch_name[i] != '\\')
      i--;
    ch_name[i + 1] = '\0';
    strcat(ch_name, GLOB mname);
    ok = store_midi(ch_name, GLOB mname, strcmp(GLOB mname, oldname),
                    a, e);
    if (ok == 0)
      remove(ch_name);
  }
}

