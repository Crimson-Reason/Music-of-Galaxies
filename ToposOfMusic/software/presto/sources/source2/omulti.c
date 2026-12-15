/*
 * Verwaltungsroutinen fuer mehrere Ornamente inklusive Laden/Speichern
 *
 * (c) 1993 Marcel Waldvogel
 */

#include "system.h"

#include "mdz71.h"
#include "musik.h"
#include "presto.h"

#include <tos.h>
#include <aes.h>
#include <stdlib.h>
#include <string.h>
#include "ftools.h"
#include "update.h"

#include "global.h"
#include "proto.h"


static /*const*/ char *netznames[] =
{
  GLOB netze.name[0], GLOB netze.name[1], GLOB netze.name[2],
  GLOB netze.name[3], GLOB netze.name[4], GLOB netze.name[5],
  GLOB netze.name[6], GLOB netze.name[7], NULL
};

static /*const*/ char *motivnames[] =
{
  GLOB motive.name[0], GLOB motive.name[1], GLOB motive.name[2],
  GLOB motive.name[3], GLOB motive.name[4], GLOB motive.name[5],
  GLOB motive.name[6], GLOB motive.name[7], NULL
};

const Aint skal_bel[16][10] =
{
  {7, 0, 2, 1, 2, 2, 2, 2, 0, 0},
  {7, 0, 2, 1, 2, 2, 1, 3, 0, 0},
  {7, 0, 1, 3, 1, 2, 1, 3, 0, 0},
  {7, 0, 2, 1, 3, 1, 1, 3, 0, 0},
  {6, 0, 2, 2, 2, 2, 2, 0, 0, 0},
  {8, 0, 1, 2, 1, 2, 1, 2, 1, 0},
  {9, 0, 1, 1, 2, 1, 1, 2, 1, 1},
  {9, 0, 2, 1, 1, 1, 2, 2, 1, 1},
  {7, 0, 2, 2, 1, 2, 2, 2, 0, 0},
  {7, 0, 2, 1, 2, 2, 2, 1, 0, 0},
  {7, 0, 1, 2, 2, 2, 1, 2, 0, 0},
  {7, 0, 2, 2, 2, 1, 2, 2, 0, 0},
  {7, 0, 2, 2, 1, 2, 2, 1, 0, 0},
  {7, 0, 2, 1, 2, 2, 1, 2, 0, 0},
  {7, 0, 1, 2, 2, 1, 2, 2, 0, 0},
  {5, 0, 2, 2, 3, 2, 0, 0, 0, 0}
};

static /*const*/ char *skala_names[] =
{
  " Melodic minor",  " Harmonic minor", " Gipsy major", " Gipsy minor",
  " Whole tone",     " Messiaen 2",     " Messiaen 3",  " Blue notes",
  " Major (ionian)", " Dorian",         " Phrygian",    " Lydian",
  " Mixolydian",     " Eolian",         " Locrian",     " Pentatonic", NULL
};

static /*const*/ char *refpopup[] =
{
  " A ", " A#", " B ", " C ", " C#", " D ",
  " D#", " E ", " F ", " F#", " G ", " G#", NULL
};



void move_motiv(REG *from, REG *to)
{
  /* noe_beg, noe_pos und time kopieren */
  *to = *from;

  /* Source "leeren" */
  from->noe_beg = NULL;
  from->noe_pos = NULL;
  from->time = 1;
}

void swap_motiv(REG *from, REG *to)
{
  REG temp;

  /* noe_beg, noe_pos und time kopieren */
  temp  = *from;
  *from = *to;
  *to   = temp;
}

Aint copy_motiv(REG *from, REG *to)
{
  return akku_reg(from, to, IDEN);
}

void put_motiv(Aint dest)
{
  copy_motiv(&GLOB motiv, &GLOB motive.reg[dest]);
}

void get_motiv(Aint source)
{
  copy_motiv(&GLOB motive.reg[source], &GLOB motiv);
  GLOB motiv.time = score_time();
  GLOB orna[OSMOTIF].ob_spec.free_string =
    GLOB graphinp[PBM3].ob_spec.free_string = motivnames[source];
}

void put_netz(Aint dest)
{
  GLOB netze.netz[dest] = GLOB netz;
}

void get_netz(Aint source)
{
  GLOB netz = GLOB netze.netz[source];
  GLOB orna[OSGRID].ob_spec.free_string =
    GLOB graphinp[PBM2].ob_spec.free_string = netznames[source];
}

bool motiv_is_local(REG *reg)
{
  NOTE_EVENT *noe;
  
  noe = reg->noe_beg;
  while (noe != NULL)
  {
    if (noe->time > 71)
      return FALSE;
    noe = noe->next;
  }
  return TRUE;
}

bool put_motiv_popup(OBJECT *tree, Aint obj, Aint idefix, Aint a, Aint e)
{
  Aint retval;
  
  retval = popup(tree, obj, motivnames, idefix);
  if (retval >= 0)
  {
    load_motiv(score_time(), a, e);
    put_motiv(retval);
    return TRUE;
  }
  else
    return FALSE;
}

bool put_netz_popup(OBJECT *tree, Aint obj, Aint idefix)
{
  Aint retval;
  
  retval = popup(tree, obj, netznames, idefix);
  if (retval >= 0)
  {
    put_netz(retval);
    return TRUE;
  }
  else
    return FALSE;
}

bool get_netz_popup(OBJECT *tree, Aint obj, Aint idefix)
{
  Aint retval;
  
  retval = popup(tree, obj, netznames, idefix);
  if (retval >= 0)
  {
    get_netz(retval);
    objc_draw(tree, obj, MAX_DEPTH, GRECT(desk));
    return TRUE;
  }
  else
    return FALSE;
}

bool get_motiv_popup(OBJECT *tree, Aint obj, Aint idefix)
{
  Aint retval;
  
  retval = popup(tree, obj, motivnames, idefix);
  if (retval >= 0)
  {
    get_motiv(retval);
    objc_draw(tree, obj, MAX_DEPTH, GRECT(desk));
    return TRUE;
  }
  else
    return FALSE;
}

bool get_note_popup(OBJECT *tree, Aint obj, Aint idefix)
{
  Aint retval;
  
  retval = popup(tree, obj, refpopup, idefix);
  if (retval >= 0)
  {
    om_note = retval;
    set_note_popup(tree, obj);
    objc_draw(tree, obj, MAX_DEPTH, GRECT(desk));
    return TRUE;
  }
  else
    return FALSE;
}

bool get_tonart_popup(OBJECT *tree, Aint obj, Aint idefix)
{
  Aint retval;
  
  retval = popup(tree, obj, skala_names, idefix);
  if (retval >= 0)
  {
    om_tonart = retval;
    set_tonart_popup(tree, obj);
    objc_draw(tree, obj, MAX_DEPTH, GRECT(desk));
    return TRUE;
  }
  else
    return FALSE;
}

void set_tonart_popup(OBJECT *tree, Aint obj)
{
  tree[obj].ob_spec.free_string = skala_names[om_tonart];
}

void set_note_popup(OBJECT *tree, Aint obj)
{
  tree[obj].ob_spec.free_string = refpopup[om_note];
}

void set_prozent_edit(OBJECT *tree, Aint obj)
{
  sprintf(PTEXT(tree, obj), "%4d", om_prozent);
}

void set_takt_edit(OBJECT *tree, Aint obj)
{
  sprintf(PTEXT(tree, obj), "%2d%-3d", om_zaehler, om_nenner);
}

bool get_prozent_edit(OBJECT *tree, Aint obj)
{
  om_prozent = editone2(tree, obj);
  return TRUE;
}

bool get_takt_edit(OBJECT *tree, Aint obj)
{
  char buf[4];

  editone2(tree, obj);

  strncpy(buf, PTEXT(tree, obj), 2);
  buf[2] = '\0';
  om_zaehler = atoi(buf);

  strncpy(buf, PTEXT(tree, obj) + 2, 3);
  buf[3] = '\0';
  om_nenner = atoi(buf);
  return om_nenner != 0 && om_zaehler != 0;
}

void edit_motiv_names(void)
{
  Aint i, idx;

  /* Strings in die Dialogbox eintragen */
  idx = 0;
  for (i = NMNETZ1; i <= NMNETZ4; i += NMNETZ2 - NMNETZ1, idx++)
    strcpy(PTEXT(GLOB names, i), netze.name[idx] + 1);
  for (i = NMNETZ5; i <= NMNETZ8; i += NMNETZ6 - NMNETZ5, idx++)
    strcpy(PTEXT(GLOB names, i), netze.name[idx] + 1);

  idx = 0;
  for (i = NMMOT1; i <= NMMOT4; i += NMMOT2 - NMMOT1, idx++)
    strcpy(PTEXT(GLOB names, i), motive.name[idx] + 1);
  for (i = NMMOT5; i <= NMMOT8; i += NMMOT6 - NMMOT5, idx++)
    strcpy(PTEXT(GLOB names, i), motive.name[idx] + 1);

  if (formular(GLOB names) != NMOK)
    return;

  /* Strings aus der Dialogbox auslesen */
  idx = 0;
  for (i = NMNETZ1; i <= NMNETZ4; i += NMNETZ2 - NMNETZ1, idx++)
    strcpy(netze.name[idx] + 1, PTEXT(GLOB names, i));
  for (i = NMNETZ5; i <= NMNETZ8; i += NMNETZ6 - NMNETZ5, idx++)
    strcpy(netze.name[idx] + 1, PTEXT(GLOB names, i));

  idx = 0;
  for (i = NMMOT1; i <= NMMOT4; i += NMMOT2 - NMMOT1, idx++)
    strcpy(motive.name[idx] + 1, PTEXT(GLOB names, i));
  for (i = NMMOT5; i <= NMMOT8; i += NMMOT6 - NMMOT5, idx++)
    strcpy(motive.name[idx] + 1, PTEXT(GLOB names, i));
}

static void clear_reg(REG *reg)
{
  NOTE_EVENT *noe, *noe_pre;
  
  noe = reg->noe_beg;
  while (noe != NULL)
  {
    noe_pre = noe;
    noe = noe->next;
    free(noe_pre);
  }
  reg->time = 1;
  reg->noe_beg = reg->noe_pos = NULL;
}

static bool read_motive(FILE *fp)
{
  long i, anz_noten;
  Aint j;
  NOTE_EVENT *noe_neu;

  /* Namen wieder einlesen */
  if (fread(GLOB motive.name, sizeof(GLOB motive.name), 1, fp) != 1)
    return FALSE;

  for (j = 0; j < NMOTIVE; j++)
  {
    clear_reg(&motive.reg[j]);
    if (!fread(&anz_noten, sizeof(anz_noten), 1, fp))
      return FALSE;
    
    for (i = 0; i < anz_noten; i++)
    {
      /*
      ** neuen Speicherplatz holen
      */
      if ((noe_neu = (NOTE_EVENT *)malloc(sizeof(NOTE_EVENT))) == NULL)
      {
        nomem();
        return FALSE;
      }

      /*
      ** einlesen
      */
      if (!fread(noe_neu, NOE_SIZE, 1, fp))
        return FALSE;

      /*
      ** verketten
      */
      noe_neu->next = NULL;
      noe_neu->prev = GLOB motive.reg[j].noe_pos;

      if (GLOB motive.reg[j].noe_pos == NULL)
        GLOB motive.reg[j].noe_beg = noe_neu;
      else
        GLOB motive.reg[j].noe_pos->next = noe_neu;

      GLOB motive.reg[j].noe_pos = noe_neu;
    }
  }
  return TRUE;
}

static bool write_motive(FILE *fp)
{
  long anz_noten;
  Aint j;
  NOTE_EVENT *noe;
  
  /* Namen speichern */
  if (fwrite(GLOB motive.name, sizeof(GLOB motive.name), 1, fp) != 1)
    return FALSE;

  for (j = 0; j < NMOTIVE; j++)
  {    
    /* Noten zaehlen */
    anz_noten = 0;
    noe = GLOB motive.reg[j].noe_beg;
    while (noe != NULL)
    {
      anz_noten++;
      noe = noe->next;
    }
    
    /* Anzahl schreiben */
    if (!fwrite(&anz_noten, sizeof(anz_noten), 1, fp))
      return FALSE;

    /* Noten schreiben */
    noe = GLOB motive.reg[j].noe_beg;
    while (noe != NULL)
    {
      if (!fwrite(noe, NOE_SIZE, 1, fp))
        return FALSE;
      noe = noe->next;
    }
  }
  return TRUE;
}

void load_orna(void)
{
#ifndef DEMO
  Aint button, i, ok;
  char ch_name[128];
  FILE *fp_out;
  char buf[sizeof(M_ORNA)];

  if (_GemParBlk.global[0] >= 0x140)
#ifdef GERMAN
    ok = fsel_exinput(GLOB opath, GLOB oname, &button, "ORNAMENTE LADEN");
#else
    ok = fsel_exinput(GLOB opath, GLOB oname, &button, "LOAD ORNAMENTS");
#endif
  else
    ok = fsel_input(GLOB opath, GLOB oname, &button);
  if (button && ok && GLOB oname[0] != '\0')
  {
    force_ext(GLOB opath, ".ORN");
    force_ext(GLOB oname, ".ORN");
    strcpy(ch_name, GLOB opath);
    i = 0;
    while (ch_name[i] != '\0')
      i++;
    while (ch_name[i] != '\\')
      i--;
    ch_name[++i] = '\0';
    strcat(ch_name, GLOB oname);
    graf_mouse(HOURGLASS, NULL);

    if ((fp_out = fopen(ch_name, "rb")) == NULL)
    {
      graf_mouse(ARROW, NULL);
#ifdef GERMAN
      form_alert(1, "[2][|Fehler beim \231ffnen|der Datei!][Abbruch]");
#else
      form_alert(1, "[2][|Error opening the file!][Cancel]");
#endif
      return;
    }
    if (!fread(buf, sizeof(M_ORNA), 1, fp_out)
     || memcmp(buf, M_ORNA, sizeof(M_ORNA))
     || !read_motive(fp_out)
     || !fread(&GLOB netze, sizeof(GLOB netze), 1, fp_out))
    {
      graf_mouse(ARROW, NULL);
#ifdef GERMAN
      form_alert(1, "[1][|Falsches Format!][Abbruch]");
#else
      form_alert(1, "[1][|Bad format!][Cancel]");
#endif
    }
    fclose(fp_out);
    graf_mouse(ARROW, NULL);
  }
#endif
}

void save_orna(void)
{
#if !defined(DEMO) && !defined(JUNIOR)
  Aint button, i, ok;
  char ch_name[128], alert[200];
  FILE *fp_out;

  if (_GemParBlk.global[0] >= 0x140)
#ifdef GERMAN
    ok = fsel_exinput(GLOB opath, GLOB oname, &button, "ORNAMENTE SICHERN");
#else
    ok = fsel_exinput(GLOB opath, GLOB oname, &button, "SAVE ORNAMENTS");
#endif
  else
    ok = fsel_input(GLOB opath, GLOB oname, &button);
  if (!ok)
  {
    button = TRUE;
    strcpy(GLOB oname, "__SAVE__.ORN");
  }
  if (button && ok && GLOB oname[0] != '\0')
  {
    force_ext(GLOB opath, ".ORN");
    force_ext(GLOB oname, ".ORN");
    strcpy(ch_name, GLOB opath);
    i = 0;
    while (ch_name[i] != '\0')
      i++;
    while (ch_name[i] != '\\')
      i--;
    ch_name[++i] = '\0';
    strcat(ch_name, GLOB oname);
    graf_mouse(HOURGLASS, NULL);

    /*
    ** Test, ob Datei mit diesem Namen schon existiert
    */
    if ((fp_out = fopen(ch_name, "rb")) != NULL)
    {
      fclose(fp_out);

      graf_mouse(ARROW, NULL);
      sprintf(alert,
#ifdef GERMAN
           "[1][|Die Datei %s|ist schon vorhanden!|\232berschreiben?][OK|Abbruch]", oname);
#else
           "[1][|File %s|already exists!|Overwrite?][OK|Cancel]", oname);
#endif
      if (form_alert (1, alert) == 2)
         return;

      graf_mouse(HOURGLASS, NULL);
    }

    if ((fp_out = fopen(ch_name, "wb+")) == NULL)
    {
      graf_mouse(ARROW, NULL);
#ifdef GERMAN
      form_alert(1, "[2][|Fehler beim \231ffnen|der Datei!|(Schreibschutz?)][Abbruch]");
#else
      form_alert(1, "[2][|Error creating the file! |(Write protected?)][Cancel]");
#endif
      return;
    }
    if (!fwrite(M_ORNA, sizeof(M_ORNA), 1, fp_out)
     || !write_motive(fp_out)
     || !fwrite(&GLOB netze, sizeof(GLOB netze), 1, fp_out))
    {
      graf_mouse(ARROW, NULL);
#ifdef GERMAN
      form_alert(1, "[1][|Diskette voll!][Abbruch]");
#else
      form_alert(1, "[1][|Disk full!][Cancel]");
#endif
    }
    fclose(fp_out);
    graf_mouse(ARROW, NULL);
  }
#endif /*JUNIOR/DEMO*/
}


Aint popup2(OBJECT *tree, Aint obj, char **list, Aint skip,
            OBJECT *other_tree, Aint other_obj)
{
  Aint retval;

  retval = popup(tree, obj, list, skip);
  other_tree[other_obj].ob_spec = tree[obj].ob_spec;
  return retval;
}

void update_range(void)
{
  sprintf(PTEXT(GLOB orna, HGELT1), "%6d", GLOB netz.v1_min);
  sprintf(PTEXT(GLOB orna, HGELT2), "%6d", GLOB netz.v1_max);
  sprintf(PTEXT(GLOB orna, VGELT1), "%6d", GLOB netz.v2_min);
  sprintf(PTEXT(GLOB orna, VGELT2), "%6d", GLOB netz.v2_max);
  set4(PTMPLT(GLOB orna, HT0), GLOB netz.v1.t0);
  set4(PTMPLT(GLOB orna, HT1), GLOB netz.v1.t1);
  set4(PTMPLT(GLOB orna, VT0), GLOB netz.v2.t0);
  set4(PTMPLT(GLOB orna, VT1), GLOB netz.v2.t1);
  objc_draw(GLOB orna, VGELT1, MAX_DEPTH, GRECT(GLOB desk));
  objc_draw(GLOB orna, VGELT2, MAX_DEPTH, GRECT(GLOB desk));
  objc_draw(GLOB orna, HGELT1, MAX_DEPTH, GRECT(GLOB desk));
  objc_draw(GLOB orna, HGELT2, MAX_DEPTH, GRECT(GLOB desk));
  objc_draw(GLOB orna, VT0,    MAX_DEPTH, GRECT(GLOB desk));
  objc_draw(GLOB orna, VT1,    MAX_DEPTH, GRECT(GLOB desk));
  objc_draw(GLOB orna, HT0,    MAX_DEPTH, GRECT(GLOB desk));
  objc_draw(GLOB orna, HT1,    MAX_DEPTH, GRECT(GLOB desk));
}

void set_scale(bool kbd)
{
  Aint grundton, tonleit, i;
  Aint pxyarray[10];
  
  grundton = 31 + om_note;
  tonleit = om_tonart;

  if (kbd)
  {
    memset(GLOB keyboard.ta_mask, 0, sizeof(GLOB keyboard.ta_mask));
  }
  else
  {
    pxyarray[0] =  1;
    pxyarray[1] =  1;
    pxyarray[2] =  1;
    pxyarray[3] = 71;
    pxyarray[4] = 71;
    pxyarray[5] = 71;
    pxyarray[6] = 71;
    pxyarray[7] =  1;
    pxyarray[8] =  1;
    pxyarray[9] =  1;
    o_faerb(EINSATZZEIT, GLOB grachse, 5, (POLYGON *)pxyarray, 0, FAERB_LOESCHEN, 0);

    GLOB netz.v1.t0  =  1;
    GLOB netz.v1.t1  =  0;
    GLOB netz.v2.t0  =  0;
    GLOB netz.v2.t1  = 12;
    GLOB netz.v1_min =  0;
    if (GLOB anfang != 0)
      GLOB netz.v1_max = GLOB ende - GLOB anfang;
    else
      GLOB netz.v1_max = 567;
    GLOB netz.v2_min = -6;
    GLOB netz.v2_max =  6;

    /* Motiv an den Blockanfang bzw. akziehen */
    if (GLOB anfang != 0)
      GLOB oper.time = GLOB anfang;
    else
      GLOB oper.time = score_time();
  }
  
  for (i = 1; i <= skal_bel[tonleit][0]; i++)
  {
    grundton += skal_bel[tonleit][i];
    if (kbd)
    {
      grundton %= 12;
      if (grundton == 0)
        grundton = 12;
      while (grundton <= 71)
      {
        GLOB keyboard.ta_mask[grundton - 1] = TRUE;
        grundton += 12;
      }
    }
    else
    {
      o_edit(EINSATZZEIT, GLOB grachse, 1, grundton, GLOB score.sound, 1);
      /*
      ** Falls die Noten gespielt werden, dann diese langsam
      ** spielen.
      ** Irgendwie kam es zu einer Race-Condition, so dass
      ** manchmal die Noten nicht richtig abgeschaltet wurden.
      ** (Ich weiss echt nicht, wo das auftauchen sollte!)
      ** Hiermit sollte es behoben sein (Tja...) *WUERG*
      */
      if (GLOB autoplay)
        evnt_timer(150, 0);
    }
  }
}

void key_mask(void)
{
  set_scale(TRUE);
}

