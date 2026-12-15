/*
 * mfile.c: Score-I/O
 *
 * $Log: mfile.c,v $
 * Revision 14.11  92/06/09  03:22:09  marcel
 * First revision with RCS IDs
 *
 */

#ifndef  NORCSID
static char rcsid[] = "$Header: /home/marcel/Atari/Presto/RCS/mfile.c,v 14.11 92/06/09 03:22:09 marcel Exp $";
#endif

#include "system.h"

#include "midi.h"
#include "musik.h"

#include <aes.h>
#include <vdi.h>
#include "ftools.h"
#include <stdlib.h>
#include <string.h>
#include "portab.h"
#include "proto.h"

#include "update.h"
#include "mdz71.h"
#include "global.h"


void force_ext(name, ext)
char *name, *ext;
{
/* Beispiele:
 * force_ext("HALLO.C", ".ASM")         -> "HALLO.ASM"
 * force_ext("HALLO.C", "RSC.TXT")      -> "HALLORSC.TXT"
 * force_ext("FILENAME.C", "RSC.TXT")   -> "FILENRSC.TXT"
 * force_ext("F:\HALLO\C.RSC", "RSC.S") -> "F:\HALLO\CRSC.S"
*/
  char *backslash;
  char *dot;
  long fnl; /* File Name Length */
  long nel; /* Non-Extension Filename Length */
            /* L\"ange des nicht-Extension-Teiles von ext */

  dot = ext;
  while (*dot && *dot != '.')
    dot++;
  nel = dot-ext; /* L\"ange */

  if (*name && name[1]==':') name += 2; /* Laufwerksdoppelpunkt? */
  backslash = name; /* Falls kein Backslash */

  /* Liefere in backslash den Zeiger auf den Dateinamen: */
  while (*name)
  {
    if (*name++ == '\\')
      backslash = name;
  }

  /* Finde '.' oder '\0': */
  dot = backslash;
  while (*dot && *dot != '.')
    dot++;
  fnl = dot-backslash;

  if (fnl+nel > 8) /* Zusammen l\"anger als 8 Zeichen */
  {
    dot -= fnl+nel-8;
  }

  /* Kopiere neue Extension: */
  while ((*dot++ = *ext++) != 0);
}


/* ----------------------------------------------------------------------- */
/* load_score()                                                            */
/* ----------------------------------------------------------------------- */

/*
** ACHTUNG: Ist genau auf load_file() ausgelegt!!!
*/
static void score_merge(SCORE *merge, Aint pos)
{
  NOTE_EVENT *noe_pre, *noe_pos;
  PERF_EVENT *pee_pre, *pee_pos;
  TIME_EVENT *tie_pre, *tie_pos;
  TAKT_EVENT *tae_pre, *tae_pos;

  if (merge->noe_pos != NULL)
  {
    noe_pos = GLOB score.noe_beg;
    noe_pre = NULL;
    while (noe_pos != NULL && noe_pos->time <= pos)
    {
      noe_pre = noe_pos;
      noe_pos = noe_pos->next;
    }
    merge->noe_beg->prev = noe_pre;
    merge->noe_pos->next = noe_pos;
    if (noe_pre != NULL)
      noe_pre->next = merge->noe_beg;
    else
      GLOB score.noe_beg = GLOB score.noe_pos = merge->noe_beg;
    if (noe_pos != NULL)
      noe_pos->prev = merge->noe_pos;
  }

  if (merge->pee_pos != NULL)
  {
    pee_pos = GLOB score.pee_beg;
    pee_pre = NULL;
    while (pee_pos != NULL && pee_pos->time <= pos)
    {
      pee_pre = pee_pos;
      pee_pos = pee_pos->next;
    }
    merge->pee_beg->prev = pee_pre;
    merge->pee_pos->next = pee_pos;
    if (pee_pre != NULL)
      pee_pre->next = merge->pee_beg;
    else
      GLOB score.pee_beg = GLOB score.pee_pos = merge->pee_beg;
    if (pee_pos != NULL)
      pee_pos->prev = merge->pee_pos;
  }

  if (merge->tie_pos != NULL)
  {
    tie_pos = GLOB score.tie_beg;
    tie_pre = NULL;
    while (tie_pos != NULL && tie_pos->time <= pos)
    {
      tie_pre = tie_pos;
      tie_pos = tie_pos->next;
    }
    merge->tie_beg->prev = tie_pre;
    merge->tie_pos->next = tie_pos;
    if (tie_pre != NULL)
      tie_pre->next = merge->tie_beg;
    else
      GLOB score.tie_beg = GLOB score.tie_pos = merge->tie_beg;
    if (tie_pos != NULL)
      tie_pos->prev = merge->tie_pos;
  }

  if (merge->tae_pos != NULL)
  {
    tae_pos = GLOB score.tae_beg;
    tae_pre = NULL;
    while (tae_pos != NULL && tae_pos->time <= pos)
    {
      tae_pre = tae_pos;
      tae_pos = tae_pos->next;
    }
    merge->tae_beg->prev = tae_pre;
    merge->tae_pos->next = tae_pos;
    if (tae_pre != NULL)
      tae_pre->next = merge->tae_beg;
    else
      GLOB score.tae_beg = GLOB score.tae_pos = merge->tae_beg;
    if (tae_pos != NULL)
      tae_pos->prev = merge->tae_pos;
  }
}


Aint load(Aint pos)
{
  Aint button, i;
  char ch_name[128];

  if (_GemParBlk.global[0] >= 0x140)
    fsel_exinput(GLOB ppath, GLOB pname, &button,
#ifdef GERMAN
                 pos == 0 ? "SCORE LADEN" : "ZULADEN");
#else
                 pos == 0 ? "LOAD SCORE" : "MERGE SCORE");
#endif
  else
    fsel_input(GLOB ppath, GLOB pname, &button);
  if (button && GLOB pname[0] != '\0')
  {
    force_ext(GLOB ppath, ".STO");
    force_ext(GLOB pname, ".STO");
    strcpy(ch_name, GLOB ppath);
    i = 0;
    while (ch_name[i] != '\0')
      i++;
    while (ch_name[i] != '\\')
      i--;
    ch_name[++i] = '\0';
    load_score(strcat(ch_name, GLOB pname), GLOB pname, pos);
    /* Bei ZULADEN nicht setzen */
    if (pos == 0)
      set_score_name(GLOB pname);
    return 1;
  }
  else
    return 0;
}


Aint load_score(char *filename, char *msg, Aint pos)
{
   /* msg == NULL heisst, keine Alert, falls das File nicht da ist */
   SCORE        myscore;
   CHUNK_HEADER	chunk;
   NOTE_EVENT   *noe_neu;
   PERF_EVENT   *pee_neu;
   TIME_EVENT   *tie_neu;
   TAKT_EVENT   *tae_neu;

   FILE         *fp_in;
   Aint          endtime;
   long			i;
   char         alert[100];
   Aint          last, offset;
   long		nextpos, unknown, chunksread;
   bool		success;

   /*
   ** Suche n\"achstes Ereignis
   */
   endtime = 11360+1;
   if (pos != 0)
   {
     noe_neu = GLOB score.noe_beg;
     while (noe_neu != NULL && noe_neu->time < pos)
       noe_neu = noe_neu->next;
     if (noe_neu != NULL)
       endtime = noe_neu->time;
     if (endtime <= pos + 3)
     {
#ifdef GERMAN
       form_alert(1, "[2][|Hier ist kein Platz mehr frei!][Abbruch]");
#else
       form_alert(1, "[2][|No free space |at this point! ][Cancel]");
#endif
       return 0;
     }
     else
     {
       GLOB anfang = pos;
       GLOB ende = endtime;
#ifdef TEMP_AWAY
       blk_graphinp(TRUE);
#endif
       blk_ptdel(GLOB anfang == 1 ? 2 : GLOB anfang, GLOB ende);
       blk2_ltmap(0, 0);
     }
   }

   /*
   ** Warnmeldung, falls der Score bereits belegt ist
   */
   if (GLOB score.noe_beg != NULL && pos == 0)
      {
      if (form_alert(1,
#ifdef GERMAN
"[2][Diese Operation l\204scht den|bestehenden Score-Inhalt][OK|Abbruch]")
#else
"[2][|This operation deletes the |contents of the current |global score!][OK|Cancel]")
#endif
          == 2)
         return 0;
      }

   /*
   ** Biene anzeigen
   */
   graf_mouse(HOURGLASS, NULL);

   if ((fp_in = fopen(filename, "rb")) == NULL)
    {
      graf_mouse(ARROW, NULL);
      if (msg != NULL)
      {
#ifdef GERMAN
        sprintf(alert, "[3][|Datei %s|nicht gefunden!][Abbruch]", msg);
#else
        sprintf(alert, "[3][|File %s|not found!][Cancel]", msg);
#endif
        form_alert(1, alert);
      }
      return 0;
    }

   if (pos == 0)
     term_score();

   /*
   ** Score-Datenstruktur einlesen
   */
   if (!fread(&myscore, sizeof(SCORE), 1, fp_in))
      {
      graf_mouse(ARROW, NULL);
#ifdef GERMAN
      form_alert(1, "[1][|Falsches Dateiformat!][  OK  ]");
#else
      form_alert(1, "[1][|Bad file format!][  OK  ]");
#endif

      graf_mouse(HOURGLASS, NULL);
      if (pos == 0)
        init_score();
      fclose(fp_in);
      graf_mouse(ARROW, NULL);
      return(0);
   }

   if (strncmp(myscore.magic, M_PRESTO, 10))
   {
      graf_mouse(ARROW, NULL);
      form_alert(1,
#ifdef GERMAN
        "[1][|Diese Datei enth\204lt keine|g\201ltigen Scoredaten][Abbruch]");
#else
        "[1][|This file does not |contain any score data!][Cancel]");
#endif

      if (pos == 0)
        init_score();
      fclose(fp_in);
      return(0);
   }

   /*
   ** Initialisierung des Pointer-Ketten
   */
   myscore.noe_beg  = NULL;
   myscore.noe_pos  = NULL;
   myscore.pee_beg  = NULL;
   myscore.pee_pos  = NULL;
   myscore.tie_beg  = NULL;
   myscore.tie_pos  = NULL;
   myscore.tae_beg  = NULL;
   myscore.tae_pos  = NULL;

   /*
   ** Kette der Ton-Ereignisse einlesen
   */
   last = pos;
   for (i = 0; i < myscore.anz_note; i++)
   {
      /*
      ** neuen Speicherplatz holen
      */
      if ((noe_neu = (NOTE_EVENT *)malloc(sizeof(NOTE_EVENT))) == NULL)
      {
         nomem();
         if (pos == 0)
           init_score();
         fclose(fp_in);
         return(0);
      }

      /*
      ** einlesen
      */
      if (!fread(noe_neu, NOE_SIZE, 1, fp_in))
      {
         graf_mouse(ARROW, NULL);
         form_alert(1,
#ifdef GERMAN
             "[1][|Fehler beim Lesen|der Noten!][Abbruch]");
#else
             "[1][|Error reading the notes!][Cancel]");
#endif

         if (pos == 0)
           init_score();
         fclose(fp_in);
         return(0);
      }

      /*
      ** verketten
      */
      if (pos != 0)
        noe_neu->time += pos - 1;
      if (noe_neu->time >= endtime || noe_neu->time < last)
        free(noe_neu);
      else
      {
        noe_neu->next = NULL;
        noe_neu->prev = myscore.noe_pos;

        if (myscore.noe_pos == NULL)
          myscore.noe_beg = noe_neu;
        else
          myscore.noe_pos->next = noe_neu;

        myscore.noe_pos = noe_neu;
        last = noe_neu->time;
      }
    }

   /*
   ** Kette der Performance-Ereignisse einlesen
   */
   last = pos;
   for (i = 0; i < myscore.anz_perf; i++)
      {
      /*
      ** neuen Speicherplatz holen
      */
      if ((pee_neu = (PERF_EVENT *)malloc(sizeof(PERF_EVENT))) == NULL)
         {
         nomem();
         if (pos == 0)
           init_score();
         fclose(fp_in);
         return(0);
         }

      /*
      ** einlesen
      */
      if (!fread(pee_neu, PEE_SIZE, 1, fp_in))
      {
         graf_mouse(ARROW, NULL);
         form_alert(1,
#ifdef GERMAN
           "[1][Fehler beim Lesen|der Orchestrierungen!][Abbruch]");
#else
           "[1][Error reading the |orchestration information!][Cancel]");
#endif

         if (pos == 0)
           init_score();
         fclose(fp_in);
         return(0);
      }

      /*
      ** verketten
      */
      if (pos != 0)
        pee_neu->time += pos - 1;
      if (pee_neu->time >= endtime || pee_neu->time <= last)
        free(pee_neu);
      else
      {
        pee_neu->next = NULL;
        pee_neu->prev = myscore.pee_pos;

        if (myscore.pee_pos == NULL)
          myscore.pee_beg       = pee_neu;
        else
          myscore.pee_pos->next = pee_neu;

        myscore.pee_pos = pee_neu;
        last = pee_neu->time;
      }
    }

   /*
   ** Kette der Tempowechsel-Ereignisse einlesen
   */
   last = pos;
   for (i = 0; i < myscore.anz_time; i++)
   {
      /*
      ** neuen Speicherplatz holen
      */
      if ((tie_neu = (TIME_EVENT *)malloc(sizeof(TIME_EVENT))) == NULL)
      {
         nomem();
         if (pos == 0)
           init_score();
         fclose(fp_in);
         return(0);
      }

      /*
      ** einlesen
      */
      if(!fread(tie_neu, TIE_SIZE, 1, fp_in))
      {
         graf_mouse(ARROW, NULL);
         form_alert(1,
#ifdef GERMAN
           "[1][|Fehler beim Lesen|der Tempokurve!][Abbruch]");
#else
           "[1][|Error reading the tempo!][Cancel]");
#endif

         if (pos == 0)
           init_score();
         fclose(fp_in);
         return(0);
      }

      /*
      ** verketten
      */
      if (pos != 0)
        tie_neu->time += pos - 1;
      if (tie_neu->time >= endtime || tie_neu->time <= last)
        free(tie_neu);
      else
      {
        tie_neu->next = NULL;
        tie_neu->prev = myscore.tie_pos;

        if (myscore.tie_pos == NULL)
          myscore.tie_beg       = tie_neu;
        else
          myscore.tie_pos->next = tie_neu;

        myscore.tie_pos = tie_neu;
        last = tie_neu->time;
      }
    }

   /*
   ** Kette der Taktwechsel-Ereignisse einlesen
   */
   last = pos;
   for (i = 0; i < myscore.anz_takt; i++)
   {
      /*
      ** neuen Speicherplatz holen
      */
      if ((tae_neu = (TAKT_EVENT *)malloc(sizeof(TAKT_EVENT))) == NULL)
      {
         nomem();
         if (pos == 0)
           init_score();
         fclose(fp_in);
         return(0);
      }

      /*
      ** einlesen
      */
      if(!fread(tae_neu, TAE_SIZE, 1, fp_in))
      {
         graf_mouse(ARROW, NULL);
         form_alert(1,
#ifdef GERMAN
           "[1][Fehler beim Lesen|der Taktinformation!][Abbruch]");
#else
           "[1][|Error reading the |bar information!][Cancel]");
#endif
         if (pos == 0)
           init_score();
         fclose(fp_in);
         return(0);
      }

      /*
      ** verketten
      */
      tae_neu->time += pos;
      if (tae_neu->time >= endtime || tae_neu->time <= last)
        free(tae_neu);
      else
      {
        tae_neu->next = NULL;
        tae_neu->prev = myscore.tae_pos;

        if (myscore.tae_pos == NULL)
          myscore.tae_beg       = tae_neu;
        else
          myscore.tae_pos->next = tae_neu;

        myscore.tae_pos = tae_neu;
        last = tae_neu->time;
      }
    }

    /*
    ** Neue, verchunkte Informationen einlesen
    */

     /* Subtempo initialiseren */
     if (pos == 0)
     {
       if (GLOB xscore.sub_beg != NULL)
         mt_init(GLOB xscore.sub_beg);
       GLOB xscore.sub_beg = GLOB xscore.sub_pos = NULL;
       cd_init();
       tx_init();
       dm_init();
     }

     chunksread = 0;
     unknown = 0;
     if (pos == 0)
       offset = 0;
     else
       offset = pos - 1;
     while (fread(&chunk, sizeof(CHUNK_HEADER), 1, fp_in) == 1)
     {
       chunksread++;
       nextpos = ftell(fp_in) + chunk.size;
       success = TRUE; /* Falls nichts passiert */
       if (strncmp(chunk.type, M_SUBTEMPO, sizeof(chunk.type)) == 0)
         success = mt_load(fp_in, chunk.size, chunk.refnum, offset, endtime);
       else if (strncmp(chunk.type, M_CONTROLLER, sizeof(chunk.type)) == 0)
         success = cd_load(fp_in, chunk.size, chunk.refnum, offset, endtime);
       else if (strncmp(chunk.type, M_TEXT, sizeof(chunk.type)) == 0)
         success = tx_load(fp_in, chunk.size, chunk.refnum, offset, endtime);
#ifndef JUNIOR
       else if (strncmp(chunk.type, M_DRUMMAP, sizeof(chunk.type)) == 0)
         success = dm_load(fp_in, chunk.size, chunk.refnum, offset, endtime);
#endif
       else if (strncmp(chunk.type, M_END, sizeof(chunk.type)) == 0)
         break;
       else if (strncmp(chunk.type, M_EXTENDED, sizeof(chunk.type)) == 0)
       {
         /* Simple marker, because the first chunk type must be known!
          * This is a no-op chunk.
          */
       }
       else
       {
         unknown++;
         /* Don't read anything if the first chunk is unknown! */
         if (chunksread == 0)
           break;
       }
       if (!success)
       {
#if 0	/* Zu hart */
         form_alert(1,
#ifdef GERMAN
           "[1][|Fehler beim Lesen! ][Abbruch]");
#else
           "[1][|Error while reading! ][ Cancel ]");
#endif
	 if (pos == 0)
	   init_score();
	 fclose(fp_in);
	 break;
#else
	 unknown++;
#endif
       }
       if (fseek(fp_in, nextpos, SEEK_SET) < 0)
         break;
     } /* while */
     if (unknown > 0)
     {
       form_alert(1,
#ifdef GERMAN
         "[1][|Diese Version von PRESTO kennt |nicht alle Daten in der |Datei! Sie werden ignoriert. ][   OK   ]");
#else
         "[1][|This version of PRESTO does not |know of all data in this File! |"
           "They will not be read |and cannot be saved! ][   OK   ]");
#endif
     }

   fclose(fp_in);

   if (pos == 0)
     GLOB score = myscore;
   else
     score_merge(&myscore, pos);

   mt_recalc_all(1, 11360);
   blk2_check();

   /*
   ** Pfeil anzeigen
   */
   graf_mouse(ARROW, NULL);

   return 1;
}


/* ----------------------------------------------------------------------- */
/* store_score()                                                           */
/* ----------------------------------------------------------------------- */

void store(Aint a, Aint e)
{
#ifndef DEMO
  char oldname[14], ch_name[128];
  Aint ok, i, button;

  strcpy(oldname, GLOB pname);
  /*
  ** Falls FSEL einen Fehler meldet (bei TOS 1.4 "Speicher voll"),
  ** dann automatisch abspeichern.
  */
  if (_GemParBlk.global[0] >= 0x140)
    ok = fsel_exinput(GLOB ppath, GLOB pname, &button,
#ifdef GERMAN
         GLOB anfang != 0 ? "BLOCK SPEICHERN" : "SCORE SPEICHERN");
#else
         GLOB anfang != 0 ? "SAVE BLOCK" : "SAVE SCORE");
#endif
  else
    ok = fsel_input(GLOB ppath, GLOB pname, &button);
  if (!ok)
  {
    button = TRUE;
    strcpy(GLOB pname, "__SAVE__.STO");
  }
  if (button && GLOB pname[0] != '\0')
  {
    force_ext(GLOB ppath, ".STO");
    force_ext(GLOB pname, ".STO");
    strcpy(ch_name, GLOB ppath);
    i = 0;
    while (ch_name[i] != '\0')
      i++;
    while (ch_name[i] != '\\')
      i--;
    ch_name[++i] = '\0';
    strcat(ch_name, GLOB pname);

    if (a != 0)
    {
      t_insert(a, 1);
      if (e <= 11360)
        t_insert(e - 1, 1);
    }
    else
    {
      a = 1;
      e = 11361;
    }
    ok = store_score(ch_name, GLOB pname, strcmp(GLOB pname, oldname),
                     a, e);
    /*
    ** Fehlerhaft geschriebene Dateien werden hier gel\"oscht
    */
    if (ok)
      set_score_name(GLOB pname);
    else
      remove(ch_name);
  }
#endif
}


static void clean_names(PERF_EVENT *p)
{
  Aint i, j;
  char *name;

  for (i = 0; i < 16; i++)
  {
    name = p->name[i];
    /*
    ** Ende suchen
    */
    for(j = 0; j < 16 && name[j] != '\0'; j++);
    /*
    ** Mit Nullen auff\"ullen
    */
    for(; j < 16; name[j++] = '\0');
  }
}

#ifndef DEMO
Aint store_score(char *filename, char *msg, Aint ask, Aint a, Aint e)
   {
   FILE   *fp_out;
   long    i;
   char   alert[100];
   NOTE_EVENT noe_hilf, *noe_pos;
   TIME_EVENT tie_hilf, *tie_pos;
   PERF_EVENT pee_hilf, *pee_pos;
   TAKT_EVENT tae_hilf, *tae_pos;
   SCORE      ssc; /* SaveSCore */
   CHUNK_HEADER chunk;

   /*
   ** Biene anzeigen
   */
   graf_mouse(HOURGLASS, NULL);

   /*
   ** Test, ob Datei mit diesem Namen schon existiert
   */
   if (ask != 0 && (fp_out = fopen(filename, "rb")) != NULL)
   {
     fclose(fp_out);

     graf_mouse(ARROW, NULL);
     sprintf(alert,
#ifdef GERMAN
          "[1][|Die Datei %s|ist schon vorhanden!|\232berschreiben?][OK|Abbruch]", msg);
#else
          "[1][|File %s|already exists!|Overwrite?][OK|Cancel]", msg);
#endif
     if (form_alert(1, alert) == 2)
        return -1; /* Wenn 0 zur\"uckgegeben wird, wird die Datei gel\"oscht... */

     graf_mouse(HOURGLASS, NULL);
   }

   /*
   ** Berechnung der aktuellen Event-Ketten-Laengen
   */
   i = 0;
   noe_pos = GLOB score.noe_beg;
   while (noe_pos != NULL && noe_pos->time < a)
     noe_pos = noe_pos->next;
   GLOB score.noe_pos = noe_pos; /* Position speichern */
   while (noe_pos != NULL && noe_pos->time < e)
   {
     i++;
     noe_pos = noe_pos->next;
   }
   GLOB score.anz_note = i;

   i = 0;
   pee_pos = GLOB score.pee_beg;
   GLOB score.pee_pos = NULL;
   while (pee_pos != NULL && pee_pos->time <= a)
   {
     i = 1;
     GLOB score.pee_pos = pee_pos;
     pee_pos = pee_pos->next;
   }
   /* GLOB score.pee_pos zeigt auf die letzte Performance <= a */
   while (pee_pos != NULL && pee_pos->time < e)
   {
     i++;
     pee_pos = pee_pos->next;
   }
   GLOB score.anz_perf = i;

   i = 0;
   tie_pos = GLOB score.tie_beg;
   GLOB score.tie_pos = NULL;
   while (tie_pos != NULL && tie_pos->time <= a)
   {
     i = 1;
     GLOB score.tie_pos = tie_pos;
     tie_pos = tie_pos->next;
   }
   /* score.tie_pos zeigt auf den letzten Tempowechsel <= a */
   while (tie_pos != NULL && tie_pos->time < e)
   {
     i++;
     tie_pos = tie_pos->next;
   }
   if (a != 1 || e <= 11360)
     i++; /* Noch zus\"atzlicher Punkt bei 11360 hinzuf\"ugen */
   GLOB score.anz_time = i;

   i = 0;
   tae_pos = GLOB score.tae_beg;
   GLOB score.tae_pos = NULL;
   while (tae_pos != NULL && tae_pos->time <= a)
   {
     i = 1;
     GLOB score.tae_pos = tae_pos;
     tae_pos = tae_pos->next;
   }
   /* score.tae_pos zeigt auf den letzten Tempowechsel <= a */
   while (tae_pos != NULL && tae_pos->time < e)
   {
     i++;
     tae_pos = tae_pos->next;
   }
   GLOB score.anz_takt = i;

   if ((fp_out = fopen(filename, "wb+")) == NULL)
      {
      graf_mouse(ARROW, NULL);
#ifdef GERMAN
      form_alert(1, "[2][|Fehler beim \231ffnen|der Datei!|(Schreibschutz?)][Abbruch]");
#else
      form_alert(1, "[2][|Error creating|the file!|(Write protected?)][Cancel]");
#endif
      return(0);
      }

   /*
   ** Das folgende Kennzeichen wird in die Ausgabedatei geschrieben,
   ** um beim Wiedereinlesen zu erkennen, ob die Eingabedatei
   ** eine Score-Datei ist.
   */
   strncpy(GLOB score.magic, M_PRESTO, 10);

   /*
   ** Scorestruktur von allem M\"ull befreien
   */
   ssc = score; /* structure assignment */
   ssc.noe_beg = ssc.noe_pos = NULL;
   ssc.pee_beg = ssc.pee_pos = NULL;
   ssc.tie_beg = ssc.tie_pos = NULL;
   ssc.tae_beg = ssc.tae_pos = NULL;

   /*
   ** Score-Datenstruktur wegschreiben
   */
   if (!fwrite(&GLOB ssc, sizeof(SCORE), 1, fp_out))
   {
     graf_mouse(ARROW, NULL);
#ifdef GERMAN
     form_alert(1, "[1][|Diskette voll!][Abbruch]");
#else
     form_alert(1, "[1][|Disk full!][Cancel]");
#endif
     fclose(fp_out);
     return 0;
   }

   /*
   ** Kette der Ton-Ereignisse schreiben
   */
   for (i = 0; i < GLOB score.anz_note; i++)
      {
      noe_hilf = *GLOB score.noe_pos; /* Struktur kopieren */
      if (noe_hilf.time < a)
        noe_hilf.time = 1;
      else
        noe_hilf.time -= a - 1;
      if (!fwrite(&noe_hilf, NOE_SIZE, 1, fp_out))
         {
         graf_mouse(ARROW, NULL);
#ifdef GERMAN
         form_alert(1, "[1][|Diskette voll!][Abbruch]");
#else
         form_alert(1, "[1][|Disk full!][Cancel]");
#endif
         fclose(fp_out);
         return(0);
         }
      GLOB score.noe_pos = GLOB score.noe_pos->next;
      }


   /*
   ** Kette der Performance-Ereignisse schreiben
   */
   for (i = 0; i < GLOB score.anz_perf; i++)
      {
      pee_hilf = *GLOB score.pee_pos; /* Struktur kopieren */
      clean_names(&pee_hilf); /* M\"ull entfernen */
      if (pee_hilf.time < a)
        pee_hilf.time = 1;
      else
        pee_hilf.time -= a - 1;
      if (!fwrite(&pee_hilf, PEE_SIZE, 1, fp_out))
         {
         graf_mouse(ARROW, NULL);
#ifdef GERMAN
         form_alert(1, "[1][|Diskette voll!][Abbruch]");
#else
         form_alert(1, "[1][|Disk full!][Cancel]");
#endif
         fclose(fp_out);
         return(0);
         }
      GLOB score.pee_pos = GLOB score.pee_pos->next;
      }

   /*
   ** Kette der Tempowechsel-Ereignisse schreiben
   */
   for (i = 0; i < GLOB score.anz_time; i++)
      {
      if (GLOB score.tie_pos != NULL)
      {
        tie_hilf = *GLOB score.tie_pos; /* Struktur kopieren */
        tie_hilf.realt = 0; /* M\"ull entfernen */
        if (tie_hilf.time < a)
          tie_hilf.time = 1;
        else
          tie_hilf.time -= a - 1;
      }
      if (i == GLOB score.anz_time - 1)
        tie_hilf.time = 11360;
      if (!fwrite(&tie_hilf, TIE_SIZE, 1, fp_out))
         {
         graf_mouse(ARROW, NULL);
#ifdef GERMAN
         form_alert(1, "[1][|Diskette voll!][Abbruch]");
#else
         form_alert(1, "[1][|Disk full!][Cancel]");
#endif
         fclose(fp_out);
         return(0);
         }
      GLOB score.tie_pos = GLOB score.tie_pos->next;
      }

   /*
   ** Kette der Takt-Ereignisse schreiben
   */
   for (i = 0; i < GLOB score.anz_takt; i++)
      {
      tae_hilf = *GLOB score.tae_pos; /* Struktur kopieren */
      if (tae_hilf.time < a)
        tae_hilf.time = 1;
      else
        tae_hilf.time -= a - 1;
      if (!fwrite(&tae_hilf, TAE_SIZE, 1, fp_out))
         {
         graf_mouse(ARROW, NULL);
#ifdef GERMAN
         form_alert(1, "[1][|Diskette voll!][Abbruch]");
#else
         form_alert(1, "[1][|Disk full!][Cancel]");
#endif
         fclose(fp_out);
         return(0);
         }
      GLOB score.tae_pos = GLOB score.tae_pos->next;
      }

   /* Write extended magic */
   strncpy(chunk.type, M_EXTENDED, sizeof(chunk.type));
   chunk.refnum = 0;
   chunk.size = 0;
   if (!fwrite(&chunk, sizeof(chunk), 1, fp_out))
   {
     graf_mouse(ARROW, NULL);
#ifdef GERMAN
     form_alert(1, "[1][|Diskette voll!][Abbruch]");
#else
     form_alert(1, "[1][|Disk full!][Cancel]");
#endif
     fclose(fp_out);
     return 0;
   }

#ifndef JUNIOR
   if (!mt_store(fp_out, a, e))
   {
     graf_mouse(ARROW, NULL);
#ifdef GERMAN
     form_alert(1, "[1][|Diskette voll!][Abbruch]");
#else
     form_alert(1, "[1][|Disk full!][Cancel]");
#endif
     fclose(fp_out);
     return 0;
   }
#endif

   if (!cd_store(fp_out, a, e))
   {
     graf_mouse(ARROW, NULL);
#ifdef GERMAN
     form_alert(1, "[1][|Diskette voll!][Abbruch]");
#else
     form_alert(1, "[1][|Disk full!][Cancel]");
#endif
     fclose(fp_out);
     return 0;
   }

   if (!tx_store(fp_out, a, e))
   {
     graf_mouse(ARROW, NULL);
#ifdef GERMAN
     form_alert(1, "[1][|Diskette voll!][Abbruch]");
#else
     form_alert(1, "[1][|Disk full!][Cancel]");
#endif
     fclose(fp_out);
     return 0;
   }

#ifndef JUNIOR
   if (!dm_store(fp_out, a, e))
   {
     graf_mouse(ARROW, NULL);
#ifdef GERMAN
     form_alert(1, "[1][|Diskette voll!][Abbruch]");
#else
     form_alert(1, "[1][|Disk full!][Cancel]");
#endif
     fclose(fp_out);
     return 0;
   }
#endif

   /* Write end magic */
   strncpy(chunk.type, M_END, sizeof(chunk.type));
   chunk.refnum = 0;
   chunk.size = 0;
   if (!fwrite(&chunk, sizeof(chunk), 1, fp_out))
   {
     graf_mouse(ARROW, NULL);
#ifdef GERMAN
     form_alert(1, "[1][|Diskette voll!][Abbruch]");
#else
     form_alert(1, "[1][|Disk full!][Cancel]");
#endif
     fclose(fp_out);
     return 0;
   }

   if (fclose(fp_out) != 0)
   {
     graf_mouse(ARROW, NULL);
#ifdef GERMAN
     form_alert(1, "[1][|Diskette voll!][Abbruch]");
#else
     form_alert(1, "[1][|Disk full!][Cancel]");
#endif
     return 0;
   }

   /*
   ** Pfeil zeigen
   */
   graf_mouse(ARROW, NULL);

   return 1;
}
#endif /* DEMO */

/* ----------------------------------------------------------------------- */
/* del_file()                                                              */
/* ----------------------------------------------------------------------- */

void delete()
{
  Aint button, i, ok;
  char ch_name[128];

  if (_GemParBlk.global[0] >= 0x140)
#ifdef GERMAN
    ok = fsel_exinput(GLOB dpath, GLOB dname, &button, "DATEI L\231SCHEN");
#else
    ok = fsel_exinput(GLOB dpath, GLOB dname, &button, "DELETE FILE");
#endif
  else
    ok = fsel_input(GLOB dpath, GLOB dname, &button);
  if (button && ok && GLOB dname[0] != '\0')
  {
    strcpy(ch_name, GLOB dpath);
    i = 0;
    while (ch_name[i] != '\0')
      i++;
    while (ch_name[i] != '\\')
      i--;
    ch_name[++i] = '\0';
    del_file(strcat(ch_name, GLOB dname), GLOB dname);
  }
}


Aint del_file(filename, msg)
char *filename, *msg;
{
  char alert[100];

  /*
  ** Warnung vor dem Loeschen
  */
  sprintf(alert,
#ifdef GERMAN
          "[3][|Datei %s|tats\204chlich l\224schen?][L\224schen|Abbruch]", msg);
#else
          "[3][|Really delete %s][Delete|Cancel]", msg);
#endif
  if (form_alert(1, alert) == 2)
    return (0);

  /*
  ** Biene anzeigen
  */
  graf_mouse(HOURGLASS, NULL);

  /*
  ** Datei l\"oschen
  */
  if (remove(filename))
  {
#ifdef GERMAN
    sprintf(alert, "[2][|%s konnte nicht|gel\224scht werden!|Datei schreibgesch\201tzt?][Abbruch]", msg);
#else
    sprintf(alert, "[2][|%s could not|be deleted!|Write protect?][Cancel]", msg);
#endif
    graf_mouse(ARROW, NULL);
    form_alert(1, alert);
    return(0);
  }

  /*
  ** Pfeil zeigen
  */
  graf_mouse(ARROW, NULL);

  return 1;
}

/* ----------------------------------------------------------------------- */

